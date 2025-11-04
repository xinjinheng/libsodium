#ifndef sodium_memsec_H
#define sodium_memsec_H

#include <stddef.h>
#include <stdint.h>
#include "sodium/export.h"

#ifdef __cplusplus
extern "C" {
#endif

SODIUM_EXPORT
void *sodium_memsec_malloc(size_t size);

SODIUM_EXPORT
void *sodium_memsec_calloc(size_t count, size_t size);

SODIUM_EXPORT
void *sodium_memsec_realloc(void *ptr, size_t size);

SODIUM_EXPORT
void sodium_memsec_free(void *ptr);

SODIUM_EXPORT
int sodium_memsec_lock(void *ptr);

SODIUM_EXPORT
int sodium_memsec_unlock(void *ptr);

SODIUM_EXPORT
int sodium_memsec_encrypt(void *ptr);

SODIUM_EXPORT
int sodium_memsec_decrypt(void *ptr);

SODIUM_EXPORT
int sodium_memsec_protect(void *ptr);

SODIUM_EXPORT
int sodium_memsec_unprotect(void *ptr);

SODIUM_EXPORT
int sodium_memsec_monitor(void *ptr, size_t size, void (*callback)(void *));

SODIUM_EXPORT
void sodium_memsec_clean(void *ptr, size_t size);

#ifdef __cplusplus
}
#endif

#endif /* sodium_memsec_H */