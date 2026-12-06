#include "lnet_interface.h"

// LocoNet timing constants
#define LNET_BIT_TIME_US        (60u)
#define LNET_PRIO_HIGH_BITS     (11u)
#define LNET_PRIO_NORMAL_BITS   (21u)

// Configuration for Break and Timeout
#define LNET_MAC_BREAK_DELAY    (2000u) 
#define LNET_MAC_IDLE_TIMEOUT   (500000u)

static const lnet_phy_interface_t *phy;
static const lnet_mac_interface_t *sys;

void lnet_mac_init(const lnet_phy_interface_t *p_if, const lnet_mac_interface_t *s_if) {
    phy = p_if;
    sys = s_if;
    if (phy && phy->init) phy->init();
}

void lnet_mac_task(void) {
    if (!phy || !sys) return;
    if (phy->check_and_clear_break() && sys->on_receive) sys->on_receive(0, 1);
    while (phy->rx_available()) {
        uint8_t c = phy->rx_pop();
        if (sys->on_receive) sys->on_receive(c, 0);
    }
}

/**
 * Sends a packet with LocoNet priority backoff.
 * Uses an if-statement for jitter wrap-around to save CPU cycles.
 */
int lnet_mac_send_pkt(uint8_t *data, uint8_t len) {
    uint8_t attempts = 5;
    
    
    // Base priority wait (21 bits * 60us)
    uint32_t prio_wait = LNET_PRIO_NORMAL_BITS * LNET_BIT_TIME_US;
    
    while(attempts > 0){
        // Get random multiplier (0..255)
        //Generate jitter between 0 and 180
        uint32_t jitter = (sys->get_rand ? (sys->get_rand() & 0xFF) : 0);
        if (jitter >= 181) {
            jitter -= 181; 
        }
        
        uint32_t backoff = prio_wait + jitter;
        uint32_t t_start = sys->get_time_us();
        uint32_t global_timeout = t_start + LNET_MAC_IDLE_TIMEOUT;

        // CD Backoff Loop
        while ((sys->get_time_us() - t_start) < backoff) {
            if (sys->get_time_us() > global_timeout){
                //Bus timeout
                return -2;
            } 

            if (!phy->is_bus_free()){
                //Restart time 
                t_start = sys->get_time_us();
            }

            //Process other received chars.
            lnet_mac_task();
        }

        // Transmission
        for (uint8_t i = 0; i < len; i++){
            phy->queue_byte(data[i]);
        }         
        phy->start_tx();

        // Result Monitoring
        while (1) {
            lnet_phy_state_t s = phy->get_status();
            
            if (s == LNET_PHY_TX_DONE){
                return 0;
            } 
            
            if (s == LNET_PHY_TX_COLLISION) {
                phy->set_break(1);
                uint32_t t_jam = sys->get_time_us();
                while ((sys->get_time_us() - t_jam) < LNET_MAC_BREAK_DELAY);
                phy->set_break(0);
                phy->reset_status();
                break; 
            }
        }
        attempts--;
    }
    return -1;
}