#ifndef _SHA_H_
#define _SHA_H_

#include "mbedtls/md.h"
#include <stdio.h>

void sha256(uint8_t *input, uint16_t in_len, uint8_t *output);

#endif