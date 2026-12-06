#include "iap.h"
#include "config.h"


/* Settings Area (Last 4 Pages) */
#define SETTINGS_BASE_ADDR   (FLASH_START_ADDR + FLASH_TOTAL_SIZE - (4 * FLASH_PAGE_SIZE))

/* Individual Page Addresses */
#define SETTINGS_ADDR0       (SETTINGS_BASE_ADDR + (0 * FLASH_PAGE_SIZE)) // 0x08003F00
#define SETTINGS_ADDR1       (SETTINGS_BASE_ADDR + (1 * FLASH_PAGE_SIZE)) // 0x08003F40
#define SETTINGS_ADDR2       (SETTINGS_BASE_ADDR + (2 * FLASH_PAGE_SIZE)) // 0x08003F80
#define SETTINGS_ADDR3       (SETTINGS_BASE_ADDR + (3 * FLASH_PAGE_SIZE)) // 0x08003FC0



/**
 * @brief Get Node ID, stored in CH32V003 config area.
 * The ch32v003_multidrop_bootloader can write new id.
 */
uint8_t node_get_bus_id(void){
    return *(uint8_t*)0x1FFFF804;
}

/**
 * @brief Get firmware ID, stored in CH32V003 config area.
 * The ch32v003_multidrop_bootloader can write new id.
 */
uint8_t node_get_fw_id(void){
    return *(uint8_t*)0x1FFFF806;
}


