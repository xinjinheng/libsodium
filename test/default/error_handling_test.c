#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "sodium.h"

/* Global variables for test handlers */
static volatile int exception_caught = 0;
static volatile sodium_exception_type_t last_exception_type;
static volatile const char *last_exception_function;
static volatile const char *last_exception_file;
static volatile int last_exception_line;
static volatile const char *last_exception_message;

static volatile int memory_audit_caught = 0;
static volatile const char *last_audit_operation;
static volatile void *last_audit_ptr;
static volatile size_t last_audit_size;
static volatile int last_audit_error_code;

/* Custom exception handler for testing */
static void test_exception_handler(const sodium_exception_info_t *info) {
    exception_caught = 1;
    last_exception_type = info->type;
    last_exception_function = info->function_name;
    last_exception_file = info->file_name;
    last_exception_line = info->line_number;
    last_exception_message = info->message;
    
    printf("Exception caught: type=%d, func=%s, file=%s, line=%d, msg=%s\n",
           info->type, info->function_name, info->file_name, info->line_number, info->message);
}

/* Custom memory audit handler for testing */
static void test_memory_audit_handler(const sodium_memory_audit_entry_t *entry) {
    memory_audit_caught = 1;
    last_audit_operation = entry->operation;
    last_audit_ptr = entry->ptr;
    last_audit_size = entry->size;
    last_audit_error_code = entry->error_code;
    
    printf("Memory audit: op=%s, ptr=%p, size=%zu, err=%d\n",
           entry->operation, entry->ptr, entry->size, entry->error_code);
}

/* Test null pointer detection */
static int test_null_pointer_detection(void) {
    int result = 0;
    unsigned char buf[32];
    
    printf("\n--- Testing null pointer detection ---");
    
    /* Test sodium_memzero with null pointer */
    exception_caught = 0;
    sodium_memzero(NULL, 32);
    if (exception_caught && last_exception_type == SODIUM_EXCEPTION_NULL_POINTER) {
        printf("\n✓ sodium_memzero null pointer test passed");
    } else {
        printf("\n✗ sodium_memzero null pointer test failed");
        result = 1;
    }
    
    /* Test sodium_memcmp with null pointers */
    exception_caught = 0;
    sodium_memcmp(NULL, buf, 32);
    if (exception_caught && last_exception_type == SODIUM_EXCEPTION_NULL_POINTER) {
        printf("\n✓ sodium_memcmp null pointer test 1 passed");
    } else {
        printf("\n✗ sodium_memcmp null pointer test 1 failed");
        result = 1;
    }
    
    exception_caught = 0;
    sodium_memcmp(buf, NULL, 32);
    if (exception_caught && last_exception_type == SODIUM_EXCEPTION_NULL_POINTER) {
        printf("\n✓ sodium_memcmp null pointer test 2 passed");
    } else {
        printf("\n✗ sodium_memcmp null pointer test 2 failed");
        result = 1;
    }
    
    /* Test sodium_pad with null buffer */
    exception_caught = 0;
    size_t padded_len;
    sodium_pad(&padded_len, NULL, 16, 16, 32);
    if (exception_caught && last_exception_type == SODIUM_EXCEPTION_NULL_POINTER) {
        printf("\n✓ sodium_pad null pointer test passed");
    } else {
        printf("\n✗ sodium_pad null pointer test failed");
        result = 1;
    }
    
    /* Test sodium_unpad with null pointers */
    exception_caught = 0;
    size_t unpadded_len;
    sodium_unpad(&unpadded_len, NULL, 32, 16);
    if (exception_caught && last_exception_type == SODIUM_EXCEPTION_NULL_POINTER) {
        printf("\n✓ sodium_unpad null pointer test 1 passed");
    } else {
        printf("\n✗ sodium_unpad null pointer test 1 failed");
        result = 1;
    }
    
    exception_caught = 0;
    sodium_unpad(NULL, buf, 32, 16);
    if (exception_caught && last_exception_type == SODIUM_EXCEPTION_NULL_POINTER) {
        printf("\n✓ sodium_unpad null pointer test 2 passed");
    } else {
        printf("\n✗ sodium_unpad null pointer test 2 failed");
        result = 1;
    }
    
    return result;
}

