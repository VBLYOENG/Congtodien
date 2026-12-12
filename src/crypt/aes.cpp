#include <string.h>
#include <aes/esp_aes.h>
#include <crypt\aes.h>

void aes_encrypt(uint8_t *input, uint8_t *output, uint8_t *key, uint8_t *iv)
{
    memset(output, 0, sizeof(output));
    esp_aes_context ctx;
    esp_aes_init(&ctx);
    esp_aes_setkey(&ctx, key, 256);
    esp_aes_crypt_cbc(&ctx, ESP_AES_ENCRYPT, sizeof(input), iv, input, output);
    esp_aes_free( &ctx );
}
void ase_decrypt(uint8_t *input, uint8_t *output, uint8_t *key, uint8_t *iv)
{
    memset(output, 0, sizeof(output));
    esp_aes_context ctx;
    esp_aes_init(&ctx);
    esp_aes_setkey(&ctx, key, 256);
    esp_aes_crypt_cbc(&ctx, ESP_AES_DECRYPT, sizeof(input), iv, input, output);
    esp_aes_free(&ctx);
}
