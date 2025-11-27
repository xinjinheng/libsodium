#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sodium.h>

/* Test empty string */
static const unsigned char test_bin[] = {
    0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07,
    0x08, 0x09, 0x0a, 0x0b, 0x0c, 0x0d, 0x0e, 0x0f
};
static const size_t test_bin_len = sizeof test_bin / sizeof test_bin[0];

/* Error callback to capture errors */
static int g_last_error = SODIUM_OK;
static char g_last_error_message[1024] = {0};

static void error_callback(int error_code, const char *function_name, const char *file_name, int line_number, const char *message)
{
    g_last_error = error_code;
    snprintf(g_last_error_message, sizeof g_last_error_message, "%s() in %s:%d: %s", function_name, file_name, line_number, message);
    printf("Error callback: %s\n", g_last_error_message);
}

/* Test null pointer handling */
static int test_null_pointer(void)
{
    char hex[64];
    unsigned char bin[32];
    size_t bin_len;
    void *ptr;
    int ret;

    printf("\n=== Testing null pointer handling ===\n");

    /* Test sodium_bin2hex with null hex */
    g_last_error = SODIUM_OK;
    g_last_error_message[0] = 0;
    ptr = sodium_bin2hex(NULL, sizeof hex, test_bin, test_bin_len);
    if (ptr != NULL || g_last_error != SODIUM_ERR_NULL_POINTER) {
        printf("FAIL: sodium_bin2hex with null hex\n");
        return 1;
    }
    printf("PASS: sodium_bin2hex with null hex\n");

    /* Test sodium_bin2hex with null bin */
    g_last_error = SODIUM_OK;
    g_last_error_message[0] = 0;
    ptr = sodium_bin2hex(hex, sizeof hex, NULL, test_bin_len);
    if (ptr != NULL || g_last_error != SODIUM_ERR_NULL_POINTER) {
        printf("FAIL: sodium_bin2hex with null bin\n");
        return 1;
    }
    printf("PASS: sodium_bin2hex with null bin\n");

    /* Test sodium_hex2bin with null bin */
    g_last_error = SODIUM_OK;
    g_last_error_message[0] = 0;
    ret = sodium_hex2bin(NULL, sizeof bin, "00010203", 8, NULL, &bin_len, NULL);
    if (ret != -1 || g_last_error != SODIUM_ERR_NULL_POINTER) {
        printf("FAIL: sodium_hex2bin with null bin\n");
        return 1;
    }
    printf("PASS: sodium_hex2bin with null bin\n");

    /* Test sodium_hex2bin with null hex */
    g_last_error = SODIUM_OK;
    g_last_error_message[0] = 0;
    ret = sodium_hex2bin(bin, sizeof bin, NULL, 8, NULL, &bin_len, NULL);
    if (ret != -1 || g_last_error != SODIUM_ERR_NULL_POINTER) {
        printf("FAIL: sodium_hex2bin with null hex\n");
        return 1;
    }
    printf("PASS: sodium_hex2bin with null hex\n");

    /* Test sodium_memzero with null pointer */
    g_last_error = SODIUM_OK;
    g_last_error_message[0] = 0;
    sodium_memzero(NULL, 16);
    if (g_last_error != SODIUM_ERR_NULL_POINTER) {
        printf("FAIL: sodium_memzero with null pointer\n");
        return 1;
    }
    printf("PASS: sodium_memzero with null pointer\n");

    /* Test sodium_memcmp with null b1 */
    g_last_error = SODIUM_OK;
    g_last_error_message[0] = 0;
    ret = sodium_memcmp(NULL, test_bin, test_bin_len);
    if (ret != -1 || g_last_error != SODIUM_ERR_NULL_POINTER) {
        printf("FAIL: sodium_memcmp with null b1\n");
        return 1;
    }
    printf("PASS: sodium_memcmp with null b1\n");

    /* Test sodium_memcmp with null b2 */
    g_last_error = SODIUM_OK;
    g_last_error_message[0] = 0;
    ret = sodium_memcmp(test_bin, NULL, test_bin_len);
    if (ret != -1 || g_last_error != SODIUM_ERR_NULL_POINTER) {
        printf("FAIL: sodium_memcmp with null b2\n");
        return 1;
    }
    printf("PASS: sodium_memcmp with null b2\n");

    /* Test sodium_pad with null padded_buflen_p */
    g_last_error = SODIUM_OK;
    g_last_error_message[0] = 0;
    ret = sodium_pad(NULL, bin, test_bin_len, 16, sizeof bin);
    if (ret != -1 || g_last_error != SODIUM_ERR_NULL_POINTER) {
        printf("FAIL: sodium_pad with null padded_buflen_p\n");
        return 1;
    }
    printf("PASS: sodium_pad with null padded_buflen_p\n");

    /* Test sodium_pad with null buf */
    g_last_error = SODIUM_OK;
    g_last_error_message[0] = 0;
    ret = sodium_pad(&bin_len, NULL, test_bin_len, 16, sizeof bin);
    if (ret != -1 || g_last_error != SODIUM_ERR_NULL_POINTER) {
        printf("FAIL: sodium_pad with null buf\n");
        return 1;
    }
    printf("PASS: sodium_pad with null buf\n");

    /* Test sodium_unpad with null unpadded_buflen_p */
    g_last_error = SODIUM_OK;
    g_last_error_message[0] = 0;
    ret = sodium_unpad(NULL, test_bin, test_bin_len, 16);
    if (ret != -1 || g_last_error != SODIUM_ERR_NULL_POINTER) {
        printf("FAIL: sodium_unpad with null unpadded_buflen_p\n");
        return 1;
    }
    printf("PASS: sodium_unpad with null unpadded_buflen_p\n");

    /* Test sodium_unpad with null buf */
    g_last_error = SODIUM_OK;
    g_last_error_message[0] = 0;
    ret = sodium_unpad(&bin_len, NULL, test_bin_len, 16);
    if (ret != -1 || g_last_error != SODIUM_ERR_NULL_POINTER) {
        printf("FAIL: sodium_unpad with null buf\n");
        return 1;
    }
    printf("PASS: sodium_unpad with null buf\n");

    /* Test sodium_free with null pointer */
    g_last_error = SODIUM_OK;
    g_last_error_message[0] = 0;
    sodium_free(NULL);
    if (g_last_error != SODIUM_ERR_INVALID_PARAMETER) {
        printf("FAIL: sodium_free with null pointer\n");
        return 1;
    }
    printf("PASS: sodium_free with null pointer\n");

    return 0;
}

