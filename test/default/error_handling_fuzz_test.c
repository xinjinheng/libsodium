#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "sodium.h"

/* Fuzz test configuration */
#define FUZZ_TEST_ITERATIONS 10000
#define MAX_BUFFER_SIZE 1024
#define MAX_MEMORY_SIZE (1024 * 1024)

/* Global variables for test statistics */
static volatile int exception_count = 0;
static volatile int audit_count = 0;

/* Simple exception handler for fuzz testing */
static void fuzz_exception_handler(const sodium_exception_info_t *info) {
    exception_count++;
    
    /* Only print every 1000 exceptions to avoid too much output */
    if (exception_count % 1000 == 0) {
        printf("\nException #%d: type=%d, func=%s, msg=%s",
               exception_count, info->type, info->function_name, info->message);
    }
}

/* Simple memory audit handler for fuzz testing */
static void fuzz_memory_audit_handler(const sodium_memory_audit_entry_t *entry) {
    audit_count++;
    
    /* Only print every 1000 audits to avoid too much output */
    if (audit_count % 1000 == 0) {
        printf("\nAudit #%d: op=%s, err=%d",
               audit_count, entry->operation, entry->error_code);
    }
}

/* Generate random buffer */
static void generate_random_buffer(unsigned char *buf, size_t size) {
    for (size_t i = 0; i < size; i++) {
        buf[i] = (unsigned char) (rand() & 0xFF);
    }
}

/* Fuzz test for sodium_malloc and sodium_free */
static void fuzz_test_memory_allocation(void) {
    printf("\n\n--- Fuzz testing memory allocation ---");
    
    for (int i = 0; i < FUZZ_TEST_ITERATIONS; i++) {
        size_t size = (size_t) rand();
        
        /* Sometimes use extreme sizes */
        if (rand() % 100 == 0) {
            size = SIZE_MAX / 2 + (size_t) rand();
        } else if (rand() % 50 == 0) {
            size = 0;
        } else {
            size = size % MAX_MEMORY_SIZE;
        }
        
        void *ptr = sodium_malloc(size);
        if (ptr != NULL) {
            sodium_free(ptr);
        }
    }
    
    printf("\nMemory allocation fuzz test completed");
}

/* Fuzz test for sodium_allocarray */
static void fuzz_test_allocarray(void) {
    printf("\n\n--- Fuzz testing sodium_allocarray ---");
    
    for (int i = 0; i < FUZZ_TEST_ITERATIONS; i++) {
        size_t count = (size_t) rand();
        size_t size = (size_t) rand();
        
        /* Sometimes use sizes that might cause overflow */
        if (rand() % 100 == 0) {
            count = SIZE_MAX / 2;
            size = 3;
        } else {
            count = count % 1024;
            size = size % 1024;
        }
        
        void *ptr = sodium_allocarray(count, size);
        if (ptr != NULL) {
            sodium_free(ptr);
        }
    }
    
    printf("\nAllocarray fuzz test completed");
}

/* Fuzz test for sodium_memzero */
static void fuzz_test_memzero(void) {
    printf("\n\n--- Fuzz testing sodium_memzero ---");
    unsigned char buf[MAX_BUFFER_SIZE];
    
    for (int i = 0; i < FUZZ_TEST_ITERATIONS; i++) {
        size_t len = (size_t) rand();
        unsigned char *ptr = buf;
        
        /* Sometimes use null pointer */
        if (rand() % 100 == 0) {
            ptr = NULL;
        }
        
        /* Sometimes use extreme lengths */
        if (rand() % 100 == 0) {
            len = SIZE_MAX / 2 + (size_t) rand();
        } else if (rand() % 50 == 0) {
            len = 0;
        } else {
            len = len % MAX_BUFFER_SIZE;
        }
        
        sodium_memzero(ptr, len);
    }
    
    printf("\nMemzero fuzz test completed");
}

/* Fuzz test for sodium_memcmp */
static void fuzz_test_memcmp(void) {
    printf("\n\n--- Fuzz testing sodium_memcmp ---");
    unsigned char buf1[MAX_BUFFER_SIZE];
    unsigned char buf2[MAX_BUFFER_SIZE];
    
    generate_random_buffer(buf1, MAX_BUFFER_SIZE);
    generate_random_buffer(buf2, MAX_BUFFER_SIZE);
    
    for (int i = 0; i < FUZZ_TEST_ITERATIONS; i++) {
        size_t len = (size_t) rand();
        unsigned char *ptr1 = buf1;
        unsigned char *ptr2 = buf2;
        
        /* Sometimes use null pointers */
        if (rand() % 100 == 0) {
            ptr1 = NULL;
        }
        if (rand() % 100 == 0) {
            ptr2 = NULL;
        }
        
        /* Sometimes use extreme lengths */
        if (rand() % 100 == 0) {
            len = SIZE_MAX / 2 + (size_t) rand();
        } else if (rand() % 50 == 0) {
            len = 0;
        } else {
            len = len % MAX_BUFFER_SIZE;
        }
        
        sodium_memcmp(ptr1, ptr2, len);
    }
    
    printf("\nMemcmp fuzz test completed");
}

