#include <crypt/rsa.h>
#include <project_debug.h>
#include <freertos/FreeRTOS.h>

const char *p = "rsa_1024";

bool init_rsa(rsa_t *rsa)
{
    int exit_code = MBEDTLS_EXIT_FAILURE;

    mbedtls_rsa_init(&rsa->rsa);
    // Mbed TLS 3.x: padding/hash are configured separately. Keep the original
    // PKCS#1 v1.5 scheme with no hash, so the algorithm is unchanged.
    mbedtls_rsa_set_padding(&rsa->rsa, MBEDTLS_RSA_PKCS_V15, MBEDTLS_MD_NONE);
    mbedtls_ctr_drbg_init(&rsa->ctr_drbg);
    mbedtls_entropy_init(&rsa->entropy);
    CDT_DEBUG(INFO_LOG, RSA_TAG, "Seeding the random number generator...");

    if ((exit_code = mbedtls_ctr_drbg_seed(&rsa->ctr_drbg, mbedtls_entropy_func, &rsa->entropy,
        (const unsigned char *) p,
        strlen(p))) != 0) {
            CDT_DEBUG(ERROR_LOG, RSA_TAG, " failed\n  ! mbedtls_ctr_drbg_seed returned %d\n", exit_code);
            free_rsa(rsa);
        }
    
    return exit_code;
}

void free_rsa(rsa_t *rsa)
{
    mbedtls_rsa_free(&rsa->rsa);
    mbedtls_ctr_drbg_free(&rsa->ctr_drbg);
    mbedtls_entropy_free(&rsa->entropy);
}

void init_key_rsa(key_rsa_t *key_rsa) 
{
    mbedtls_mpi_init(&key_rsa->N);
    mbedtls_mpi_init(&key_rsa->P);
    mbedtls_mpi_init(&key_rsa->Q);
    mbedtls_mpi_init(&key_rsa->D); 
    mbedtls_mpi_init(&key_rsa->E); 
    mbedtls_mpi_init(&key_rsa->DP);
    mbedtls_mpi_init(&key_rsa->DQ); 
    mbedtls_mpi_init(&key_rsa->QP);
}
void free_key_rsa(key_rsa_t *key_rsa)
{
    mbedtls_mpi_free(&key_rsa->N);
    mbedtls_mpi_free(&key_rsa->P);
    mbedtls_mpi_free(&key_rsa->Q);
    mbedtls_mpi_free(&key_rsa->D);
    mbedtls_mpi_free(&key_rsa->E);
    mbedtls_mpi_free(&key_rsa->DP);
    mbedtls_mpi_free(&key_rsa->DQ);
    mbedtls_mpi_free(&key_rsa->QP);
}

void free_key_rsa_str(key_rsa_str_t *key_rsa_str) {
    memset(key_rsa_str->N.buf, 0, sizeof(key_rsa_str->N.buf));
    memset(key_rsa_str->E.buf, 0, sizeof(key_rsa_str->E.buf));
    memset(key_rsa_str->P.buf, 0, sizeof(key_rsa_str->P.buf));
    memset(key_rsa_str->Q.buf, 0, sizeof(key_rsa_str->Q.buf));
    memset(key_rsa_str->D.buf, 0, sizeof(key_rsa_str->D.buf));
}

void convert_key_to_str(key_rsa_t *key_rsa, key_rsa_str_t *key_rsa_str, uint8_t type)
{
    memset(key_rsa_str->N.buf, 0, sizeof(key_rsa_str->N.buf));
    memset(key_rsa_str->E.buf, 0, sizeof(key_rsa_str->E.buf));
    memset(key_rsa_str->P.buf, 0, sizeof(key_rsa_str->P.buf));
    memset(key_rsa_str->Q.buf, 0, sizeof(key_rsa_str->Q.buf));
    memset(key_rsa_str->D.buf, 0, sizeof(key_rsa_str->D.buf));

    mbedtls_mpi_write_string( &key_rsa->N, 16, key_rsa_str->N.buf, sizeof(key_rsa_str->N.buf), &key_rsa_str->N.size);
    mbedtls_mpi_write_string( &key_rsa->E, 16, key_rsa_str->E.buf, sizeof(key_rsa_str->E.buf), &key_rsa_str->E.size);
    if(type) {
        mbedtls_mpi_write_string( &key_rsa->Q, 16, key_rsa_str->Q.buf, sizeof(key_rsa_str->Q.buf), &key_rsa_str->Q.size);
        mbedtls_mpi_write_string( &key_rsa->D, 16, key_rsa_str->D.buf, sizeof(key_rsa_str->D.buf), &key_rsa_str->D.size);
        mbedtls_mpi_write_string( &key_rsa->P, 16, key_rsa_str->P.buf, sizeof(key_rsa_str->P.buf), &key_rsa_str->P.size);
    }
}
void convert_str_to_key(key_rsa_str_t *key_rsa_str, key_rsa_t *key_rsa, uint8_t type)
{
    mbedtls_mpi_read_string(&key_rsa->N, 16, key_rsa_str->N.buf);
    mbedtls_mpi_read_string(&key_rsa->E, 16, key_rsa_str->E.buf);
    if(type == 1) {
        mbedtls_mpi_read_string(&key_rsa->P, 16, key_rsa_str->P.buf);
        mbedtls_mpi_read_string(&key_rsa->Q, 16, key_rsa_str->Q.buf);
        mbedtls_mpi_read_string(&key_rsa->D, 16, key_rsa_str->D.buf);
    }
}

