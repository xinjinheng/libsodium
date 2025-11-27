#ifndef sodium_error_handling_H
#define sodium_error_handling_H

#include "export.h"
#include <stddef.h>
#include <stdint.h>
#include <signal.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Error code definitions */
#define SODIUM_SUCCESS              0
#define SODIUM_ERROR_NULL_POINTER   -1
#define SODIUM_ERROR_MEMORY_ALLOC   -2
#define SODIUM_ERROR_MEMORY_SIZE    -3
#define SODIUM_ERROR_BUFFER_OVERFLOW -4
#define SODIUM_ERROR_INVALID_LENGTH -5
#define SODIUM_ERROR_NETWORK_TIMEOUT -6
#define SODIUM_ERROR_NETWORK_INTERRUPT -7
#define SODIUM_ERROR_RETRY_EXHAUSTED -8
#define SODIUM_ERROR_UNKNOWN        -99

/* Exception types */
typedef enum {
    SODIUM_EXCEPTION_NONE,
    SODIUM_EXCEPTION_NULL_POINTER,
    SODIUM_EXCEPTION_MEMORY_ALLOC,
    SODIUM_EXCEPTION_MEMORY_SIZE,
    SODIUM_EXCEPTION_BUFFER_OVERFLOW,
    SODIUM_EXCEPTION_INVALID_LENGTH,
    SODIUM_EXCEPTION_NETWORK_TIMEOUT,
    SODIUM_EXCEPTION_NETWORK_INTERRUPT,
    SODIUM_EXCEPTION_RETRY_EXHAUSTED,
    SODIUM_EXCEPTION_UNKNOWN
} sodium_exception_type_t;

/* Exception information structure */
typedef struct {
    sodium_exception_type_t type;
    const char *function_name;
    const char *file_name;
    int line_number;
    const char *message;
    void *user_data;
} sodium_exception_info_t;

/* Exception handler callback type */
typedef void (*sodium_exception_handler_t)(const sodium_exception_info_t *info);

/* Network timeout configuration */
typedef struct {
    uint32_t timeout_ms;     /* Timeout in milliseconds */
    uint32_t retry_count;    /* Number of retry attempts */
    uint32_t retry_interval_ms; /* Interval between retries in milliseconds */
} sodium_network_config_t;

/* Memory audit log entry */
typedef struct {
    const char *operation;   /* Memory operation type (malloc, free, etc.) */
    void *ptr;               /* Memory pointer */
    size_t size;             /* Memory size */
    const char *function_name;
    const char *file_name;
    int line_number;
    int error_code;          /* Error code if operation failed */
} sodium_memory_audit_entry_t;

/* Memory audit callback type */
typedef void (*sodium_memory_audit_handler_t)(const sodium_memory_audit_entry_t *entry);

/* Enable/disable exception handling (default: enabled) */
SODIUM_EXPORT
void sodium_exception_enable(int enable);

/* Set custom exception handler */
SODIUM_EXPORT
sodium_exception_handler_t sodium_exception_set_handler(sodium_exception_handler_t handler);

/* Get last exception information */
SODIUM_EXPORT
sodium_exception_info_t *sodium_exception_get_last(void);

/* Raise an exception */
SODIUM_EXPORT
void sodium_exception_raise(sodium_exception_type_t type,
                            const char *function_name,
                            const char *file_name,
                            int line_number,
                            const char *message,
                            void *user_data);

/* Check for null pointer and raise exception if found */
#define SODIUM_CHECK_NULL(ptr, func, file, line) \
    do { \
        if ((ptr) == NULL) { \
            sodium_exception_raise(SODIUM_EXCEPTION_NULL_POINTER, \
                                  (func), (file), (line), \
                                  "Null pointer detected", NULL); \
            return SODIUM_ERROR_NULL_POINTER; \
        } \
    } while (0)

/* Check for buffer overflow */
#define SODIUM_CHECK_BUFFER_SIZE(buffer_size, required_size, func, file, line) \
    do { \
        if ((buffer_size) < (required_size)) { \
            sodium_exception_raise(SODIUM_EXCEPTION_BUFFER_OVERFLOW, \
                                  (func), (file), (line), \
                                  "Buffer overflow detected", NULL); \
            return SODIUM_ERROR_BUFFER_OVERFLOW; \
        } \
    } while (0)

/* Check for valid length (non-negative and within bounds) */
#define SODIUM_CHECK_LENGTH(len, max_len, func, file, line) \
    do { \
        if ((len) > (max_len) || (len) == 0) { \
            sodium_exception_raise(SODIUM_EXCEPTION_INVALID_LENGTH, \
                                  (func), (file), (line), \
                                  "Invalid length detected", NULL); \
            return SODIUM_ERROR_INVALID_LENGTH; \
        } \
    } while (0)

/* Check for memory allocation failure */
#define SODIUM_CHECK_ALLOC(ptr, func, file, line) \
    do { \
        if ((ptr) == NULL) { \
            sodium_exception_raise(SODIUM_EXCEPTION_MEMORY_ALLOC, \
                                  (func), (file), (line), \
                                  "Memory allocation failed", NULL); \
            return SODIUM_ERROR_MEMORY_ALLOC; \
        } \
    } while (0)

/* Memory audit functions */
SODIUM_EXPORT
void sodium_memory_audit_enable(int enable);

SODIUM_EXPORT
sodium_memory_audit_handler_t sodium_memory_audit_set_handler(sodium_memory_audit_handler_t handler);

SODIUM_EXPORT
void sodium_memory_audit_log(const char *operation,
                             void *ptr,
                             size_t size,
                             const char *function_name,
                             const char *file_name,
                             int line_number,
                             int error_code);

/* Network configuration functions */
SODIUM_EXPORT
sodium_network_config_t sodium_network_config_get_default(void);

SODIUM_EXPORT
sodium_network_config_t sodium_network_config_set_default(const sodium_network_config_t *config);

SODIUM_EXPORT
sodium_network_config_t sodium_network_config_get_current(void);

SODIUM_EXPORT
sodium_network_config_t sodium_network_config_set_current(const sodium_network_config_t *config);

/* Network timeout check */
SODIUM_EXPORT
int sodium_network_check_timeout(void);

/* Network retry helper */
SODIUM_EXPORT
int sodium_network_retry_begin(void);

SODIUM_EXPORT
int sodium_network_retry_should_retry(void);

SODIUM_EXPORT
void sodium_network_retry_end(void);

/* Stack trace functions (platform dependent) */
SODIUM_EXPORT
int sodium_stack_trace_enable(int enable);

SODIUM_EXPORT
char *sodium_stack_trace_get(void);

SODIUM_EXPORT
void sodium_stack_trace_free(char *trace);

#ifdef __cplusplus
}
#endif

#endif /* sodium_error_handling_H */