/* Fuzz test for sodium_pad */
static void fuzz_test_pad(void) {
    printf("\n\n--- Fuzz testing sodium_pad ---");
    unsigned char buf[MAX_BUFFER_SIZE];
    
    generate_random_buffer(buf, MAX_BUFFER_SIZE);
    
    for (int i = 0; i < FUZZ_TEST_ITERATIONS; i++) {
        size_t padded_len;
        size_t unpadded_buflen = (size_t) rand() % MAX_BUFFER_SIZE;
        size_t blocksize = (size_t) rand() % 128 + 1;
        size_t max_buflen = (size_t) rand() % MAX_BUFFER_SIZE;
        unsigned char *ptr = buf;
        
        /* Sometimes use null pointer */
        if (rand() % 100 == 0) {
            ptr = NULL;
        }
        
        /* Sometimes use invalid blocksize */
        if (rand() % 100 == 0) {
            blocksize = 0;
        } else if (rand() % 100 == 0) {
            blocksize = SIZE_MAX / 2;
        }
        
        sodium_pad(&padded_len, ptr, unpadded_buflen, blocksize, max_buflen);
    }
    
    printf("\nPad fuzz test completed");
}

/* Fuzz test for sodium_unpad */
static void fuzz_test_unpad(void) {
    printf("\n\n--- Fuzz testing sodium_unpad ---");
    unsigned char buf[MAX_BUFFER_SIZE];
    
    generate_random_buffer(buf, MAX_BUFFER_SIZE);
    
    for (int i = 0; i < FUZZ_TEST_ITERATIONS; i++) {
        size_t unpadded_len;
        size_t padded_buflen = (size_t) rand() % MAX_BUFFER_SIZE;
        size_t blocksize = (size_t) rand() % 128 + 1;
        unsigned char *ptr = buf;
        
        /* Sometimes use null pointer */
        if (rand() % 100 == 0) {
            ptr = NULL;
        }
        
        /* Sometimes use invalid blocksize */
        if (rand() % 100 == 0) {
            blocksize = 0;
        } else if (rand() % 100 == 0) {
            blocksize = SIZE_MAX / 2;
        }
        
        sodium_unpad(&unpadded_len, ptr, padded_buflen, blocksize);
    }
    
    printf("\nUnpad fuzz test completed");
}

/* Fuzz test for network timeout functionality */
static void fuzz_test_network_timeout(void) {
    printf("\n\n--- Fuzz testing network timeout ---");
    
    for (int i = 0; i < 100; i++) {
        /* Random timeout configuration */
        sodium_network_config_t config;
        config.timeout_ms = (unsigned int) rand() % 1000;
        config.retry_count = (unsigned int) rand() % 10;
        config.retry_interval_ms = (unsigned int) rand() % 100;
        
        sodium_network_config_set_current(&config);
        
        /* Start network operation */
        sodium_network_retry_begin();
        
        /* Random delay */
        int delay_ms = (int) rand() % 2000;
        #ifdef _WIN32
        Sleep(delay_ms);
        #else
        usleep(delay_ms * 1000);
        #endif
        
        /* Check for timeout */
        sodium_network_check_timeout();
        
        /* End network operation */
        sodium_network_retry_end();
    }
    
    printf("\nNetwork timeout fuzz test completed");
}

int main(void) {
    printf("Running libsodium error handling fuzz tests...");
    
    /* Initialize random seed */
    srand((unsigned int) time(NULL));
    
    /* Initialize libsodium */
    if (sodium_init() < 0) {
        printf("\nFailed to initialize libsodium");
        return 1;
    }
    
    /* Set custom handlers */
    sodium_exception_set_handler(fuzz_exception_handler);
    sodium_memory_audit_set_handler(fuzz_memory_audit_handler);
    
    /* Enable all exception handling */
    sodium_exception_enable(1);
    sodium_memory_audit_enable(1);
    sodium_stack_trace_enable(0); /* Disable stack trace for fuzz testing */
    
    /* Run all fuzz tests */
    fuzz_test_memory_allocation();
    fuzz_test_allocarray();
    fuzz_test_memzero();
    fuzz_test_memcmp();
    fuzz_test_pad();
    fuzz_test_unpad();
    fuzz_test_network_timeout();
    
    /* Summary */
    printf("\n\n--- Fuzz Test Summary ---\n");
    printf("Total exceptions caught: %d\n", exception_count);
    printf("Total memory audits recorded: %d\n", audit_count);
    printf("Fuzz testing completed successfully!\n");
    
    return 0;
}
