#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "sodium.h"

/* Custom exception handler */
static void custom_exception_handler(const sodium_exception_info_t *info) {
    printf("\n[EXCEPTION] Type: %d\n", info->type);
    printf("[EXCEPTION] Function: %s\n", info->function_name);
    printf("[EXCEPTION] File: %s\n", info->file_name);
    printf("[EXCEPTION] Line: %d\n", info->line_number);
    printf("[EXCEPTION] Message: %s\n", info->message);
    
    /* Log to file or perform other error handling */
}

/* Custom memory audit handler */
static void custom_memory_audit_handler(const sodium_memory_audit_entry_t *entry) {
    printf("\n[MEMORY AUDIT] Operation: %s\n", entry->operation);
    printf("[MEMORY AUDIT] Pointer: %p\n", entry->ptr);
    printf("[MEMORY AUDIT] Size: %zu\n", entry->size);
    printf("[MEMORY AUDIT] Error Code: %d\n", entry->error_code);
    
    /* Log memory operations for debugging */
}

/* Example: Secure message encryption with error handling */
int encrypt_message(const unsigned char *message, size_t message_len,
                   const unsigned char *key, const unsigned char *nonce,
                   unsigned char *ciphertext, size_t ciphertext_max_len,
                   size_t *ciphertext_len) {
    int result = SODIUM_SUCCESS;
    
    /* Check for null pointers */
    if (message == NULL || key == NULL || nonce == NULL ||
        ciphertext == NULL || ciphertext_len == NULL) {
        sodium_exception_raise(SODIUM_EXCEPTION_NULL_POINTER,
                              __FUNCTION__, __FILE__, __LINE__,
                              "Null pointer in encrypt_message");
        return SODIUM_ERROR_NULL_POINTER;
    }
    
    /* Check buffer sizes */
    size_t required_len = crypto_secretbox_MACBYTES + message_len;
    if (ciphertext_max_len < required_len) {
        sodium_exception_raise(SODIUM_EXCEPTION_BUFFER_TOO_SMALL,
                              __FUNCTION__, __FILE__, __LINE__,
                              "Ciphertext buffer too small");
        return SODIUM_ERROR_BUFFER_TOO_SMALL;
    }
    
    /* Perform encryption */
    if (crypto_secretbox_easy(ciphertext, message, message_len, nonce, key) != 0) {
        sodium_exception_raise(SODIUM_EXCEPTION_UNKNOWN,
                              __FUNCTION__, __FILE__, __LINE__,
                              "Encryption failed");
        return SODIUM_ERROR_GENERIC;
    }
    
    *ciphertext_len = required_len;
    return result;
}

/* Example: Network operation with timeout and retry */
int perform_network_operation(const char *server_address, int port) {
    int result = SODIUM_SUCCESS;
    
    /* Configure network settings */
    sodium_network_config_t config = sodium_network_config_get_default();
    config.timeout_ms = 3000;      /* 3 second timeout */
    config.retry_count = 2;        /* 2 retries */
    config.retry_interval_ms = 500;/* 500ms between retries */
    sodium_network_config_set_current(&config);
    
    /* Start network operation */
    sodium_network_retry_begin();
    
    do {
        /* Simulate network operation */
        printf("\nAttempting to connect to %s:%d...", server_address, port);
        
        /* Check for timeout before operation */
        if (sodium_network_check_timeout() == SODIUM_ERROR_NETWORK_TIMEOUT) {
            printf("Timeout!");
            result = SODIUM_ERROR_NETWORK_TIMEOUT;
            break;
        }
        
        /* Simulate network delay */
        #ifdef _WIN32
        Sleep(1000);
        #else
        usleep(1000000);
        #endif
        
        /* Simulate successful connection */
        printf("Connected!");
        result = SODIUM_SUCCESS;
        break;
        
    } while (sodium_network_retry_should_retry());
    
    /* End network operation */
    sodium_network_retry_end();
    
    return result;
}

