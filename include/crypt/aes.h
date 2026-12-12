#ifndef _AES_H_
#define _AES_H_

#include <stdio.h>

void aes_encrypt(uint8_t *input, uint8_t *output, uint8_t *key, uint8_t *iv);
void ase_decrypt(uint8_t *input, uint8_t *output, uint8_t *key, uint8_t *iv);

#endif