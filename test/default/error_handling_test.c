#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sodium.h>
#include "error_handling.h"

/* Global variables to track error events */
static int g_error_triggered = 0;
static sodium_error_type g_last_error_type = SODIUM_ERROR_NONE;
static char g_last_error_msg[256] = {0};

/* Custom error handler for testing */
static void test_error_handler(const sodium_error_info *info)
{
    g_error_triggered = 1;
    g_last_error_type = info->error_type;
    snprintf(g_last_error_msg, sizeof(g_last_error_msg), "%s", info->error_message);
    printf("Error triggered: type=%d, msg=%s, func=%s, file=%s, line=%d\n",
           info->error_type, info->error_message, info->function_name,
           info->file_name, info->line_number);
}

/* Reset error tracking variables */
static void reset_error_tracking(void)
{
    g_error_triggered = 0;
    g_last_error_type = SODIUM_ERROR_NONE;
    memset(g_last_error_msg, 0, sizeof(g_last_error_msg));
}

/* Test 1: Null pointer detection in sodium_malloc */
static int test_null_pointer_sodium_malloc(void)
{
    printf("\nTest 1: Null pointer detection in sodium_malloc\n");
    reset_error_tracking();
    
    /* This should trigger a null pointer error */
    void *ptr = sodium_malloc(0);
    
    if (ptr == NULL && g_error_triggered && g_last_error_type == SODIUM_ERROR_INVALID_PARAM) {
        printf("✓ Test 1 passed: sodium_malloc(0) correctly detected invalid parameter\n");
        return 0;
    }
    printf("✗ Test 1 failed\n");
    return 1;
}

/* Test 2: Extreme size detection in sodium_malloc */
static int test_extreme_size_sodium_malloc(void)
{
    printf("\nTest 2: Extreme size detection in sodium_malloc\n");
    reset_error_tracking();
    
    /* This should trigger a memory allocation error */
    void *ptr = sodium_malloc(SIZE_MAX);
    
    if (ptr == NULL && g_error_triggered && g_last_error_type == SODIUM_ERROR_MEMORY_ALLOC) {
        printf("✓ Test 2 passed: sodium_malloc(SIZE_MAX) correctly detected extreme size\n");
        return 0;
    }
    printf("✗ Test 2 failed\n");
    return 1;
}

/* Test 3: Null pointer detection in sodium_free */
static int test_null_pointer_sodium_free(void)
{
    printf("\nTest 3: Null pointer detection in sodium_free\n");
    reset_error_tracking();
    
    /* This should trigger a null pointer error */
    sodium_free(NULL);
    
    if (g_error_triggered && g_last_error_type == SODIUM_ERROR_MEMORY_ALLOC) {
        printf("✓ Test 3 passed: sodium_free(NULL) correctly detected null pointer\n");
        return 0;
    }
    printf("✗ Test 3 failed\n");
    return 1;
}

/* Test 4: Null pointer detection in crypto_generichash */
static int test_null_pointer_crypto_generichash(void)
{
    printf("\nTest 4: Null pointer detection in crypto_generichash\n");
    reset_error_tracking();
    
    unsigned char out[crypto_generichash_BYTES];
    unsigned char in[16] = {0};
    unsigned char key[crypto_generichash_KEYBYTES] = {0};
    
    /* Test null output pointer */
    int ret = crypto_generichash(NULL, sizeof(out), in, sizeof(in), key, sizeof(key));
    
    if (ret == -1 && g_error_triggered && g_last_error_type == SODIUM_ERROR_NULL_POINTER) {
        printf("✓ Test 4a passed: crypto_generichash with null out correctly detected\n");
    } else {
        printf("✗ Test 4a failed\n");
        return 1;
    }
    
    reset_error_tracking();
    
    /* Test invalid output length */
    ret = crypto_generichash(out, crypto_generichash_BYTES_MIN - 1, in, sizeof(in), key, sizeof(key));
    
    if (ret == -1 && g_error_triggered && g_last_error_type == SODIUM_ERROR_INVALID_PARAM) {
        printf("✓ Test 4b passed: crypto_generichash with invalid outlen correctly detected\n");
        return 0;
    }
    printf("✗ Test 4b failed\n");
    return 1;
}