/* Example: Memory allocation with error handling */
void *safe_allocation(size_t size) {
    void *ptr = sodium_malloc(size);
    if (ptr == NULL) {
        sodium_exception_raise(SODIUM_EXCEPTION_MEMORY_ALLOC,
                              __FUNCTION__, __FILE__, __LINE__,
                              "Memory allocation failed");
    }
    return ptr;
}

int main(void) {
    int result = 0;
    
    printf("libsodium Error Handling Example\n");
    printf("================================\n");
    
    /* Initialize libsodium */
    if (sodium_init() < 0) {
        printf("Failed to initialize libsodium\n");
        return 1;
    }
    
    /* Configure error handling */
    sodium_exception_enable(1);
    sodium_exception_set_handler(custom_exception_handler);
    sodium_memory_audit_enable(1);
    sodium_memory_audit_set_handler(custom_memory_audit_handler);
    sodium_stack_trace_enable(1);
    
    printf("\n1. Testing Memory Allocation\n");
    printf("===========================");
    
    /* Test normal memory allocation */
    void *normal_ptr = safe_allocation(32);
    if (normal_ptr != NULL) {
        printf("\n✓ Normal memory allocation succeeded");
        sodium_free(normal_ptr);
    } else {
        printf("\n✗ Normal memory allocation failed");
        result = 1;
    }
    
    /* Test extreme memory allocation (should fail) */
    void *extreme_ptr = safe_allocation(SIZE_MAX);
    if (extreme_ptr == NULL) {
        printf("\n✓ Extreme memory allocation properly rejected");
    } else {
        printf("\n✗ Extreme memory allocation should have failed");
        sodium_free(extreme_ptr);
        result = 1;
    }
    
    printf("\n\n2. Testing Message Encryption\n");
    printf("=============================");
    
    /* Generate key and nonce */
    unsigned char key[crypto_secretbox_KEYBYTES];
    unsigned char nonce[crypto_secretbox_NONCEBYTES];
    sodium_randombytes_buf(key, sizeof(key));
    sodium_randombytes_buf(nonce, sizeof(nonce));
    
    /* Test message encryption */
    const char *message = "Hello, libsodium!";
    size_t message_len = strlen(message);
    unsigned char ciphertext[128];
    size_t ciphertext_len;
    
    result = encrypt_message((const unsigned char *) message, message_len,
                            key, nonce, ciphertext, sizeof(ciphertext),
                            &ciphertext_len);
    
    if (result == SODIUM_SUCCESS) {
        printf("\n✓ Message encryption succeeded");
        printf("\n  Message: %s", message);
        printf("\n  Ciphertext length: %zu bytes", ciphertext_len);
    } else {
        printf("\n✗ Message encryption failed");
        result = 1;
    }
    
    printf("\n\n3. Testing Network Timeout\n");
    printf("==========================");
    
    /* Test network operation (simulated) */
    result = perform_network_operation("example.com", 443);
    if (result == SODIUM_SUCCESS) {
        printf("\n✓ Network operation succeeded");
    } else {
        printf("\n✗ Network operation failed");
        result = 1;
    }
    
    printf("\n\n4. Testing Stack Trace\n");
    printf("=====================");
    
    /* Get and display stack trace */
    char *trace = sodium_stack_trace_get();
    if (trace != NULL) {
        printf("\n✓ Stack trace obtained:");
        printf("\n%s", trace);
        sodium_stack_trace_free(trace);
    } else {
        printf("\n✗ Failed to get stack trace");
        result = 1;
    }
    
    printf("\n\n5. Testing Null Pointer Detection\n");
    printf("================================");
    
    /* Test null pointer detection (should trigger exception) */
    unsigned char buf[32];
    sodium_memzero(NULL, 32);  /* This should trigger a null pointer exception */
    
    if (result == 0) {
        printf("\n\n✓ All examples completed successfully!");
    } else {
        printf("\n\n✗ Some examples failed");
    }
    
    printf("\n\nCleaning up...\n");
    
    /* Disable error handling */
    sodium_exception_enable(0);
    sodium_memory_audit_enable(0);
    sodium_stack_trace_enable(0);
    
    return result;
}
