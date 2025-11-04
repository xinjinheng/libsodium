#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <errno.h>

#include "sodium/core.h"
#include "sodium/randombytes.h"
#include "sodium/crypto_stream_chacha20.h"
#include "sodium/crypto_generichash.h"
#include "sodium/utils.h"
#include "sodium/memsec.h"

#ifdef _WIN32
#include <windows.h>
#else
#include <sys/mman.h>
#include <unistd.h>
#include <sys/types.h>
#endif

#define MEMSEC_MAGIC 0x4D454D53 /* 'MEMS' */
#define MEMSEC_VERSION 1

#define MEMSEC_FLAG_LOCKED (1 << 0)
#define MEMSEC_FLAG_ENCRYPTED (1 << 1)
#define MEMSEC_FLAG_PROTECTED (1 << 2)
#define MEMSEC_FLAG_MONITORED (1 << 3)

#define MEMSEC_HASH_SIZE crypto_generichash_BYTES_MAX
#define MEMSEC_KEY_SIZE crypto_stream_chacha20_KEYBYTES
#define MEMSEC_NONCE_SIZE crypto_stream_chacha20_NONCEBYTES

typedef struct {
    uint32_t magic;
    uint8_t version;
    uint8_t flags;
    uint16_t reserved;
    size_t size;
    uint8_t key[MEMSEC_KEY_SIZE];
    uint8_t nonce[MEMSEC_NONCE_SIZE];
    uint8_t hash[MEMSEC_HASH_SIZE];
    void (*monitor_callback)(void *);
    struct memsec_block *next;
    struct memsec_block *prev;
} memsec_header_t;

typedef struct {
    memsec_header_t header;
    uint8_t data[];
} memsec_block_t;

static struct {
    memsec_block_t *head;
    memsec_block_t *tail;
    size_t count;
} memsec_blocks = { NULL, NULL, 0 };

static size_t page_size = 0;

static void memsec_init_page_size(void) {
    if (page_size == 0) {
#ifdef _WIN32
        SYSTEM_INFO si;
        GetSystemInfo(&si);
        page_size = si.dwPageSize;
#else
        page_size = sysconf(_SC_PAGESIZE);
#endif
    }
}

static size_t memsec_align_size(size_t size) {
    memsec_init_page_size();
    if (size == 0) {
        return page_size;
    }
    return ((size + page_size - 1) / page_size) * page_size;
}

static int memsec_generate_key_nonce(uint8_t *key, uint8_t *nonce) {
    randombytes_buf(key, MEMSEC_KEY_SIZE);
    randombytes_buf(nonce, MEMSEC_NONCE_SIZE);
    return 0;
}

static int memsec_compute_hash(const void *data, size_t size, uint8_t *hash) {
    crypto_generichash_state state;
    if (crypto_generichash_init(&state, NULL, 0, MEMSEC_HASH_SIZE) != 0) {
        return -1;
    }
    if (crypto_generichash_update(&state, (const uint8_t *)data, size) != 0) {
        return -1;
    }
    if (crypto_generichash_final(&state, hash, MEMSEC_HASH_SIZE) != 0) {
        return -1;
    }
    return 0;
}

static int memsec_verify_hash(const void *data, size_t size, const uint8_t *hash) {
    uint8_t computed_hash[MEMSEC_HASH_SIZE];
    if (memsec_compute_hash(data, size, computed_hash) != 0) {
        return -1;
    }
    return sodium_memcmp(computed_hash, hash, MEMSEC_HASH_SIZE) == 0 ? 0 : -1;
}

static int memsec_encrypt_data(uint8_t *data, size_t size, const uint8_t *key, const uint8_t *nonce) {
    crypto_stream_chacha20_xor(data, data, size, nonce, key);
    return 0;
}

static int memsec_decrypt_data(uint8_t *data, size_t size, const uint8_t *key, const uint8_t *nonce) {
    // ChaCha20是对称的，解密和加密使用相同的函数
    return memsec_encrypt_data(data, size, key, nonce);
}

