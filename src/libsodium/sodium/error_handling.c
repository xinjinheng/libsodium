#include "error_handling.h"
#include "core.h"
#include <string.h>
#include <stdarg.h>
#include <stdio.h>

#ifdef _WIN32
#include <windows.h>
#else
#include <pthread.h>
#endif

/* Thread-local storage for error information */
#ifdef _WIN32
__declspec(thread) static sodium_error_info tls_error_info;
#else
static __thread sodium_error_info tls_error_info;
#endif

/* Global handlers */
static sodium_error_handler global_error_handler = NULL;
static sodium_network_timeout_handler global_network_timeout_handler = NULL;
static sodium_memory_audit_handler global_memory_audit_handler = NULL;

/* Mutex for protecting global handlers */
#ifdef _WIN32
static CRITICAL_SECTION handler_mutex;
static volatile LONG handler_mutex_initialized;
#else
static pthread_mutex_t handler_mutex = PTHREAD_MUTEX_INITIALIZER;
#endif

static int
_handler_mutex_init(void)
{
#ifdef _WIN32
    LONG status = 0L;

    while ((status = InterlockedCompareExchange(&handler_mutex_initialized, 1L, 0L)) == 1L) {
        Sleep(0);
    }

    switch (status) {
    case 0L:
        InitializeCriticalSection(&handler_mutex);
        return InterlockedExchange(&handler_mutex_initialized, 2L) == 1L ? 0 : -1;
    case 2L:
        return 0;
    default:
        return -1;
    }
#else
    return 0;
#endif
}

static int
_handler_mutex_enter(void)
{
    if (_handler_mutex_init() != 0) {
        return -1;
    }
#ifdef _WIN32
    EnterCriticalSection(&handler_mutex);
#else
    if (pthread_mutex_lock(&handler_mutex) != 0) {
        return -1;
    }
#endif
    return 0;
}

static int
_handler_mutex_leave(void)
{
#ifdef _WIN32
    LeaveCriticalSection(&handler_mutex);
#else
    if (pthread_mutex_unlock(&handler_mutex) != 0) {
        return -1;
    }
#endif
    return 0;
}

int
 sodium_error_init(void)
{
    /* Initialize TLS error info */
    memset(&tls_error_info, 0, sizeof(tls_error_info));
    tls_error_info.error_code = SODIUM_ERROR_NONE;
    tls_error_info.error_message = "No error";

    return _handler_mutex_init();
}

int
 sodium_set_error_handler(sodium_error_handler handler)
{
    if (_handler_mutex_enter() != 0) {
        return -1;
    }
    global_error_handler = handler;
    if (_handler_mutex_leave() != 0) {
        return -1;
    }
    return 0;
}

int
 sodium_set_network_timeout_handler(sodium_network_timeout_handler handler)
{
    if (_handler_mutex_enter() != 0) {
        return -1;
    }
    global_network_timeout_handler = handler;
    if (_handler_mutex_leave() != 0) {
        return -1;
    }
    return 0;
}

int
 sodium_set_memory_audit_handler(sodium_memory_audit_handler handler)
{
    if (_handler_mutex_enter() != 0) {
        return -1;
    }
    global_memory_audit_handler = handler;
    if (_handler_mutex_leave() != 0) {
        return -1;
    }
    return 0;
}

const sodium_error_info *
 sodium_get_last_error(void)
{
    return &tls_error_info;
}

void
 sodium_clear_last_error(void)
{
    memset(&tls_error_info, 0, sizeof(tls_error_info));
    tls_error_info.error_code = SODIUM_ERROR_NONE;
    tls_error_info.error_message = "No error";
}

void
 sodium_trigger_error(uint16_t error_code,
                     const char *error_message,
                     const char *function_name,
                     const char *file_name,
                     int line_number,
                     void *user_data)
{
    /* Update TLS error info */
    tls_error_info.error_code = error_code;
    tls_error_info.error_message = error_message;
    tls_error_info.function_name = function_name;
    tls_error_info.file_name = file_name;
    tls_error_info.line_number = line_number;
    tls_error_info.user_data = user_data;

    /* Call global error handler if set */
    if (_handler_mutex_enter() != 0) {
        return;
    }
    if (global_error_handler != NULL) {
        global_error_handler(&tls_error_info);
    }
    if (_handler_mutex_leave() != 0) {
        return;
    }

    /* For critical errors, call sodium_misuse() */
    if (error_code == SODIUM_ERROR_NULL_POINTER ||
        error_code == SODIUM_ERROR_MEMORY_BOUND ||
        error_code == SODIUM_ERROR_MEMORY_CORRUPT) {
        sodium_misuse();
    }
}

void
 sodium_audit_memory(const char *operation,
                    void *ptr,
                    size_t size,
                    const char *function_name,
                    const char *file_name,
                    int line_number)
{
    /* Call global memory audit handler if set */
    if (_handler_mutex_enter() != 0) {
        return;
    }
    if (global_memory_audit_handler != NULL) {
        global_memory_audit_handler(operation, ptr, size, 
                                   function_name, file_name, line_number);
    }
    if (_handler_mutex_leave() != 0) {
        return;
    }
}

#ifdef _WIN32
BOOL WINAPI DllMain(HINSTANCE hinstDLL, DWORD fdwReason, LPVOID lpReserved) {
    (void) hinstDLL;
    (void) lpReserved;

    if (fdwReason == DLL_PROCESS_DETACH && handler_mutex_initialized == 2) {
        DeleteCriticalSection(&handler_mutex);
    }
    return TRUE;
}
#endif
