#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include "sodium/memsec.h"
#include "sodium/utils.h"

#define TEST_SIZE 1024

// 内存篡改回调函数
static void memory_tampered_callback(void *ptr) {
    printf("Memory tampered!\n");
    // 这里可以添加恢复操作
}

int main(void) {
    printf("Testing sodium_memsec...\n");
    
    // 初始化libsodium
    if (sodium_init() < 0) {
        fprintf(stderr, "libsodium initialization failed\n");
        return 1;
    }
    
    printf("\n1. Testing basic memory allocation and free...\n");
    void *ptr1 = sodium_memsec_malloc(TEST_SIZE);
    assert(ptr1 != NULL);
    printf("   sodium_memsec_malloc passed\n");
    
    memset(ptr1, 0xAA, TEST_SIZE);
    printf("   memset passed\n");
    
    sodium_memsec_free(ptr1);
    printf("   sodium_memsec_free passed\n");
    
    printf("\n2. Testing sodium_memsec_calloc...\n");
    void *ptr2 = sodium_memsec_calloc(TEST_SIZE, 1);
    assert(ptr2 != NULL);
    printf("   sodium_memsec_calloc passed\n");
    
    // 验证内存是否被初始化为0
    for (size_t i = 0; i < TEST_SIZE; i++) {
        assert(((unsigned char *)ptr2)[i] == 0);
    }
    printf("   Memory initialized to zero passed\n");
    
    sodium_memsec_free(ptr2);
    printf("   sodium_memsec_free passed\n");
    
    printf("\n3. Testing memory locking and unlocking...\n");
    void *ptr3 = sodium_memsec_malloc(TEST_SIZE);
    assert(ptr3 != NULL);
    
    int ret = sodium_memsec_lock(ptr3);
    assert(ret == 0);
    printf("   sodium_memsec_lock passed\n");
    
    ret = sodium_memsec_unlock(ptr3);
    assert(ret == 0);
    printf("   sodium_memsec_unlock passed\n");
    
    sodium_memsec_free(ptr3);
    printf("   sodium_memsec_free passed\n");
    
    printf("\n4. Testing memory encryption and decryption...\n");
    void *ptr4 = sodium_memsec_malloc(TEST_SIZE);
    assert(ptr4 != NULL);
    
    // 写入一些测试数据
    const char *test_data = "Hello, sodium_memsec!";
    size_t data_len = strlen(test_data) + 1;
    memcpy(ptr4, test_data, data_len);
    
    // 加密内存
    ret = sodium_memsec_encrypt(ptr4);
    assert(ret == 0);
    printf("   sodium_memsec_encrypt passed\n");
    
    // 验证数据是否被加密（应该无法直接读取）
    assert(memcmp(ptr4, test_data, data_len) != 0);
    printf("   Data encryption verified\n");
    
    // 解密内存
    ret = sodium_memsec_decrypt(ptr4);
    assert(ret == 0);
    printf("   sodium_memsec_decrypt passed\n");
    
    // 验证数据是否恢复
    assert(memcmp(ptr4, test_data, data_len) == 0);
    printf("   Data decryption verified\n");
    
    sodium_memsec_free(ptr4);
    printf("   sodium_memsec_free passed\n");
    
    printf("\n5. Testing memory protection...\n");
    void *ptr5 = sodium_memsec_malloc(TEST_SIZE);
    assert(ptr5 != NULL);
    
    // 写入一些测试数据
    memcpy(ptr5, test_data, data_len);
    
    // 保护内存
    ret = sodium_memsec_protect(ptr5);
    assert(ret == 0);
    printf("   sodium_memsec_protect passed\n");
    
    // 尝试修改受保护的内存（应该会导致崩溃）
    printf("   Attempting to modify protected memory...\n");
    fflush(stdout);
    
    // 注意：下面的代码会导致崩溃，因此需要在测试中注释掉
    // *((char *)ptr5) = 'X';
    // printf("   ERROR: Should have crashed!\n");
    
    // 取消保护
    ret = sodium_memsec_unprotect(ptr5);
    assert(ret == 0);
    printf("   sodium_memsec_unprotect passed\n");
    
    // 验证数据是否保持不变
    assert(memcmp(ptr5, test_data, data_len) == 0);
    printf("   Data integrity after protection verified\n");
    
    sodium_memsec_free(ptr5);
    printf("   sodium_memsec_free passed\n");
    
    printf("\n6. Testing memory integrity monitoring...\n");
    void *ptr6 = sodium_memsec_malloc(TEST_SIZE);
    assert(ptr6 != NULL);
    
    // 写入一些测试数据
    memcpy(ptr6, test_data, data_len);
    
    // 设置内存监控
    ret = sodium_memsec_monitor(ptr6, TEST_SIZE, memory_tampered_callback);
    assert(ret == 0);
    printf("   sodium_memsec_monitor passed\n");
    
    // 等待监控线程检查
    printf("   Waiting for monitor to check integrity...\n");
    sodium_sleep(2);
    
    // 修改内存
    printf("   Modifying memory...\n");
    *((char *)ptr6) = 'X';
    
    // 等待监控线程检测到篡改
    printf("   Waiting for monitor to detect tampering...\n");
    sodium_sleep(2);
    
    sodium_memsec_free(ptr6);
    printf("   sodium_memsec_free passed\n");
    
    printf("\n7. Testing sodium_memsec_realloc...\n");
    void *ptr7 = sodium_memsec_malloc(TEST_SIZE);
    assert(ptr7 != NULL);
    
    // 写入一些测试数据
    memcpy(ptr7, test_data, data_len);
    
    // 重新分配更大的内存
    void *ptr7_new = sodium_memsec_realloc(ptr7, TEST_SIZE * 2);
    assert(ptr7_new != NULL);
    printf("   sodium_memsec_realloc passed\n");
    
    // 验证数据是否保留
    assert(memcmp(ptr7_new, test_data, data_len) == 0);
    printf("   Data preservation after realloc verified\n");
    
    // 重新分配更小的内存
    void *ptr7_small = sodium_memsec_realloc(ptr7_new, TEST_SIZE / 2);
    assert(ptr7_small != NULL);
    printf("   sodium_memsec_realloc (smaller) passed\n");
    
    // 验证数据是否保留（只要新大小足够容纳数据）
    if (TEST_SIZE / 2 >= data_len) {
        assert(memcmp(ptr7_small, test_data, data_len) == 0);
        printf("   Data preservation after realloc (smaller) verified\n");
    }
    
    sodium_memsec_free(ptr7_small);
    printf("   sodium_memsec_free passed\n");
    
    printf("\n8. Testing sodium_memsec_clean...\n");
    void *ptr8 = sodium_memsec_malloc(TEST_SIZE);
    assert(ptr8 != NULL);
    
    // 写入一些测试数据
    memcpy(ptr8, test_data, data_len);
    
    // 清理内存
    sodium_memsec_clean(ptr8, TEST_SIZE);
    printf("   sodium_memsec_clean passed\n");
    
    // 验证内存是否被清理
    for (size_t i = 0; i < TEST_SIZE; i++) {
        assert(((unsigned char *)ptr8)[i] == 0);
    }
    printf("   Memory cleaning verified\n");
    
    sodium_memsec_free(ptr8);
    printf("   sodium_memsec_free passed\n");
    
    printf("\nAll tests passed!\n");
    
    return 0;
}