#ifndef LNET_INTERFACE_H
#define LNET_INTERFACE_H

#include <stdint.h>

/**
 * @brief LNET MAC LAYER
 */
typedef enum {
    LNET_PHY_STATE_IDLE = 0,
    LNET_PHY_TX,
    LNET_PHY_TX_DONE,
    LNET_PHY_TX_COLLISION
} lnet_phy_state_t;


/**
 * @brief LNET MAC LAYER
 */
typedef struct {
    uint32_t (*get_time_us)(void);
    uint32_t (*get_rand)(void);
    void (*on_receive)(uint8_t rxchar, uint8_t isbreak);
} lnet_mac_interface_t;

/**
 * @brief LNET PHy LAYER
 */
typedef struct {
    void (*init)(void);
    void (*set_break)(uint8_t active);
    uint8_t (*is_bus_free)(void);
    void (*queue_byte)(uint8_t data);
    void (*start_tx)(void);
    lnet_phy_state_t (*get_status)(void);
    void (*reset_status)(void);
    uint8_t (*rx_available)(void);
    uint8_t (*rx_pop)(void);
    uint8_t (*check_and_clear_break)(void);
} lnet_phy_interface_t;

#endif