static memsec_block_t *memsec_create_block(size_t size) {
    size_t total_size = sizeof(memsec_header_t) + size + MEMSEC_HASH_SIZE;
    size_t aligned_size = memsec_align_size(total_size);
    
    void *ptr;
#ifdef _WIN32
    ptr = VirtualAlloc(NULL, aligned_size, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
#else
    ptr = mmap(NULL, aligned_size, PROT_READ | PROT_WRITE, MAP_ANON | MAP_PRIVATE, -1, 0);
#endif
    
    if (ptr == NULL) {
        return NULL;
    }
    
    memsec_block_t *block = (memsec_block_t *)ptr;
    
    // 初始化头部
    block->header.magic = MEMSEC_MAGIC;
    block->header.version = MEMSEC_VERSION;
    block->header.flags = 0;
    block->header.size = size;
    block->header.monitor_callback = NULL;
    block->header.next = NULL;
    block->header.prev = NULL;
    
    // 生成密钥和随机数
    memsec_generate_key_nonce(block->header.key, block->header.nonce);
    
    // 计算初始哈希
    memset(block->data, 0, size);
    if (memsec_compute_hash(block->data, size, block->header.hash) != 0) {
        memsec_destroy_block(block);
        return NULL;
    }
    
    // 添加到链表
    if (memsec_blocks.tail == NULL) {
        memsec_blocks.head = block;
        memsec_blocks.tail = block;
    } else {
        memsec_blocks.tail->header.next = block;
        block->header.prev = memsec_blocks.tail;
        memsec_blocks.tail = block;
    }
    memsec_blocks.count++;
    
    return block;
}

static void memsec_destroy_block(memsec_block_t *block) {
    if (block == NULL) {
        return;
    }
    
    // 从链表中移除
    if (block->header.prev != NULL) {
        block->header.prev->header.next = block->header.next;
    } else {
        memsec_blocks.head = block->header.next;
    }
    
    if (block->header.next != NULL) {
        block->header.next->header.prev = block->header.prev;
    } else {
        memsec_blocks.tail = block->header.prev;
    }
    memsec_blocks.count--;
    
    size_t total_size = sizeof(memsec_header_t) + block->header.size + MEMSEC_HASH_SIZE;
    size_t aligned_size = memsec_align_size(total_size);
    
    // 清理内存
    sodium_memzero(block, aligned_size);
    
#ifdef _WIN32
    VirtualFree(block, 0, MEM_RELEASE);
#else
    munmap(block, aligned_size);
#endif
}

static memsec_block_t *memsec_get_block(void *ptr) {
    if (ptr == NULL) {
        return NULL;
    }
    
    memsec_block_t *block = (memsec_block_t *)((uint8_t *)ptr - sizeof(memsec_header_t));
    
    // 验证魔术字
    if (block->header.magic != MEMSEC_MAGIC) {
        return NULL;
    }
    
    // 验证版本
    if (block->header.version != MEMSEC_VERSION) {
        return NULL;
    }
    
    return block;
}

SODIUM_EXPORT
void *sodium_memsec_malloc(size_t size) {
    if (size == 0) {
        errno = EINVAL;
        return NULL;
    }
    
    memsec_block_t *block = memsec_create_block(size);
    if (block == NULL) {
        return NULL;
    }
    
    return block->data;
}

SODIUM_EXPORT
void *sodium_memsec_calloc(size_t count, size_t size) {
    if (count == 0 || size == 0) {
        errno = EINVAL;
        return NULL;
    }
    
    size_t total_size = count * size;
    if (total_size / count != size) {
        errno = ENOMEM;
        return NULL;
    }
    
    void *ptr = sodium_memsec_malloc(total_size);
    if (ptr != NULL) {
        memset(ptr, 0, total_size);
    }
    
    return ptr;
}

SODIUM_EXPORT
void *sodium_memsec_realloc(void *ptr, size_t size) {
    if (ptr == NULL) {
        return sodium_memsec_malloc(size);
    }
    
    if (size == 0) {
        sodium_memsec_free(ptr);
        return NULL;
    }
    
    memsec_block_t *block = memsec_get_block(ptr);
    if (block == NULL) {
        errno = EINVAL;
        return NULL;
    }
    
    // 解密数据
    if (block->header.flags & MEMSEC_FLAG_ENCRYPTED) {
        if (memsec_decrypt_data(block->data, block->header.size, block->header.key, block->header.nonce) != 0) {
            return NULL;
        }
    }
    
    // 验证哈希
    if (memsec_verify_hash(block->data, block->header.size, block->header.hash) != 0) {
        errno = EFAULT;
        return NULL;
    }
    
    // 创建新块
    memsec_block_t *new_block = memsec_create_block(size);
    if (new_block == NULL) {
        return NULL;
    }
    
    // 复制数据
    size_t copy_size = block->header.size < size ? block->header.size : size;
    memcpy(new_block->data, block->data, copy_size);
    
    // 加密新块
    if (block->header.flags & MEMSEC_FLAG_ENCRYPTED) {
        if (memsec_encrypt_data(new_block->data, new_block->header.size, new_block->header.key, new_block->header.nonce) != 0) {
            memsec_destroy_block(new_block);
            return NULL;
        }
        new_block->header.flags |= MEMSEC_FLAG_ENCRYPTED;
    }
    
    // 锁定新块
    if (block->header.flags & MEMSEC_FLAG_LOCKED) {
        if (sodium_memsec_lock(new_block->data) != 0) {
            memsec_destroy_block(new_block);
            return NULL;
        }
    }
    
    // 保护新块
    if (block->header.flags & MEMSEC_FLAG_PROTECTED) {
        if (sodium_memsec_protect(new_block->data) != 0) {
            memsec_destroy_block(new_block);
            return NULL;
        }
    }
    
    // 监控新块
    if (block->header.flags & MEMSEC_FLAG_MONITORED) {
        if (sodium_memsec_monitor(new_block->data, new_block->header.size, block->header.monitor_callback) != 0) {
            memsec_destroy_block(new_block);
            return NULL;
        }
    }
    
    // 释放旧块
    sodium_memsec_free(ptr);
    
    return new_block->data;
}

SODIUM_EXPORT
void sodium_memsec_free(void *ptr) {
    if (ptr == NULL) {
        return;
    }
    
    memsec_block_t *block = memsec_get_block(ptr);
    if (block == NULL) {
        return;
    }
    
    // 解锁内存
    if (block->header.flags & MEMSEC_FLAG_LOCKED) {
        sodium_memsec_unlock(ptr);
    }
    
    // 取消保护
    if (block->header.flags & MEMSEC_FLAG_PROTECTED) {
        sodium_memsec_unprotect(ptr);
    }
    
    // 取消监控
    if (block->header.flags & MEMSEC_FLAG_MONITORED) {
        block->header.monitor_callback = NULL;
        block->header.flags &= ~MEMSEC_FLAG_MONITORED;
    }
    
    // 解密数据
    if (block->header.flags & MEMSEC_FLAG_ENCRYPTED) {
        memsec_decrypt_data(block->data, block->header.size, block->header.key, block->header.nonce);
    }
    
    // 清理数据
    sodium_memsec_clean(block->data, block->header.size);
    
    // 销毁块
    memsec_destroy_block(block);
}

SODIUM_EXPORT
int sodium_memsec_lock(void *ptr) {
    if (ptr == NULL) {
        errno = EINVAL;
        return -1;
    }
    
    memsec_block_t *block = memsec_get_block(ptr);
    if (block == NULL) {
        errno = EINVAL;
        return -1;
    }
    
    if (block->header.flags & MEMSEC_FLAG_LOCKED) {
        return 0;
    }
    
    size_t total_size = sizeof(memsec_header_t) + block->header.size + MEMSEC_HASH_SIZE;
    size_t aligned_size = memsec_align_size(total_size);
    
#ifdef _WIN32
    if (!VirtualLock(block, aligned_size)) {
        return -1;
    }
#else
    if (mlock(block, aligned_size) != 0) {
        return -1;
    }
#endif
    
    block->header.flags |= MEMSEC_FLAG_LOCKED;
    return 0;
}

SODIUM_EXPORT
int sodium_memsec_unlock(void *ptr) {
    if (ptr == NULL) {
        errno = EINVAL;
        return -1;
    }
    
    memsec_block_t *block = memsec_get_block(ptr);
    if (block == NULL) {
        errno = EINVAL;
        return -1;
    }
    
    if (!(block->header.flags & MEMSEC_FLAG_LOCKED)) {
        return 0;
    }
    
    size_t total_size = sizeof(memsec_header_t) + block->header.size + MEMSEC_HASH_SIZE;
    size_t aligned_size = memsec_align_size(total_size);
    
#ifdef _WIN32
    if (!VirtualUnlock(block, aligned_size)) {
        return -1;
    }
#else
    if (munlock(block, aligned_size) != 0) {
        return -1;
    }
#endif
    
    block->header.flags &= ~MEMSEC_FLAG_LOCKED;
    return 0;
}

SODIUM_EXPORT
int sodium_memsec_encrypt(void *ptr) {
    if (ptr == NULL) {
        errno = EINVAL;
        return -1;
    }
    
    memsec_block_t *block = memsec_get_block(ptr);
    if (block == NULL) {
        errno = EINVAL;
        return -1;
    }
    
    if (block->header.flags & MEMSEC_FLAG_ENCRYPTED) {
        return 0;
    }
    
    // 验证哈希
    if (memsec_verify_hash(block->data, block->header.size, block->header.hash) != 0) {
        errno = EFAULT;
        return -1;
    }
    
    // 加密数据
    if (memsec_encrypt_data(block->data, block->header.size, block->header.key, block->header.nonce) != 0) {
        return -1;
    }
    
    block->header.flags |= MEMSEC_FLAG_ENCRYPTED;
    return 0;
}

SODIUM_EXPORT
int sodium_memsec_decrypt(void *ptr) {
    if (ptr == NULL) {
        errno = EINVAL;
        return -1;
    }
    
    memsec_block_t *block = memsec_get_block(ptr);
    if (block == NULL) {
        errno = EINVAL;
        return -1;
    }
    
    if (!(block->header.flags & MEMSEC_FLAG_ENCRYPTED)) {
        return 0;
    }
    
    // 解密数据
    if (memsec_decrypt_data(block->data, block->header.size, block->header.key, block->header.nonce) != 0) {
        return -1;
    }
    
    // 验证哈希
    if (memsec_verify_hash(block->data, block->header.size, block->header.hash) != 0) {
        errno = EFAULT;
        sodium_memsec_clean(block->data, block->header.size);
        return -1;
    }
    
    block->header.flags &= ~MEMSEC_FLAG_ENCRYPTED;
    return 0;
}

SODIUM_EXPORT
int sodium_memsec_protect(void *ptr) {
    if (ptr == NULL) {
        errno = EINVAL;
        return -1;
    }
    
    memsec_block_t *block = memsec_get_block(ptr);
    if (block == NULL) {
        errno = EINVAL;
        return -1;
    }
    
    if (block->header.flags & MEMSEC_FLAG_PROTECTED) {
        return 0;
    }
    
    size_t total_size = sizeof(memsec_header_t) + block->header.size + MEMSEC_HASH_SIZE;
    size_t aligned_size = memsec_align_size(total_size);
    
    // 首先锁定内存
    if (!(block->header.flags & MEMSEC_FLAG_LOCKED)) {
        if (sodium_memsec_lock(ptr) != 0) {
            return -1;
        }
    }
    
    // 然后加密内存
    if (!(block->header.flags & MEMSEC_FLAG_ENCRYPTED)) {
        if (sodium_memsec_encrypt(ptr) != 0) {
            return -1;
        }
    }
    
#ifdef _WIN32
    DWORD old_protect;
    if (!VirtualProtect(block, aligned_size, PAGE_READONLY, &old_protect)) {
        return -1;
    }
#else
    if (mprotect(block, aligned_size, PROT_READ) != 0) {
        return -1;
    }
#endif
    
    block->header.flags |= MEMSEC_FLAG_PROTECTED;
    return 0;
}

SODIUM_EXPORT
int sodium_memsec_unprotect(void *ptr) {
    if (ptr == NULL) {
        errno = EINVAL;
        return -1;
    }
    
    memsec_block_t *block = memsec_get_block(ptr);
    if (block == NULL) {
        errno = EINVAL;
        return -1;
    }
    
    if (!(block->header.flags & MEMSEC_FLAG_PROTECTED)) {
        return 0;
    }
    
    size_t total_size = sizeof(memsec_header_t) + block->header.size + MEMSEC_HASH_SIZE;
    size_t aligned_size = memsec_align_size(total_size);
    
#ifdef _WIN32
    DWORD old_protect;
    if (!VirtualProtect(block, aligned_size, PAGE_READWRITE, &old_protect)) {
        return -1;
    }
#else
    if (mprotect(block, aligned_size, PROT_READ | PROT_WRITE) != 0) {
        return -1;
    }
#endif
    
    block->header.flags &= ~MEMSEC_FLAG_PROTECTED;
    return 0;
}

SODIUM_EXPORT
int sodium_memsec_monitor(void *ptr, size_t size, void (*callback)(void *)) {
    if (ptr == NULL || callback == NULL) {
        errno = EINVAL;
        return -1;
    }
    
    memsec_block_t *block = memsec_get_block(ptr);
    if (block == NULL) {
        errno = EINVAL;
        return -1;
    }
    
    if (size != block->header.size) {
        errno = EINVAL;
        return -1;
    }
    
    block->header.monitor_callback = callback;
    block->header.flags |= MEMSEC_FLAG_MONITORED;
    return 0;
}

SODIUM_EXPORT
void sodium_memsec_clean(void *ptr, size_t size) {
    if (ptr == NULL || size == 0) {
        return;
    }
    
    sodium_memzero(ptr, size);
}

// 定期检查内存完整性的线程函数
#ifdef _WIN32
#include <windows.h>

DWORD WINAPI memsec_monitor_thread(LPVOID lpParam) {
    while (1) {
        Sleep(1000); // 每1秒检查一次
        
        memsec_block_t *block = memsec_blocks.head;
        while (block != NULL) {
            if (block->header.flags & MEMSEC_FLAG_MONITORED) {
                // 检查内存完整性
                if (memsec_verify_hash(block->data, block->header.size, block->header.hash) != 0) {
                    // 内存被篡改，调用回调函数
                    if (block->header.monitor_callback != NULL) {
                        block->header.monitor_callback(block->data);
                    }
                }
            }
            block = block->header.next;
        }
    }
    return 0;
}

BOOL WINAPI DllMain(HINSTANCE hinstDLL, DWORD fdwReason, LPVOID lpvReserved) {
    static HANDLE hThread = NULL;
    
    switch (fdwReason) {
        case DLL_PROCESS_ATTACH:
            // 创建监控线程
            hThread = CreateThread(NULL, 0, memsec_monitor_thread, NULL, 0, NULL);
            if (hThread == NULL) {
                return FALSE;
            }
            break;
            
        case DLL_PROCESS_DETACH:
            // 终止监控线程
            if (hThread != NULL) {
                TerminateThread(hThread, 0);
                CloseHandle(hThread);
                hThread = NULL;
            }
            break;
            
        default:
            break;
    }
    
    return TRUE;
}
#else
#include <pthread.h>
#include <signal.h>

void *memsec_monitor_thread(void *arg) {
    while (1) {
        sleep(1); // 每1秒检查一次
        
        memsec_block_t *block = memsec_blocks.head;
        while (block != NULL) {
            if (block->header.flags & MEMSEC_FLAG_MONITORED) {
                // 检查内存完整性
                if (memsec_verify_hash(block->data, block->header.size, block->header.hash) != 0) {
                    // 内存被篡改，调用回调函数
                    if (block->header.monitor_callback != NULL) {
                        block->header.monitor_callback(block->data);
                    }
                }
            }
            block = block->header.next;
        }
    }
    return NULL;
}

__attribute__((constructor)) static void memsec_init(void) {
    pthread_t thread;
    if (pthread_create(&thread, NULL, memsec_monitor_thread, NULL) != 0) {
        // 线程创建失败，不进行监控
    }
}
#endif