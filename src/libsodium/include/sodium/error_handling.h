#ifndef sodium_error_handling_H
#define sodium_error_handling_H

#include "export.h"
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Error types */
#define SODIUM_ERROR_NONE             0x0000
#define SODIUM_ERROR_NULL_POINTER     0x0001
#define SODIUM_ERROR_MEMORY_ALLOC     0x0002
#define SODIUM_ERROR_MEMORY_BOUND     0x0003
#define SODIUM_ERROR_MEMORY_CORRUPT   0x0004
#define SODIUM_ERROR_NETWORK_TIMEOUT  0x0005
#define SODIUM_ERROR_NETWORK_INTERRUPT 0x0006
#define SODIUM_ERROR_INVALID_PARAM    0x0007
#define SODIUM_ERROR_UNKNOWN          0xFFFF

/* Error information structure */
typedef struct {
    uint16_t    error_code;
    const char *error_message;
    const char *function_name;
    const char *file_name;
    int         line_number;
    void       *user_data;
} sodium_error_info;

/* Error handler callback type */
typedef void (*sodium_error_handler)(const sodium_error_info *info);

/* Network timeout callback type */
typedef int (*sodium_network_timeout_handler)(void *context);

/* Memory operation audit callback type */
typedef void (*sodium_memory_audit_handler)(const char *operation,
                                             void *ptr,
                                             size_t size,
                                             const char *function_name,
                                             const char *file_name,
                                             int line_number);

/* Initialize error handling subsystem */
SODIUM_EXPORT
int sodium_error_init(void);

/* Set global error handler */
SODIUM_EXPORT
int sodium_set_error_handler(sodium_error_handler handler);

/* Set network timeout handler */
SODIUM_EXPORT
int sodium_set_network_timeout_handler(sodium_network_timeout_handler handler);

/* Set memory audit handler */
SODIUM_EXPORT
int sodium_set_memory_audit_handler(sodium_memory_audit_handler handler);

/* Get last error information */
SODIUM_EXPORT
const sodium_error_info *sodium_get_last_error(void);

/* Clear last error information */
SODIUM_EXPORT
void sodium_clear_last_error(void);

/* Trigger an error with the given code and message */
SODIUM_EXPORT
void sodium_trigger_error(uint16_t error_code,
                          const char *error_message,
                          const char *function_name,
                          const char *file_name,
                          int line_number,
                          void *user_data);

/* Check for null pointer and trigger error if found */
#define SODIUM_CHECK_NULL(ptr, func, file, line) \
    do { \
        if ((ptr) == NULL) { \
            sodium_trigger_error(SODIUM_ERROR_NULL_POINTER, \
                                "Null pointer detected", \
                                (func), (file), (line), NULL); \
            return -1; \
        } \
    } while (0)

/* Check for memory bounds and trigger error if exceeded */
#define SODIUM_CHECK_BOUNDS(buf, len, max_len, func, file, line) \
    do { \
        if ((len) > (max_len)) { \
            sodium_trigger_error(SODIUM_ERROR_MEMORY_BOUND, \
                                "Memory bounds exceeded", \
                                (func), (file), (line), NULL); \
            return -1; \
        } \
    } while (0)

/* Check for valid size (non-zero and not too large) */
#define SODIUM_CHECK_SIZE(size, max_size, func, file, line) \
    do { \
        if ((size) == 0 || (size) > (max_size)) { \
            sodium_trigger_error(SODIUM_ERROR_INVALID_PARAM, \
                                "Invalid size parameter", \
                                (func), (file), (line), NULL); \
            return -1; \
        } \
    } while (0)

/* Audit memory operation */
#define SODIUM_AUDIT_MEMORY(op, ptr, size, func, file, line) \
    do { \
        sodium_audit_memory(op, ptr, size, func, file, line); \
    } while (0)

/* Internal functions */
void sodium_audit_memory(const char *operation,
                         void *ptr,
                         size_t size,
                         const char *function_name,
                         const char *file_name,
                         int line_number);

#ifdef __cplusplus
}
#endif

#endif /* sodium_error_handling_H */