/* Test memory operation safety */
static int test_memory_operation_safety(void) {
    int result = 0;
    unsigned char buf[64];
    
    printf("\n\n--- Testing memory operation safety ---");
    
    /* Test sodium_malloc with extreme size */
    exception_caught = 0;
    void *ptr = sodium_malloc(SIZE_MAX);
    if (exception_caught && last_exception_type == SODIUM_EXCEPTION_MEMORY_SIZE && ptr == NULL) {
        printf("\n✓ sodium_malloc extreme size test passed");
    } else {
        printf("\n✗ sodium_malloc extreme size test failed");
        if (ptr != NULL) {
            sodium_free(ptr);
        }
        result = 1;
    }
    
    /* Test sodium_malloc with zero size */
    exception_caught = 0;
    ptr = sodium_malloc(0);
    if (exception_caught && last_exception_type == SODIUM_EXCEPTION_MEMORY_SIZE && ptr == NULL) {
        printf("\n✓ sodium_malloc zero size test passed");
    } else {
        printf("\n✗ sodium_malloc zero size test failed");
        if (ptr != NULL) {
            sodium_free(ptr);
        }
        result = 1;
    }
    
    /* Test sodium_allocarray with overflow */
    exception_caught = 0;
    ptr = sodium_allocarray(SIZE_MAX, 2);
    if (exception_caught && last_exception_type == SODIUM_EXCEPTION_MEMORY_SIZE && ptr == NULL) {
        printf("\n✓ sodium_allocarray overflow test passed");
    } else {
        printf("\n✗ sodium_allocarray overflow test failed");
        if (ptr != NULL) {
            sodium_free(ptr);
        }
        result = 1;
    }
    
    /* Test sodium_pad with buffer overflow */
    exception_caught = 0;
    size_t padded_len;
    sodium_pad(&padded_len, buf, 32, 16, 32); /* Exactly fills buffer */
    if (!exception_caught) {
        printf("\n✓ sodium_pad exact size test passed");
    } else {
        printf("\n✗ sodium_pad exact size test failed");
        result = 1;
    }
    
    exception_caught = 0;
    sodium_pad(&padded_len, buf, 33, 16, 32); /* Overflows buffer */
    if (exception_caught && last_exception_type == SODIUM_EXCEPTION_BUFFER_OVERFLOW) {
        printf("\n✓ sodium_pad buffer overflow test passed");
    } else {
        printf("\n✗ sodium_pad buffer overflow test failed");
        result = 1;
    }
    
    /* Test sodium_unpad with invalid size */
    exception_caught = 0;
    size_t unpadded_len;
    sodium_unpad(&unpadded_len, buf, 15, 16); /* Too small */
    if (exception_caught && last_exception_type == SODIUM_EXCEPTION_BUFFER_OVERFLOW) {
        printf("\n✓ sodium_unpad small size test passed");
    } else {
        printf("\n✗ sodium_unpad small size test failed");
        result = 1;
    }
    
    return result;
}

/* Test memory audit functionality */
static int test_memory_audit(void) {
    int result = 0;
    
    printf("\n\n--- Testing memory audit functionality ---");
    
    /* Enable memory audit */
    sodium_memory_audit_enable(1);
    sodium_memory_audit_set_handler(test_memory_audit_handler);
    
    /* Test normal malloc */
    memory_audit_caught = 0;
    void *ptr = sodium_malloc(32);
    if (memory_audit_caught && last_audit_error_code == SODIUM_SUCCESS && ptr != NULL) {
        printf("\n✓ sodium_malloc audit test passed");
    } else {
        printf("\n✗ sodium_malloc audit test failed");
        result = 1;
    }
    
    /* Test free */
    memory_audit_caught = 0;
    sodium_free(ptr);
    /* Note: sodium_free doesn't currently call audit, but we could add it */
    
    /* Test failed malloc */
    memory_audit_caught = 0;
    ptr = sodium_malloc(SIZE_MAX);
    if (memory_audit_caught && last_audit_error_code == SODIUM_ERROR_MEMORY_SIZE && ptr == NULL) {
        printf("\n✓ sodium_malloc failed audit test passed");
    } else {
        printf("\n✗ sodium_malloc failed audit test failed");
        result = 1;
    }
    
    /* Disable memory audit */
    sodium_memory_audit_enable(0);
    
    return result;
}

