#ifndef IAP_H
#define IAP_H

#include <stdint.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/* CH32V003 Flash Memory Layout */
#define FLASH_START_ADDR     0x08000000   /* Main Flash start address */
#define FLASH_SIZE           (16 * 1024)  /* 16 KB total capacity */
#define FLASH_PAGE_SIZE      64           /* Page size for writes */
#define FLASH_END_ADDR       (FLASH_START_ADDR + FLASH_SIZE)


/* These functions reside in the BSL code region to save space in the APP. */
void flash_write(uint32_t adr, uint8_t *data);
void flash_erase(uint32_t adr);
void flash_write_option_data(uint8_t data0, uint8_t data1);
uint32_t crc32_calc(const uint8_t *data, size_t len);

#ifdef __cplusplus
}
#endif

#endif // IAP_H
