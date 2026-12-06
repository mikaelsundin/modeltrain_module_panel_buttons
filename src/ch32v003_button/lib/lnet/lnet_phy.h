#ifndef LNET_PHY_H
#define LNET_PHY_H

#include "lnet_interface.h"
const lnet_phy_interface_t* lnet_phy_get_interface(void);

void LNET_PHY_SetLED0(uint8_t level);
void LNET_PHY_SetLED1(uint8_t level);

#endif

