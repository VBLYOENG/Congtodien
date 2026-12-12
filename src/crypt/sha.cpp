#include <crypt\sha.h>
#include <string.h>

void sha256(uint8_t *input, uint16_t in_len, uint8_t *output)
{
    mbedtls_md_context_t ctx;
    mbedtls_md_init(&ctx);
    mbedtls_md_setup(&ctx, mbedtls_md_info_from_type(MBEDTLS_MD_SHA256), 0);
    mbedtls_md_starts(&ctx); 
    mbedtls_md_update(&ctx, (const unsigned char *) input, in_len); 
    mbedtls_md_finish(&ctx, output); 
    mbedtls_md_free(&ctx);
}