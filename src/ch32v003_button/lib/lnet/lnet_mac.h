#ifndef LNET_MAC_H
#define LNET_MAC_H

#include "lnet_interface.h"

void lnet_mac_init(const lnet_phy_interface_t *p_if, const lnet_mac_interface_t *s_if);
void lnet_mac_task(void);
int lnet_mac_send_pkt(uint8_t *data, uint8_t len);



#endif

