#ifndef sodium_error_H
#define sodium_error_H

#include <stddef.h>
#include <stdint.h>
#include <sodium/utils.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Error codes */
#define SODIUM_OK                    0   /* Success */
#define SODIUM_ERR_NULL_POINTER      1   /* Null pointer passed to API */
#define SODIUM_ERR_INVALID_LENGTH    2   /* Invalid length parameter */
#define SODIUM_ERR_OUT_OF_MEMORY     3   /* Memory allocation failed */
#define SODIUM_ERR_BUFFER_OVERFLOW   4   /* Buffer overflow detected */
#define SODIUM_ERR_NETWORK_TIMEOUT   5   /* Network operation timed out */
#define SODIUM_ERR_NETWORK_INTERRUPT 6   /* Network operation interrupted */
#define SODIUM_ERR_INVALID_PARAMETER 7   /* Invalid parameter value */
#define SODIUM_ERR_INTERNAL_ERROR    8   /* Internal library error */
#define SODIUM_ERR_UNSUPPORTED       9   /* Unsupported operation */

/* Error callback type */
typedef void (*sodium_error_callback_t)(int error_code, const char *function_name, const char *file_name, int line_number, const char *message);

/* Network timeout callback type */
typedef int (*sodium_network_timeout_callback_t)(void *context);

/* Set custom error callback */
SODIUM_EXPORT
void sodium_error_set_callback(sodium_error_callback_t callback);

/* Get last error code */
SODIUM_EXPORT
int sodium_error_last(void);

/* Get last error message */
SODIUM_EXPORT
const char *sodium_error_last_message(void);

/* Clear last error */
SODIUM_EXPORT
void sodium_error_clear(void);

/* Set network timeout threshold (in milliseconds) */
SODIUM_EXPORT
void sodium_network_set_timeout(uint32_t timeout_ms);

/* Get current network timeout threshold */
SODIUM_EXPORT
uint32_t sodium_network_get_timeout(void);

/* Set network timeout callback */
SODIUM_EXPORT
void sodium_network_set_timeout_callback(sodium_network_timeout_callback_t callback);

/* Set network retry parameters */
SODIUM_EXPORT
void sodium_network_set_retry_params(uint32_t max_retries, uint32_t retry_interval_ms);

/* Get network retry parameters */
SODIUM_EXPORT
void sodium_network_get_retry_params(uint32_t *max_retries, uint32_t *retry_interval_ms);

/* Raise an error */
void sodium_error_raise(int error_code, const char *function_name, const char *file_name, int line_number, const char *message);

/* Check for null pointer */
#define SODIUM_CHECK_NULL(ptr, ret_val) \
    do { \
        if ((ptr) == NULL) { \
            sodium_error_raise(SODIUM_ERR_NULL_POINTER, __func__, __FILE__, __LINE__, "Null pointer passed to function"); \
            return (ret_val); \
        } \
    } while (0)

/* Check for valid length */
#define SODIUM_CHECK_LENGTH(len, min_len, max_len, ret_val) \
    do { \
        if ((len) < (min_len) || ((max_len) != 0 && (len) > (max_len))) { \
            sodium_error_raise(SODIUM_ERR_INVALID_LENGTH, __func__, __FILE__, __LINE__, "Invalid length parameter"); \
            return (ret_val); \
        } \
    } while (0)

/* Check for buffer overflow */
#define SODIUM_CHECK_BUFFER_OVERFLOW(dst_len, src_len, ret_val) \
    do { \
        if ((dst_len) < (src_len)) { \
            sodium_error_raise(SODIUM_ERR_BUFFER_OVERFLOW, __func__, __FILE__, __LINE__, "Buffer overflow detected"); \
            return (ret_val); \
        } \
    } while (0)

#ifdef __cplusplus
}
#endif

#endif /* sodium_error_H */
