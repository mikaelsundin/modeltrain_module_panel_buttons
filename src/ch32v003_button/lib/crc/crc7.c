#include "crc7.h"

// CRC-7/MMC polynomial: x^7 + x^3 + 1
static const uint8_t crc7_table[16] = {
    0x00, 0x09, 0x12, 0x1B,
    0x24, 0x2D, 0x36, 0x3F,
    0x48, 0x41, 0x5A, 0x53,
    0x6C, 0x65, 0x7E, 0x77
};

uint8_t crc7_calculate(const uint8_t *data, size_t len)
{
    uint8_t crc = 0;

    while (len--)
    {
        crc ^= *data++;

        crc = ((crc << 4) ^ crc7_table[crc >> 4]) & 0x7F;
        crc = ((crc << 4) ^ crc7_table[crc >> 4]) & 0x7F;
    }

    return crc;
}

