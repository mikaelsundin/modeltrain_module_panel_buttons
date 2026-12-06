#include "iap.h"

/* Jump Table Base Addresses lives in the bootloader */
#define ADDR_FLASH_WRITE        0x1FFFF00C
#define ADDR_FLASH_ERASE        0x1FFFF010
#define ADDR_FLASH_WRITE_OPT    0x1FFFF014
#define ADDR_CRC32_CALC         0x1FFFF018

/* Function Pointer Type Definitions */
typedef void (*FlashWriteFn)(uint32_t, uint8_t*);
typedef void (*FlashEraseFn)(uint32_t);
typedef void (*FlashWriteOptionFn)(uint8_t, uint8_t);
typedef uint32_t (*Crc32CalcFn)(const uint8_t*, size_t);

void flash_write(uint32_t adr, uint8_t *data) {
    ((FlashWriteFn)ADDR_FLASH_WRITE)(adr, data);
}

void flash_erase(uint32_t adr) {
    ((FlashEraseFn)ADDR_FLASH_ERASE)(adr);
}

void flash_write_option_data(uint8_t data0, uint8_t data1) {
    ((FlashWriteOptionFn)ADDR_FLASH_WRITE_OPT)(data0, data1);
}

uint32_t crc32_calc(const uint8_t *data, size_t len) {
    return ((Crc32CalcFn)ADDR_CRC32_CALC)(data, len);
}