/* Test memory operation handling */
static int test_memory_operations(void)
{
    void *ptr;
    size_t bin_len;
    unsigned char bin[32];
    int ret;

    printf("\n=== Testing memory operation handling ===\n");

    /* Test sodium_malloc with zero size */
    g_last_error = SODIUM_OK;
    g_last_error_message[0] = 0;
    ptr = sodium_malloc(0);
    if (ptr != NULL || g_last_error != SODIUM_ERR_INVALID_PARAMETER) {
        printf("FAIL: sodium_malloc with zero size\n");
        return 1;
    }
    printf("PASS: sodium_malloc with zero size\n");

    /* Test sodium_malloc with very large size */
    g_last_error = SODIUM_OK;
    g_last_error_message[0] = 0;
    ptr = sodium_malloc(SIZE_MAX);
    if (ptr != NULL || g_last_error != SODIUM_ERR_OUT_OF_MEMORY) {
        printf("FAIL: sodium_malloc with very large size\n");
        return 1;
    }
    printf("PASS: sodium_malloc with very large size\n");

    /* Test sodium_allocarray with zero count */
    g_last_error = SODIUM_OK;
    g_last_error_message[0] = 0;
    ptr = sodium_allocarray(0, 16);
    if (ptr != NULL || g_last_error != SODIUM_ERR_INVALID_PARAMETER) {
        printf("FAIL: sodium_allocarray with zero count\n");
        return 1;
    }
    printf("PASS: sodium_allocarray with zero count\n");

    /* Test sodium_allocarray with zero size */
    g_last_error = SODIUM_OK;
    g_last_error_message[0] = 0;
    ptr = sodium_allocarray(16, 0);
    if (ptr != NULL || g_last_error != SODIUM_ERR_INVALID_PARAMETER) {
        printf("FAIL: sodium_allocarray with zero size\n");
        return 1;
    }
    printf("PASS: sodium_allocarray with zero size\n");

    /* Test sodium_allocarray with overflow */
    g_last_error = SODIUM_OK;
    g_last_error_message[0] = 0;
    ptr = sodium_allocarray(SIZE_MAX / 16 + 1, 16);
    if (ptr != NULL || g_last_error != SODIUM_ERR_OUT_OF_MEMORY) {
        printf("FAIL: sodium_allocarray with overflow\n");
        return 1;
    }
    printf("PASS: sodium_allocarray with overflow\n");

    /* Test sodium_bin2hex with insufficient buffer */
    g_last_error = SODIUM_OK;
    g_last_error_message[0] = 0;
    ptr = sodium_bin2hex(bin, test_bin_len * 2, test_bin, test_bin_len);
    if (ptr != NULL || g_last_error != SODIUM_ERR_INVALID_LENGTH) {
        printf("FAIL: sodium_bin2hex with insufficient buffer\n");
        return 1;
    }
    printf("PASS: sodium_bin2hex with insufficient buffer\n");

    /* Test sodium_hex2bin with insufficient buffer */
    g_last_error = SODIUM_OK;
    g_last_error_message[0] = 0;
    ret = sodium_hex2bin(bin, 2, "00010203", 8, NULL, &bin_len, NULL);
    if (ret != -1 || g_last_error != SODIUM_ERR_INVALID_LENGTH) {
        printf("FAIL: sodium_hex2bin with insufficient buffer\n");
        return 1;
    }
    printf("PASS: sodium_hex2bin with insufficient buffer\n");

    /* Test sodium_pad with insufficient buffer */
    g_last_error = SODIUM_OK;
    g_last_error_message[0] = 0;
    ret = sodium_pad(&bin_len, bin, test_bin_len, 32, sizeof bin);
    if (ret != -1 || g_last_error != SODIUM_ERR_INVALID_LENGTH) {
        printf("FAIL: sodium_pad with insufficient buffer\n");
        return 1;
    }
    printf("PASS: sodium_pad with insufficient buffer\n");

    /* Test sodium_memzero with zero length */
    g_last_error = SODIUM_OK;
    g_last_error_message[0] = 0;
    sodium_memzero(bin, 0);
    if (g_last_error != SODIUM_ERR_INVALID_LENGTH) {
        printf("FAIL: sodium_memzero with zero length\n");
        return 1;
    }
    printf("PASS: sodium_memzero with zero length\n");

    return 0;
}

