#include "error_handling.h"
#include "core.h"
#include "private/mutex.h"
#include <stdlib.h>
#include <string.h>
#include <time.h>

#ifdef _WIN32
#include <windows.h>
#include <dbghelp.h>
#else
#include <execinfo.h>
#include <unistd.h>
#endif

/* Global state for exception handling */
static volatile int exception_enabled = 1;
static sodium_exception_handler_t exception_handler = NULL;
static sodium_exception_info_t last_exception;
static sodium_mutex_t exception_mutex = SODIUM_MUTEX_INITIALIZER;

/* Global state for memory audit */
static volatile int memory_audit_enabled = 0;
static sodium_memory_audit_handler_t memory_audit_handler = NULL;
static sodium_mutex_t memory_audit_mutex = SODIUM_MUTEX_INITIALIZER;

/* Global state for network configuration */
static sodium_network_config_t default_network_config = {
    .timeout_ms = 5000,      /* 5 seconds default timeout */
    .retry_count = 3,        /* 3 retries default */
    .retry_interval_ms = 1000 /* 1 second retry interval */
};
static sodium_network_config_t current_network_config;
static sodium_mutex_t network_config_mutex = SODIUM_MUTEX_INITIALIZER;

/* Global state for network retry */
static __thread int network_retry_count = 0;
static __thread time_t network_retry_start_time = 0;

/* Global state for stack trace */
static volatile int stack_trace_enabled = 0;

/* Initialize module */
static void _sodium_error_handling_init(void) {
    sodium_mutex_lock(&network_config_mutex);
    current_network_config = default_network_config;
    sodium_mutex_unlock(&network_config_mutex);
}

/* Enable/disable exception handling */
void sodium_exception_enable(int enable) {
    sodium_mutex_lock(&exception_mutex);
    exception_enabled = enable ? 1 : 0;
    sodium_mutex_unlock(&exception_mutex);
}

/* Set custom exception handler */
sodium_exception_handler_t sodium_exception_set_handler(sodium_exception_handler_t handler) {
    sodium_exception_handler_t old_handler;
    sodium_mutex_lock(&exception_mutex);
    old_handler = exception_handler;
    exception_handler = handler;
    sodium_mutex_unlock(&exception_mutex);
    return old_handler;
}

/* Get last exception information */
sodium_exception_info_t *sodium_exception_get_last(void) {
    sodium_mutex_lock(&exception_mutex);
    /* Return a copy to avoid race conditions */
    static sodium_exception_info_t last_exception_copy;
    memcpy(&last_exception_copy, &last_exception, sizeof(last_exception_copy));
    sodium_mutex_unlock(&exception_mutex);
    return &last_exception_copy;
}

/* Raise an exception */
void sodium_exception_raise(sodium_exception_type_t type,
                            const char *function_name,
                            const char *file_name,
                            int line_number,
                            const char *message,
                            void *user_data) {
    sodium_mutex_lock(&exception_mutex);
    
    if (exception_enabled) {
        /* Update last exception information */
        last_exception.type = type;
        last_exception.function_name = function_name;
        last_exception.file_name = file_name;
        last_exception.line_number = line_number;
        last_exception.message = message;
        last_exception.user_data = user_data;
        
        /* Call custom handler if set */
        if (exception_handler != NULL) {
            sodium_exception_info_t info_copy;
            memcpy(&info_copy, &last_exception, sizeof(info_copy));
            sodium_mutex_unlock(&exception_mutex);
            exception_handler(&info_copy);
            return;
        }
        
        /* Default handler: call sodium_misuse() for critical errors */
        sodium_mutex_unlock(&exception_mutex);
        sodium_misuse();
    } else {
        sodium_mutex_unlock(&exception_mutex);
    }
}

/* Enable/disable memory audit */
void sodium_memory_audit_enable(int enable) {
    sodium_mutex_lock(&memory_audit_mutex);
    memory_audit_enabled = enable ? 1 : 0;
    sodium_mutex_unlock(&memory_audit_mutex);
}

/* Set custom memory audit handler */
sodium_memory_audit_handler_t sodium_memory_audit_set_handler(sodium_memory_audit_handler_t handler) {
    sodium_memory_audit_handler_t old_handler;
    sodium_mutex_lock(&memory_audit_mutex);
    old_handler = memory_audit_handler;
    memory_audit_handler = handler;
    sodium_mutex_unlock(&memory_audit_mutex);
    return old_handler;
}

/* Log memory operation */
void sodium_memory_audit_log(const char *operation,
                             void *ptr,
                             size_t size,
                             const char *function_name,
                             const char *file_name,
                             int line_number,
                             int error_code) {
    sodium_mutex_lock(&memory_audit_mutex);
    
    if (memory_audit_enabled && memory_audit_handler != NULL) {
        sodium_memory_audit_entry_t entry;
        entry.operation = operation;
        entry.ptr = ptr;
        entry.size = size;
        entry.function_name = function_name;
        entry.file_name = file_name;
        entry.line_number = line_number;
        entry.error_code = error_code;
        
        /* Call handler with a copy to avoid race conditions */
        sodium_memory_audit_entry_t entry_copy;
        memcpy(&entry_copy, &entry, sizeof(entry_copy));
        sodium_mutex_unlock(&memory_audit_mutex);
        memory_audit_handler(&entry_copy);
        return;
    }
    
    sodium_mutex_unlock(&memory_audit_mutex);
}

