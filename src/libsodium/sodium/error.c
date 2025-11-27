#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <pthread.h>

#include "error.h"
#include "private/common.h"
#include "private/mutex.h"

static sodium_error_callback_t g_error_callback = NULL;
static sodium_network_timeout_callback_t g_network_timeout_callback = NULL;
static uint32_t g_network_timeout_ms = 5000; /* Default 5 seconds */
static uint32_t g_network_max_retries = 3; /* Default 3 retries */
static uint32_t g_network_retry_interval_ms = 1000; /* Default 1 second interval */

/* Thread-local storage for last error */
static pthread_key_t g_last_error_key;
static pthread_key_t g_last_error_message_key;

static void sodium_error_thread_cleanup(void *arg) {
    (void) arg;
    free(pthread_getspecific(g_last_error_message_key));
    free(pthread_getspecific(g_last_error_key));
}

static void sodium_error_init(void)
{
    static int initialized = 0;
    if (initialized) {
        return;
    }
    pthread_key_create(&g_last_error_key, NULL);
    pthread_key_create(&g_last_error_message_key, sodium_error_thread_cleanup);
    initialized = 1;
}

void sodium_error_set_callback(sodium_error_callback_t callback)
{
    g_error_callback = callback;
}

int sodium_error_last(void)
{
    int *last_error = pthread_getspecific(g_last_error_key);
    return last_error ? *last_error : SODIUM_OK;
}

const char *sodium_error_last_message(void)
{
    const char *message = pthread_getspecific(g_last_error_message_key);
    return message ? message : "No error";
}

void sodium_error_clear(void) {
    free(pthread_getspecific(g_last_error_message_key));
    free(pthread_getspecific(g_last_error_key));
    pthread_setspecific(g_last_error_message_key, NULL);
    pthread_setspecific(g_last_error_key, NULL);
}

void sodium_error_raise(int error_code, const char *function_name, const char *file_name, int line_number, const char *message) {
    char *error_message = NULL;
    size_t message_len = 0;

    sodium_error_init();

    /* Format error message */
    message_len = strlen(function_name) + strlen(file_name) + strlen(message) + 64;
    error_message = malloc(message_len);
    if (error_message != NULL) {
        snprintf(error_message, message_len, "%s() in %s:%d: %s", function_name, file_name, line_number, message);
    }

    /* Store last error in thread-local storage */
    free(pthread_getspecific(g_last_error_message_key));
    pthread_setspecific(g_last_error_message_key, error_message);
    
    int *last_error = malloc(sizeof(int));
    if (last_error != NULL) {
        *last_error = error_code;
        free(pthread_getspecific(g_last_error_key));
        pthread_setspecific(g_last_error_key, last_error);
    }

    /* Call custom error callback if set */
    if (g_error_callback != NULL) {
        g_error_callback(error_code, function_name, file_name, line_number, message);
    }
}

void sodium_network_set_timeout(uint32_t timeout_ms)
{
    g_network_timeout_ms = timeout_ms;
}

uint32_t sodium_network_get_timeout(void)
{
    return g_network_timeout_ms;
}

void sodium_network_set_timeout_callback(sodium_network_timeout_callback_t callback)
{
    g_network_timeout_callback = callback;
}

void sodium_network_set_retry_params(uint32_t max_retries, uint32_t retry_interval_ms)
{
    g_network_max_retries = max_retries;
    g_network_retry_interval_ms = retry_interval_ms;
}

void sodium_network_get_retry_params(uint32_t *max_retries, uint32_t *retry_interval_ms)
{
    if (max_retries != NULL) {
        *max_retries = g_network_max_retries;
    }
    if (retry_interval_ms != NULL) {
        *retry_interval_ms = g_network_retry_interval_ms;
    }
}