/* Test network timeout functionality */
static int test_network_timeout(void) {
    int result = 0;
    
    printf("\n\n--- Testing network timeout functionality ---");
    
    /* Configure short timeout */
    sodium_network_config_t config = sodium_network_config_get_default();
    config.timeout_ms = 100; /* 100ms timeout */
    sodium_network_config_set_current(&config);
    
    /* Start network operation */
    sodium_network_retry_begin();
    
    /* Simulate long operation */
    printf("\nWaiting for timeout...");
    #ifdef _WIN32
    Sleep(200);
    #else
    usleep(200000);
    #endif
    
    /* Check for timeout */
    exception_caught = 0;
    int timeout_result = sodium_network_check_timeout();
    if (exception_caught && last_exception_type == SODIUM_EXCEPTION_NETWORK_TIMEOUT && timeout_result == SODIUM_ERROR_NETWORK_TIMEOUT) {
        printf("\n✓ Network timeout test passed");
    } else {
        printf("\n✗ Network timeout test failed");
        result = 1;
    }
    
    /* End network operation */
    sodium_network_retry_end();
    
    /* Restore default config */
    sodium_network_config_set_current(&sodium_network_config_get_default());
    
    return result;
}

/* Test network retry functionality */
static int test_network_retry(void) {
    int result = 0;
    
    printf("\n\n--- Testing network retry functionality ---");
    
    /* Configure retry settings */
    sodium_network_config_t config = sodium_network_config_get_default();
    config.retry_count = 2;
    config.retry_interval_ms = 10;
    sodium_network_config_set_current(&config);
    
    /* Start network retry */
    sodium_network_retry_begin();
    
    /* Test retries */
    int retry_count = 0;
    while (sodium_network_retry_should_retry()) {
        retry_count++;
        printf("\nRetry attempt %d", retry_count);
    }
    
    if (retry_count == config.retry_count) {
        printf("\n✓ Network retry test passed (got %d retries)", retry_count);
    } else {
        printf("\n✗ Network retry test failed (got %d retries, expected %d)", retry_count, config.retry_count);
        result = 1;
    }
    
    /* End network retry */
    sodium_network_retry_end();
    
    /* Restore default config */
    sodium_network_config_set_current(&sodium_network_config_get_default());
    
    return result;
}

/* Test stack trace functionality */
static int test_stack_trace(void) {
    int result = 0;
    
    printf("\n\n--- Testing stack trace functionality ---");
    
    /* Enable stack trace */
    sodium_stack_trace_enable(1);
    
    /* Get stack trace */
    char *trace = sodium_stack_trace_get();
    if (trace != NULL) {
        printf("\n✓ Stack trace obtained successfully");
        printf("\nStack trace:\n%s", trace);
        sodium_stack_trace_free(trace);
    } else {
        printf("\n✗ Failed to get stack trace");
        result = 1;
    }
    
    /* Disable stack trace */
    sodium_stack_trace_enable(0);
    
    return result;
}

/* Test exception handling enable/disable */
static int test_exception_enable_disable(void) {
    int result = 0;
    
    printf("\n\n--- Testing exception enable/disable ---");
    
    /* Disable exceptions */
    sodium_exception_enable(0);
    
    /* Test null pointer operation */
    exception_caught = 0;
    sodium_memzero(NULL, 32);
    if (!exception_caught) {
        printf("\n✓ Exception disable test passed");
    } else {
        printf("\n✗ Exception disable test failed");
        result = 1;
    }
    
    /* Enable exceptions */
    sodium_exception_enable(1);
    
    /* Test null pointer operation again */
    exception_caught = 0;
    sodium_memzero(NULL, 32);
    if (exception_caught) {
        printf("\n✓ Exception enable test passed");
    } else {
        printf("\n✗ Exception enable test failed");
        result = 1;
    }
    
    return result;
}

int main(void) {
    int result = 0;
    
    printf("Running libsodium error handling tests...");
    
    /* Initialize libsodium */
    if (sodium_init() < 0) {
        printf("\nFailed to initialize libsodium");
        return 1;
    }
    
    /* Set custom exception handler */
    sodium_exception_set_handler(test_exception_handler);
    
    /* Run all tests */
    result += test_null_pointer_detection();
    result += test_memory_operation_safety();
    result += test_memory_audit();
    result += test_network_timeout();
    result += test_network_retry();
    result += test_stack_trace();
    result += test_exception_enable_disable();
    
    /* Summary */
    printf("\n\n--- Test Summary ---\n");
    if (result == 0) {
        printf("✓ All %d tests passed!\n", 7);
    } else {
        printf("✗ %d test(s) failed out of %d\n", result, 7);
    }
    
    return result;
}