/* Get default network configuration */
sodium_network_config_t sodium_network_config_get_default(void) {
    sodium_mutex_lock(&network_config_mutex);
    sodium_network_config_t config = default_network_config;
    sodium_mutex_unlock(&network_config_mutex);
    return config;
}

/* Set default network configuration */
sodium_network_config_t sodium_network_config_set_default(const sodium_network_config_t *config) {
    sodium_network_config_t old_config;
    sodium_mutex_lock(&network_config_mutex);
    old_config = default_network_config;
    if (config != NULL) {
        default_network_config = *config;
    }
    sodium_mutex_unlock(&network_config_mutex);
    return old_config;
}

/* Get current network configuration */
sodium_network_config_t sodium_network_config_get_current(void) {
    sodium_mutex_lock(&network_config_mutex);
    sodium_network_config_t config = current_network_config;
    sodium_mutex_unlock(&network_config_mutex);
    return config;
}

/* Set current network configuration */
sodium_network_config_t sodium_network_config_set_current(const sodium_network_config_t *config) {
    sodium_network_config_t old_config;
    sodium_mutex_lock(&network_config_mutex);
    old_config = current_network_config;
    if (config != NULL) {
        current_network_config = *config;
    }
    sodium_mutex_unlock(&network_config_mutex);
    return old_config;
}

/* Check for network timeout */
int sodium_network_check_timeout(void) {
    if (network_retry_start_time == 0) {
        return 0; /* No active operation */
    }
    
    sodium_network_config_t config = sodium_network_config_get_current();
    time_t current_time;
    time(&current_time);
    
    if ((current_time - network_retry_start_time) * 1000 > config.timeout_ms) {
        sodium_exception_raise(SODIUM_EXCEPTION_NETWORK_TIMEOUT,
                              __func__, __FILE__, __LINE__,
                              "Network operation timed out", NULL);
        return SODIUM_ERROR_NETWORK_TIMEOUT;
    }
    
    return 0;
}

/* Begin network retry operation */
int sodium_network_retry_begin(void) {
    network_retry_count = 0;
    time(&network_retry_start_time);
    return 0;
}

/* Check if we should retry the operation */
int sodium_network_retry_should_retry(void) {
    sodium_network_config_t config = sodium_network_config_get_current();
    
    if (network_retry_count >= config.retry_count) {
        sodium_exception_raise(SODIUM_EXCEPTION_RETRY_EXHAUSTED,
                              __func__, __FILE__, __LINE__,
                              "Network operation retry exhausted", NULL);
        return 0;
    }
    
    network_retry_count++;
    
    /* Wait before retry */
    if (config.retry_interval_ms > 0) {
#ifdef _WIN32
        Sleep(config.retry_interval_ms);
#else
        usleep(config.retry_interval_ms * 1000);
#endif
    }
    
    /* Check if we've exceeded the total timeout */
    if (sodium_network_check_timeout() != 0) {
        return 0;
    }
    
    return 1;
}

/* End network retry operation */
void sodium_network_retry_end(void) {
    network_retry_start_time = 0;
    network_retry_count = 0;
}

/* Enable/disable stack trace */
int sodium_stack_trace_enable(int enable) {
    stack_trace_enabled = enable ? 1 : 0;
    return 0;
}

/* Get stack trace */
char *sodium_stack_trace_get(void) {
    if (!stack_trace_enabled) {
        return NULL;
    }

#ifdef _WIN32
    /* Windows implementation */
    const int max_frames = 32;
    void *frames[max_frames];
    DWORD frame_count = CaptureStackBackTrace(0, max_frames, frames, NULL);
    
    if (frame_count == 0) {
        return NULL;
    }
    
    /* Allocate buffer for stack trace */
    char *trace = (char *) malloc(4096);
    if (trace == NULL) {
        return NULL;
    }
    
    trace[0] = '\0';
    
    /* Resolve symbols (simplified version) */
    for (DWORD i = 0; i < frame_count; i++) {
        char symbol_name[256];
        symbol_name[0] = '\0';
        
        DWORD64 address = (DWORD64) frames[i];
        sprintf(trace + strlen(trace), "Frame %d: 0x%llx %s\n",
                i, address, symbol_name);
    }
    
    return trace;
#else
    /* POSIX implementation */
    const int max_frames = 32;
    void *frames[max_frames];
    int frame_count = backtrace(frames, max_frames);
    
    if (frame_count == 0) {
        return NULL;
    }
    
    char **symbols = backtrace_symbols(frames, frame_count);
    if (symbols == NULL) {
        return NULL;
    }
    
    /* Calculate total length needed */
    size_t total_length = 0;
    for (int i = 0; i < frame_count; i++) {
        total_length += strlen(symbols[i]) + 2; /* +2 for newline and null */
    }
    
    char *trace = (char *) malloc(total_length);
    if (trace == NULL) {
        free(symbols);
        return NULL;
    }
    
    trace[0] = '\0';
    for (int i = 0; i < frame_count; i++) {
        strcat(trace, symbols[i]);
        strcat(trace, "\n");
    }
    
    free(symbols);
    return trace;
#endif
}

/* Free stack trace */
void sodium_stack_trace_free(char *trace) {
    if (trace != NULL) {
        free(trace);
    }
}

/* Register initialization function */
static void _sodium_error_handling_priority_init(void) {
    _sodium_error_handling_init();
}

SODIUM_PRIORITY_INIT(_sodium_error_handling_priority_init);
