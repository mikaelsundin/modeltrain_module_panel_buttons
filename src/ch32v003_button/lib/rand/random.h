#ifndef _RANDOM_H
#define _RANDOM_H

#include <stdint.h>

void rand_init(void);
uint32_t rand_next(void);
uint32_t rand_next_limited(uint32_t min, uint32_t max);


#endif