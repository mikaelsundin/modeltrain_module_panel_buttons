#include "ch32v00x.h"
#include "lnet_interface.h"

/* --- Configuration --- */
#define BIT_PERIOD    479    // (8MHz / 16666 baud) - 1
#define SAMPLE_POINT  240    // Mid-bit sample (30us)

#define RX_BUF_SIZE 64
#define TX_BUF_SIZE 64

/* --- Global State --- */
static volatile uint8_t rx_buf[RX_BUF_SIZE];
static volatile uint8_t tx_buf[TX_BUF_SIZE];

static volatile uint16_t rx_h = 0;
static volatile uint16_t rx_t = 0;

static volatile uint16_t tx_h = 0;
static volatile uint16_t tx_t = 0;

static volatile uint8_t last_sent;
static volatile uint8_t is_sending = 0;
static volatile uint8_t current_bit_val = 1;

static volatile uint8_t bit_idx = 0;
static volatile uint8_t break_det = 0;
static volatile lnet_phy_state_t global_status = LNET_PHY_STATE_IDLE;

/* --- Private Driver Functions --- */
static void lnet_phy_init(void) {
    GPIO_InitTypeDef GPIO_InitStr = {0};
    TIM_TimeBaseInitTypeDef TIM_BaseStr = {0};
    USART_InitTypeDef USART_InitStr = {0};
    NVIC_InitTypeDef NVIC_InitStr = {0};

    // TIM1, GPIOA, and USART1 all on APB2
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_TIM1 | RCC_APB2Periph_GPIOA | RCC_APB2Periph_USART1, ENABLE);

    // PA1: Open-Drain for both TX and Collision Sensing
    // IMPORTANT: Requires external pull-up on the LNET bus
    GPIO_InitStr.GPIO_Pin = GPIO_Pin_1;
    GPIO_InitStr.GPIO_Mode = GPIO_Mode_Out_OD;
    GPIO_InitStr.GPIO_Speed = GPIO_Speed_2MHz;
    GPIO_Init(GPIOA, &GPIO_InitStr);
    GPIO_SetBits(GPIOA, GPIO_Pin_1); 

    // TIM1 Setup: Master Bit Clock
    TIM_BaseStr.TIM_Period = BIT_PERIOD;
    TIM_BaseStr.TIM_Prescaler = 0;
    TIM_BaseStr.TIM_CounterMode = TIM_CounterMode_Up;
    TIM_BaseStr.TIM_RepetitionCounter = 0;
    TIM_TimeBaseInit(TIM1, &TIM_BaseStr);

    // CH3: Collision Sample point (trigger mid-bit)
    TIM_OC3PreloadConfig(TIM1, TIM_OCPreload_Disable);
    TIM_SetCompare3(TIM1, SAMPLE_POINT);

    // USART1: Configured for 16666 baud
    USART_InitStr.USART_BaudRate = 16666;
    USART_InitStr.USART_WordLength = USART_WordLength_8b;
    USART_InitStr.USART_StopBits = USART_StopBits_1;
    USART_InitStr.USART_Parity = USART_Parity_No;
    USART_InitStr.USART_Mode = USART_Mode_Rx; 
    USART_Init(USART1, &USART_InitStr);
    
    USART_HalfDuplexCmd(USART1, ENABLE);
    USART_ITConfig(USART1, USART_IT_RXNE, ENABLE);
    USART_Cmd(USART1, ENABLE);

    // NVIC: TIM1 Update (Bit Toggling)
    NVIC_InitStr.NVIC_IRQChannel = TIM1_UP_IRQn;
    NVIC_InitStr.NVIC_IRQChannelPreemptionPriority = 0; 
    NVIC_InitStr.NVIC_IRQChannelCmd = ENABLE;
    NVIC_Init(&NVIC_InitStr);

    // NVIC: TIM1 Capture/Compare (Collision Sampling)
    NVIC_InitStr.NVIC_IRQChannel = TIM1_CC_IRQn;
    NVIC_Init(&NVIC_InitStr);

    // NVIC: USART1 (Background RX)
    NVIC_InitStr.NVIC_IRQChannel = USART1_IRQn;
    NVIC_InitStr.NVIC_IRQChannelPreemptionPriority = 1;
    NVIC_Init(&NVIC_InitStr);

    TIM_Cmd(TIM1, ENABLE);
}


void TIM1_UP_IRQHandler(void) __attribute__((interrupt("WCH-Interrupt-fast")));
void TIM1_UP_IRQHandler(void) {
    if (TIM_GetITStatus(TIM1, TIM_IT_Update) != RESET) {
        TIM_ClearITPendingBit(TIM1, TIM_IT_Update);
        
        if (is_sending) {
            if (bit_idx == 0) { 
                // START BIT
                current_bit_val = 0;
                GPIOA->BCR = GPIO_Pin_1;
                bit_idx++;
            } else if (bit_idx <= 8) { 
                // DATA BITS
                current_bit_val = (last_sent >> (bit_idx - 1)) & 0x01;
                if (current_bit_val){
                    GPIOA->BSHR = GPIO_Pin_1; // Release
                }else{
                     GPIOA->BCR = GPIO_Pin_1;                 // Pull Low
                }
                bit_idx++;
            } else if (bit_idx == 9) { // STOP BIT
                current_bit_val = 1;
                GPIOA->BSHR = GPIO_Pin_1;
                bit_idx++;
            } else { // INTER-BYTE TRANSITION
                if (tx_h != tx_t) {
                    last_sent = tx_buf[tx_t];
                    tx_t = (tx_t + 1) % TX_BUF_SIZE;
                    bit_idx = 0;
                    current_bit_val = 0;
                    GPIOA->BCR = GPIO_Pin_1;
                    bit_idx++;
                } else {
                    is_sending = 0;
                    global_status = LNET_PHY_TX_DONE;
                    TIM_ITConfig(TIM1, TIM_IT_Update | TIM_IT_CC3, DISABLE);
                    USART1->CTLR1 |= USART_CTLR1_RE; // Re-enable RX
                }
            }
        }
    }
}

