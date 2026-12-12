#ifndef _RSA_1024_H_
#define _RSA_1024_H_

#include "mbedtls/platform.h"
#include "mbedtls/md.h"
#include "mbedtls/entropy.h"
#include "mbedtls/ctr_drbg.h"
#include "mbedtls/bignum.h"
#include "mbedtls/rsa.h"
#include <commons/message.h>
#include <stdio.h>
#include <string.h>

#define RSA_TAG "RSA"

#define KEY_SIZE 1024
#define EXPONENT 65537



typedef struct {
    mbedtls_mpi N, P, Q, D, E, DP, DQ, QP;
} key_rsa_t;

typedef struct {
    char buf[260];
    size_t size;
} mbedtls_mpi_str;

typedef struct {
    mbedtls_mpi_str N, P, Q, D, E;
} key_rsa_str_t;

typedef struct {
    mbedtls_rsa_context rsa;
    mbedtls_entropy_context entropy;
    mbedtls_ctr_drbg_context ctr_drbg;
} rsa_t;


bool init_rsa(rsa_t *rsa);
void free_rsa(rsa_t *rsa);

void init_key_rsa(key_rsa_t *key_rsa);
void free_key_rsa(key_rsa_t *key_rsa);
void free_key_rsa_str(key_rsa_str_t *key_rsa_str);
bool generate_key_rsa(rsa_t *rsa, key_rsa_t *key_rsa);
void convert_key_to_str(key_rsa_t *key_rsa, key_rsa_str_t *key_rsa_str, uint8_t type);
void convert_str_to_key(key_rsa_str_t *key_rsa_str, key_rsa_t *key_rsa, uint8_t type);

bool encrypt_rsa(rsa_t *rsa, key_rsa_t *key_rsa, message_t *input, message_t *output);
bool decrypt_rsa(rsa_t *rsa, key_rsa_t *key_rsa, message_t *input, message_t *output);

#endif