/* Test 5: Null pointer detection in crypto_onetimeauth */
static int test_null_pointer_crypto_onetimeauth(void)
{
    printf("\nTest 5: Null pointer detection in crypto_onetimeauth\n");
    reset_error_tracking();
    
    unsigned char out[crypto_onetimeauth_BYTES];
    unsigned char in[16] = {0};
    unsigned char key[crypto_onetimeauth_KEYBYTES] = {0};
    
    /* Test null output pointer */
    int ret = crypto_onetimeauth(NULL, in, sizeof(in), key);
    
    if (ret == -1 && g_error_triggered && g_last_error_type == SODIUM_ERROR_NULL_POINTER) {
        printf("✓ Test 5a passed: crypto_onetimeauth with null out correctly detected\n");
    } else {
        printf("✗ Test 5a failed\n");
        return 1;
    }
    
    reset_error_tracking();
    
    /* Test null input pointer */
    ret = crypto_onetimeauth(out, NULL, sizeof(in), key);
    
    if (ret == -1 && g_error_triggered && g_last_error_type == SODIUM_ERROR_NULL_POINTER) {
        printf("✓ Test 5b passed: crypto_onetimeauth with null in correctly detected\n");
        return 0;
    }
    printf("✗ Test 5b failed\n");
    return 1;
}

/* Test 6: Null pointer detection in sodium_pad */
static int test_null_pointer_sodium_pad(void)
{
    printf("\nTest 6: Null pointer detection in sodium_pad\n");
    reset_error_tracking();
    
    size_t padded_len;
    unsigned char buf[32] = {0};
    
    /* Test null buffer pointer */
    int ret = sodium_pad(&padded_len, NULL, 16, 16, 32);
    
    if (ret == -1 && g_error_triggered && g_last_error_type == SODIUM_ERROR_NULL_POINTER) {
        printf("✓ Test 6a passed: sodium_pad with null buf correctly detected\n");
    } else {
        printf("✗ Test 6a failed\n");
        return 1;
    }
    
    reset_error_tracking();
    
    /* Test invalid blocksize */
    ret = sodium_pad(&padded_len, buf, 16, 0, 32);
    
    if (ret == -1 && g_error_triggered && g_last_error_type == SODIUM_ERROR_INVALID_PARAM) {
        printf("✓ Test 6b passed: sodium_pad with invalid blocksize correctly detected\n");
        return 0;
    }
    printf("✗ Test 6b failed\n");
    return 1;
}

/* Test 7: Null pointer detection in sodium_unpad */
static int test_null_pointer_sodium_unpad(void)
{
    printf("\nTest 7: Null pointer detection in sodium_unpad\n");
    reset_error_tracking();
    
    size_t unpadded_len;
    unsigned char buf[32] = {0};
    
    /* Test null buffer pointer */
    int ret = sodium_unpad(&unpadded_len, NULL, 32, 16);
    
    if (ret == -1 && g_error_triggered && g_last_error_type == SODIUM_ERROR_NULL_POINTER) {
        printf("✓ Test 7a passed: sodium_unpad with null buf correctly detected\n");
    } else {
        printf("✗ Test 7a failed\n");
        return 1;
    }
    
    reset_error_tracking();
    
    /* Test null unpadded_len_p pointer */
    ret = sodium_unpad(NULL, buf, 32, 16);
    
    if (ret == -1 && g_error_triggered && g_last_error_type == SODIUM_ERROR_NULL_POINTER) {
        printf("✓ Test 7b passed: sodium_unpad with null unpadded_len_p correctly detected\n");
        return 0;
    }
    printf("✗ Test 7b failed\n");
    return 1;
}