bool generate_key_rsa(rsa_t *rsa, key_rsa_t *key)
{
    int ret = mbedtls_rsa_gen_key(&rsa->rsa, mbedtls_ctr_drbg_random, &rsa->ctr_drbg, KEY_SIZE, EXPONENT);
    if(ret != 0) return false;
    ret = mbedtls_rsa_export(&rsa->rsa, &key->N, &key->P, &key->Q, &key->D, &key->E);
    if(ret != 0) return false;
    ret = mbedtls_rsa_export_crt(&rsa->rsa, &key->DP, &key->DQ, &key->QP);
    if(ret != 0) return false;
    return true;
}

bool encrypt_rsa(rsa_t *rsa, key_rsa_t *key_rsa, message_t *input, message_t *output)
{
    int ret = MBEDTLS_EXIT_FAILURE;

    if ((ret = mbedtls_rsa_import(&rsa->rsa, &key_rsa->N, NULL, NULL, NULL, &key_rsa->E)) != 0) {
        CDT_DEBUG(ERROR_LOG, RSA_TAG," failed\n  ! mbedtls_rsa_import returned %d\n\n",
                       ret);
        return ret;
    }
    // Mbed TLS 3.x dropped the mode argument; operation is inferred from
    // the imported key (public N/E here), i.e. the same RSAES-PKCS1-v1_5.
    ret = mbedtls_rsa_pkcs1_encrypt(&rsa->rsa, mbedtls_ctr_drbg_random,
        &rsa->ctr_drbg, input->size, input->buff, output->buff);
    if (ret != 0) {
        CDT_DEBUG(ERROR_LOG, RSA_TAG," failed\n  ! mbedtls_rsa_pkcs1_encrypt returned %d\n\n",
        ret);
        return ret;
    }
    output->size = mbedtls_rsa_get_len(&rsa->rsa);
    return !ret;
}
bool decrypt_rsa(rsa_t *rsa, key_rsa_t *key_rsa, message_t *input, message_t *output)
{
    int ret = MBEDTLS_EXIT_FAILURE;
    if ((ret = mbedtls_rsa_import(&rsa->rsa, &key_rsa->N, &key_rsa->P, &key_rsa->Q, &key_rsa->D, &key_rsa->E)) != 0) {
        CDT_DEBUG(ERROR_LOG, RSA_TAG," failed\n  ! mbedtls_rsa_import returned %d\n\n",
                       ret);
        return !ret;
    }
    if ((ret = mbedtls_rsa_complete(&rsa->rsa)) != 0) {
        CDT_DEBUG(ERROR_LOG, RSA_TAG," failed\n  ! mbedtls_rsa_complete returned %d\n\n",
                       ret);
        return !ret;
    }
    // Mbed TLS 3.x dropped the mode argument; the imported private key makes
    // this a private-key RSAES-PKCS1-v1_5 decryption, as before.
    size_t olen = 0;
    ret = mbedtls_rsa_pkcs1_decrypt(&rsa->rsa, mbedtls_ctr_drbg_random,
        &rsa->ctr_drbg, &olen, input->buff, output->buff, sizeof(output->buff));

    if (ret != 0) {
        CDT_DEBUG(ERROR_LOG, RSA_TAG," failed\n  ! mbedtls_rsa_pkcs1_decrypt returned %d\n\n",
                        ret);
        return !ret;
    }
    output->size = olen;

    return !ret;
}
