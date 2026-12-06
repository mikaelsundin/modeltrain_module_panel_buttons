#ifndef CRC7_H
#define CRC7_H

#include <stdint.h>
#include <stddef.h>

uint8_t crc7_calculate(const uint8_t *data, size_t len);

#endif