/* Test error retrieval functions */
static int test_error_retrieval(void)
{
    int ret;
    const char *message;

    printf("\n=== Testing error retrieval functions ===\n");

    /* Test sodium_error_last and sodium_error_last_message */
    g_last_error = SODIUM_OK;
    g_last_error_message[0] = 0;
    sodium_memzero(NULL, 16);
    ret = sodium_error_last();
    message = sodium_error_last_message();
    if (ret != SODIUM_ERR_NULL_POINTER || strcmp(message, g_last_error_message) != 0) {
        printf("FAIL: sodium_error_last or sodium_error_last_message\n");
        return 1;
    }
    printf("PASS: sodium_error_last and sodium_error_last_message\n");

    /* Test sodium_error_clear */
    sodium_error_clear();
    ret = sodium_error_last();
    message = sodium_error_last_message();
    if (ret != SODIUM_OK || strcmp(message, "No error") != 0) {
        printf("FAIL: sodium_error_clear\n");
        return 1;
    }
    printf("PASS: sodium_error_clear\n");

    return 0;
}

/* Test network timeout functions */
static int test_network_functions(void)
{
    uint32_t timeout, max_retries, retry_interval;

    printf("\n=== Testing network timeout functions ===\n");

    /* Test sodium_network_set_timeout and sodium_network_get_timeout */
    sodium_network_set_timeout(10000);
    timeout = sodium_network_get_timeout();
    if (timeout != 10000) {
        printf("FAIL: sodium_network_set_timeout or sodium_network_get_timeout\n");
        return 1;
    }
    printf("PASS: sodium_network_set_timeout and sodium_network_get_timeout\n");

    /* Test sodium_network_set_retry_params and sodium_network_get_retry_params */
    sodium_network_set_retry_params(5, 2000);
    sodium_network_get_retry_params(&max_retries, &retry_interval);
    if (max_retries != 5 || retry_interval != 2000) {
        printf("FAIL: sodium_network_set_retry_params or sodium_network_get_retry_params\n");
        return 1;
    }
    printf("PASS: sodium_network_set_retry_params and sodium_network_get_retry_params\n");

    return 0;
}

int main(void)
{
    int ret;

    /* Initialize libsodium */
    if (sodium_init() < 0) {
        printf("Failed to initialize libsodium\n");
        return 1;
    }

    /* Set custom error callback */
    sodium_error_set_callback(error_callback);

    /* Run tests */
    ret = test_null_pointer();
    if (ret != 0) {
        return ret;
    }

    ret = test_memory_operations();
    if (ret != 0) {
        return ret;
    }

    ret = test_error_retrieval();
    if (ret != 0) {
        return ret;
    }

    ret = test_network_functions();
    if (ret != 0) {
        return ret;
    }

    printf("\n=== All tests passed ===\n");

    return 0;
}
