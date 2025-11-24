
#include "crypto_generichash.h"
#include "randombytes.h"
#include "error_handling.h"

size_t
crypto_generichash_bytes_min(void)
{
    return crypto_generichash_BYTES_MIN;
}

size_t
crypto_generichash_bytes_max(void)
{
    return crypto_generichash_BYTES_MAX;
}

size_t
crypto_generichash_bytes(void)
{
    return crypto_generichash_BYTES;
}

size_t
crypto_generichash_keybytes_min(void)
{
    return crypto_generichash_KEYBYTES_MIN;
}

size_t
crypto_generichash_keybytes_max(void)
{
    return crypto_generichash_KEYBYTES_MAX;
}

size_t
crypto_generichash_keybytes(void)
{
    return crypto_generichash_KEYBYTES;
}

const char *
crypto_generichash_primitive(void)
{
    return crypto_generichash_PRIMITIVE;
}

size_t
crypto_generichash_statebytes(void)
{
    return (sizeof(crypto_generichash_state) + (size_t) 63U) & ~(size_t) 63U;
}

int
crypto_generichash(unsigned char *out, size_t outlen, const unsigned char *in,
                   unsigned long long inlen, const unsigned char *key,
                   size_t keylen)
{
    SODIUM_CHECK_NULL(out, -1);
    if (outlen < crypto_generichash_BYTES_MIN || outlen > crypto_generichash_BYTES_MAX) {
        sodium_trigger_error(SODIUM_ERROR_INVALID_PARAM,
                            "Invalid output length",
                            "crypto_generichash", __FILE__, __LINE__, NULL);
        return -1;
    }
    return crypto_generichash_blake2b(out, outlen, in, inlen, key, keylen);
}

int
crypto_generichash_init(crypto_generichash_state *state,
                        const unsigned char *key,
                        const size_t keylen, const size_t outlen)
{
    SODIUM_CHECK_NULL(state, -1);
    if (outlen > 0 && (outlen < crypto_generichash_BYTES_MIN || outlen > crypto_generichash_BYTES_MAX)) {
        sodium_trigger_error(SODIUM_ERROR_INVALID_PARAM,
                            "Invalid output length",
                            "crypto_generichash_init", __FILE__, __LINE__, NULL);
        return -1;
    }
    if (key != NULL && (keylen < crypto_generichash_KEYBYTES_MIN || keylen > crypto_generichash_KEYBYTES_MAX)) {
        sodium_trigger_error(SODIUM_ERROR_INVALID_PARAM,
                            "Invalid key length",
                            "crypto_generichash_init", __FILE__, __LINE__, NULL);
        return -1;
    }
    return crypto_generichash_blake2b_init
        ((crypto_generichash_blake2b_state *) state, key, keylen, outlen);
}

int
crypto_generichash_update(crypto_generichash_state *state,
                          const unsigned char *in,
                          unsigned long long inlen)
{
    SODIUM_CHECK_NULL(state, -1);
    /* in can be NULL if inlen is 0 */
    if (in == NULL && inlen > 0) {
        sodium_trigger_error(SODIUM_ERROR_NULL_POINTER,
                            "Null input pointer with non-zero length",
                            "crypto_generichash_update", __FILE__, __LINE__, NULL);
        return -1;
    }
    return crypto_generichash_blake2b_update
        ((crypto_generichash_blake2b_state *) state, in, inlen);
}

int
crypto_generichash_final(crypto_generichash_state *state,
                         unsigned char *out, const size_t outlen)
{
    SODIUM_CHECK_NULL(state, -1);
    SODIUM_CHECK_NULL(out, -1);
    if (outlen < crypto_generichash_BYTES_MIN || outlen > crypto_generichash_BYTES_MAX) {
        sodium_trigger_error(SODIUM_ERROR_INVALID_PARAM,
                            "Invalid output length",
                            "crypto_generichash_final", __FILE__, __LINE__, NULL);
        return -1;
    }
    return crypto_generichash_blake2b_final
        ((crypto_generichash_blake2b_state *) state, out, outlen);
}

void
crypto_generichash_keygen(unsigned char k[crypto_generichash_KEYBYTES])
{
    SODIUM_CHECK_NULL(k, );
    randombytes_buf(k, crypto_generichash_KEYBYTES);
}