void TIM1_CC_IRQHandler(void) __attribute__((interrupt("WCH-Interrupt-fast")));
void TIM1_CC_IRQHandler(void) {
    //static uint8_t collision_sim=0;

    if (TIM_GetITStatus(TIM1, TIM_IT_CC3) != RESET) {
        TIM_ClearITPendingBit(TIM1, TIM_IT_CC3);
        
        if (is_sending) {
            // Read PA1 INDR to see if someone else pulled it low
            uint8_t bus = (GPIOA->INDR & GPIO_Pin_1) ? 1 : 0;
            
            //collision_sim++;
            //collision_sim++;

            // If we commanded '1' but INDR reads '0' -> Collision
            if ( (current_bit_val != bus)) {
                is_sending = 0;
                global_status = LNET_PHY_TX_COLLISION;
                GPIOA->BSHR = GPIO_Pin_1; // Force release
                TIM_ITConfig(TIM1, TIM_IT_Update | TIM_IT_CC3, DISABLE);
                USART1->CTLR1 |= USART_CTLR1_RE;
                tx_h = tx_t; // Clear queue on collision
            }
        }
    }
}

void USART1_IRQHandler(void) __attribute__((interrupt("WCH-Interrupt-fast")));
void USART1_IRQHandler(void) {
    if (USART_GetFlagStatus(USART1, USART_FLAG_FE)) {
        break_det = 1;
        USART_ReceiveData(USART1);
    }
    if (USART_GetITStatus(USART1, USART_IT_RXNE) != RESET) {
        uint8_t rx = USART_ReceiveData(USART1);
        uint16_t next = (rx_h + 1) % RX_BUF_SIZE;
        if (next != rx_t) { 
            rx_buf[rx_h] = rx; 
            rx_h = next; 
        }
    }
}

static void lnet_phy_tx_start(void) {
    if (tx_h != tx_t && !is_sending) {
        last_sent = tx_buf[tx_t];
        tx_t = (tx_t + 1) % TX_BUF_SIZE;
        bit_idx = 0;
        is_sending = 1;
        current_bit_val = 1;
        global_status = LNET_PHY_TX;

        USART1->CTLR1 &= ~USART_CTLR1_RE; // Mute RX

        TIM1->CNT = BIT_PERIOD - 1; // Trigger update immediately
        TIM_ClearITPendingBit(TIM1, TIM_IT_Update | TIM_IT_CC3);
        TIM_ITConfig(TIM1, TIM_IT_Update | TIM_IT_CC3, ENABLE);
    }
}

static void lnet_phy_tx_break(uint8_t a) { 
    a ? GPIO_ResetBits(GPIOA, GPIO_Pin_1) : GPIO_SetBits(GPIOA, GPIO_Pin_1); 
}

static uint8_t lnet_phy_is_bus_free(void) { 
    return (GPIO_ReadInputDataBit(GPIOA, GPIO_Pin_1) == Bit_SET); 
}

static void lnet_phy_queue_rx(uint8_t d) { 
    tx_buf[tx_h] = d; 
    tx_h = (tx_h + 1) % TX_BUF_SIZE; 
}

static uint8_t lnet_phy_has_rx_data(void) { 
    return (rx_h != rx_t); 
}

static uint8_t lnet_phy_rx_read(void) { 
    uint8_t d = rx_buf[rx_t]; 
    rx_t = (rx_t + 1) % RX_BUF_SIZE; 
    return d; 
}

static lnet_phy_state_t lnet_phy_get_status(void) { 
    return global_status; 
}

static void lnet_phy_reset_status(void) { 
    global_status = LNET_PHY_STATE_IDLE; 
}

static uint8_t lnet_phy_check_break(void) { 
    uint8_t r = break_det; break_det = 0; return r; 
}

const lnet_phy_interface_t* lnet_phy_get_interface(void) {
    static const lnet_phy_interface_t driver = {
        .init = lnet_phy_init, 
        .set_break = lnet_phy_tx_break, 
        .is_bus_free = lnet_phy_is_bus_free,
        .queue_byte = lnet_phy_queue_rx, 
        .start_tx = lnet_phy_tx_start, 
        .get_status = lnet_phy_get_status,
        .reset_status = lnet_phy_reset_status, 
        .rx_available = lnet_phy_has_rx_data,
        .rx_pop = lnet_phy_rx_read, 
        .check_and_clear_break = lnet_phy_check_break
    };
    return &driver;
}