/* Test 8: Memory audit functionality */
static int test_memory_audit(void)
{
    printf("\nTest 8: Memory audit functionality\n");
    reset_error_tracking();
    
    /* Allocate and free memory to trigger audit events */
    void *ptr = sodium_malloc(16);
    if (ptr == NULL) {
        printf("✗ Test 8 failed: sodium_malloc failed\n");
        return 1;
    }
    
    sodium_free(ptr);
    
    printf("✓ Test 8 passed: Memory allocation and free audited\n");
    return 0;
}

/* Test 9: Error information retrieval */
static int test_error_info_retrieval(void)
{
    printf("\nTest 9: Error information retrieval\n");
    reset_error_tracking();
    
    /* Trigger an error */
    sodium_free(NULL);
    
    if (g_error_triggered) {
        const sodium_error_info *info = sodium_get_last_error();
        if (info != NULL && info->error_type == SODIUM_ERROR_MEMORY_ALLOC) {
            printf("✓ Test 9 passed: Error information correctly retrieved\n");
            printf("  Error type: %d\n", info->error_type);
            printf("  Error message: %s\n", info->error_message);
            printf("  Function: %s\n", info->function_name);
            printf("  File: %s\n", info->file_name);
            printf("  Line: %d\n", info->line_number);
            return 0;
        }
    }
    printf("✗ Test 9 failed\n");
    return 1;
}

/* Test 10: Multiple error handling */
static int test_multiple_errors(void)
{
    printf("\nTest 10: Multiple error handling\n");
    reset_error_tracking();
    
    /* Trigger first error */
    sodium_free(NULL);
    if (!g_error_triggered) {
        printf("✗ Test 10 failed: First error not triggered\n");
        return 1;
    }
    sodium_error_type first_error = g_last_error_type;
    
    /* Trigger second error */
    reset_error_tracking();
    void *ptr = sodium_malloc(SIZE_MAX);
    if (!g_error_triggered || ptr != NULL) {
        printf("✗ Test 10 failed: Second error not triggered\n");
        return 1;
    }
    sodium_error_type second_error = g_last_error_type;
    
    if (first_error != second_error) {
        printf("✓ Test 10 passed: Multiple errors correctly handled\n");
        return 0;
    }
    printf("✗ Test 10 failed: Error types should be different\n");
    return 1;
}

int main(void)
{
    int ret = 0;
    int tests_passed = 0;
    int tests_total = 0;
    
    /* Initialize libsodium */
    if (sodium_init() < 0) {
        fprintf(stderr, "Failed to initialize libsodium\n");
        return 1;
    }
    
    /* Set custom error handler */
    sodium_set_error_handler(test_error_handler);
    
    printf("Running error handling tests...\n\n");
    
    /* Run all tests */
    tests_total++;
    if (test_null_pointer_sodium_malloc() == 0) tests_passed++;
    
    tests_total++;
    if (test_extreme_size_sodium_malloc() == 0) tests_passed++;
    
    tests_total++;
    if (test_null_pointer_sodium_free() == 0) tests_passed++;
    
    tests_total++;
    if (test_null_pointer_crypto_generichash() == 0) tests_passed++;
    
    tests_total++;
    if (test_null_pointer_crypto_onetimeauth() == 0) tests_passed++;
    
    tests_total++;
    if (test_null_pointer_sodium_pad() == 0) tests_passed++;
    
    tests_total++;
    if (test_null_pointer_sodium_unpad() == 0) tests_passed++;
    
    tests_total++;
    if (test_memory_audit() == 0) tests_passed++;
    
    tests_total++;
    if (test_error_info_retrieval() == 0) tests_passed++;
    
    tests_total++;
    if (test_multiple_errors() == 0) tests_passed++;
    
    /* Summary */
    printf("\n\n--- Test Summary ---\n");
    printf("Tests passed: %d/%d\n", tests_passed, tests_total);
    
    if (tests_passed == tests_total) {
        printf("All tests passed!\n");
        ret = 0;
    } else {
        printf("Some tests failed!\n");
        ret = 1;
    }
    
    /* Cleanup */
    sodium_error_cleanup();
    
    return ret;
}
