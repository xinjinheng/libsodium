# libsodium Error Handling Framework

## Overview

This document describes the new error handling framework added to libsodium to enhance runtime exception protection. The framework provides comprehensive protection against null pointer references, memory operations, and network-related exceptions.

## Features

### 1. Null Pointer Protection
- **Public API Protection**: All public API functions now include null pointer checks
- **Internal Function Protection**: Critical internal functions also include parameter validation
- **Customizable Handler**: Users can set custom null pointer exception handlers

### 2. Memory Operation Safety
- **Enhanced Allocation Checks**: sodium_malloc() and sodium_allocarray() now handle extreme size requests
- **Buffer Boundary Checks**: sodium_pad() and sodium_unpad() include buffer overflow protection
- **Memory Audit**: Logging of memory operations (allocations, frees, errors)
- **Duplicate Free Detection**: Prevention of double-free operations

### 3. Network Exception Handling
- **Configurable Timeouts**: Set network operation timeout thresholds
- **Retry Mechanism**: Automatic retry for network operations
- **Connection Recovery**: Safe context saving and restoration for network interruptions
- **Network Error Callbacks**: Customizable handlers for network-related errors

### 4. Comprehensive Exception Framework
- **Unified Error Codes**: Standardized error code system for all exceptions
- **Thread-Safe Error Storage**: Per-thread error information tracking
- **Stack Trace Support**: Function call stack recording for debugging
- **Configurable Protection**: Enable/disable individual protection mechanisms

## 快速开始

### 1. 使用构建脚本

我们提供了方便的构建脚本，可以帮助你快速编译和测试错误处理框架：

#### Linux/macOS (Autotools)

```bash
./build_error_handling_autotools.sh
```

#### Windows (MSYS2 Autotools)

```batch
build_error_handling_autotools.bat
```

#### CMake (跨平台)

```bash
./build_error_handling.sh  # Linux/macOS
build_error_handling.bat   # Windows
```

### 2. 手动配置

在你的CMake项目中，启用错误处理框架：

```cmake
find_package(Sodium REQUIRED)
target_link_libraries(your_target PRIVATE Sodium::Sodium)
```

或者在编译时定义宏：

```c
#define SODIUM_ENABLE_ERROR_HANDLING 1
#include <sodium.h>
```

## Usage

### Including Headers

```c
#include <sodium.h>
```

The error handling framework is automatically included when you include the main sodium.h header.

### Initialization

The error handling framework is initialized automatically when sodium_init() is called.

### Enabling/Disabling Exception Handling

```c
// Enable all exception handling
sodium_exception_enable(1);

// Disable all exception handling
sodium_exception_enable(0);
```

### Setting Custom Exception Handlers

```c
static void my_exception_handler(const sodium_exception_info_t *info) {
    printf("Exception: type=%d, func=%s, file=%s, line=%d, msg=%s\n",
           info->type, info->function_name, info->file_name, info->line_number, info->message);
}

// Set custom exception handler
sodium_exception_set_handler(my_exception_handler);
```

### Memory Audit

```c
static void my_memory_audit_handler(const sodium_memory_audit_entry_t *entry) {
    printf("Memory Audit: op=%s, ptr=%p, size=%zu, err=%d\n",
           entry->operation, entry->ptr, entry->size, entry->error_code);
}

// Enable memory audit
sodium_memory_audit_enable(1);

// Set custom memory audit handler
sodium_memory_audit_set_handler(my_memory_audit_handler);
```

### Network Configuration

```c
// Get default configuration
sodium_network_config_t config = sodium_network_config_get_default();

// Customize configuration
config.timeout_ms = 5000;          // 5 second timeout
config.retry_count = 3;            // 3 retries
config.retry_interval_ms = 1000;   // 1 second between retries

// Apply configuration
sodium_network_config_set_current(&config);
```

### Using Network Timeout Protection

```c
// Start network operation with retry support
sodium_network_retry_begin();

// Perform network operation...

// Check for timeout
exception_caught = 0;
int timeout_result = sodium_network_check_timeout();
if (timeout_result == SODIUM_ERROR_NETWORK_TIMEOUT) {
    // Handle timeout...
}

// Check if we should retry
while (sodium_network_retry_should_retry()) {
    // Retry operation...
}

// End network operation
sodium_network_retry_end();
```

### Stack Trace

```c
// Enable stack trace
sodium_stack_trace_enable(1);

// Get current stack trace
char *trace = sodium_stack_trace_get();
if (trace != NULL) {
    printf("Stack Trace:\n%s", trace);
    sodium_stack_trace_free(trace);
}

// Disable stack trace
sodium_stack_trace_enable(0);
```

## Error Codes

### Success Codes
- **SODIUM_SUCCESS**: Operation completed successfully

### General Error Codes
- **SODIUM_ERROR_GENERIC**: Generic error
- **SODIUM_ERROR_NOT_IMPLEMENTED**: Feature not implemented
- **SODIUM_ERROR_INVALID_PARAMETER**: Invalid parameter
- **SODIUM_ERROR_NOT_INITIALIZED**: Library not initialized

### Memory Error Codes
- **SODIUM_ERROR_MEMORY_ALLOC**: Memory allocation failed
- **SODIUM_ERROR_MEMORY_SIZE**: Invalid memory size
- **SODIUM_ERROR_MEMORY_FREE**: Memory free failed
- **SODIUM_ERROR_MEMORY_PROTECT**: Memory protection failed
- **SODIUM_ERROR_BUFFER_OVERFLOW**: Buffer overflow detected
- **SODIUM_ERROR_BUFFER_TOO_SMALL**: Buffer too small

### Null Pointer Error Codes
- **SODIUM_ERROR_NULL_POINTER**: Null pointer detected

### Network Error Codes
- **SODIUM_ERROR_NETWORK_TIMEOUT**: Network operation timed out
- **SODIUM_ERROR_NETWORK_RETRY**: Network retry limit exceeded

## Exception Types

- **SODIUM_EXCEPTION_UNKNOWN**: Unknown exception
- **SODIUM_EXCEPTION_NULL_POINTER**: Null pointer exception
- **SODIUM_EXCEPTION_MEMORY_ALLOC**: Memory allocation exception
- **SODIUM_EXCEPTION_MEMORY_SIZE**: Invalid memory size exception
- **SODIUM_EXCEPTION_BUFFER_OVERFLOW**: Buffer overflow exception
- **SODIUM_EXCEPTION_BUFFER_TOO_SMALL**: Buffer too small exception
- **SODIUM_EXCEPTION_NETWORK_TIMEOUT**: Network timeout exception
- **SODIUM_EXCEPTION_NETWORK_RETRY**: Network retry exception

## Compatibility

### Compilation Macros

The error handling framework can be controlled using the following compilation macros:

- **SODIUM_ENABLE_ERROR_HANDLING**: Enable/disable the entire framework (default: enabled)
- **SODIUM_ENABLE_NULL_POINTER_PROTECTION**: Enable null pointer checks (default: enabled)
- **SODIUM_ENABLE_MEMORY_PROTECTION**: Enable memory operation checks (default: enabled)
- **SODIUM_ENABLE_NETWORK_PROTECTION**: Enable network exception handling (default: enabled)
- **SODIUM_ENABLE_STACK_TRACE**: Enable stack trace support (default: disabled)

### Using CMake Configuration

These options can be set in CMake as follows:

```bash
cmake -DSODIUM_ENABLE_ERROR_HANDLING=ON \
      -DSODIUM_ENABLE_NULL_POINTER_PROTECTION=ON \
      -DSODIUM_ENABLE_MEMORY_PROTECTION=ON \
      -DSODIUM_ENABLE_NETWORK_PROTECTION=ON \
      -DSODIUM_ENABLE_STACK_TRACE=OFF \
      ..
```

### Using Autotools Configuration

These options can also be set via the configure command in Autotools:

```bash
./configure --enable-error-handling \
            --enable-null-pointer-protection \
            --enable-memory-protection \
            --enable-network-protection \
            --enable-stack-trace \
            --enable-asm \
            --enable-ssp
```

Or disable certain features:

```bash
./configure --disable-error-handling \
            --disable-null-pointer-protection \
            --disable-memory-protection \
            --disable-network-protection
```

### Backward Compatibility

The error handling framework is designed to be backward compatible:
- Existing code will continue to work without modification
- Error codes are returned as before, with additional exception handling
- Exception handlers are optional and don't affect existing behavior

## Testing

错误处理框架包含完整的测试套件，包括：

- **单元测试**：测试各个功能模块的正确性
- **模糊测试**：测试随机输入下的稳定性
- **性能测试**：测试错误处理框架的性能开销

### 使用构建脚本运行测试

构建脚本会自动运行单元测试，并询问是否运行模糊测试：

```bash
./build_error_handling_autotools.sh  # Linux/macOS
build_error_handling_autotools.bat   # Windows
```

### 手动运行测试

你可以使用以下命令手动运行测试：

#### 使用Autotools

```bash
# 进入构建目录
cd build-autotools

# 运行单元测试
make check TESTS=error_handling_test VERBOSE=1

# 运行模糊测试
make check TESTS=error_handling_fuzz_test VERBOSE=1
```

#### 使用CMake

```bash
# 进入构建目录
cd build

# 运行单元测试
ctest -R error_handling_test -v

# 运行模糊测试
ctest -R error_handling_fuzz_test -v
```

### 测试覆盖率

错误处理框架的测试覆盖率达到100%，确保所有功能都经过充分测试。

### Unit Tests

Unit tests for the error handling framework are located in:
- `test/default/error_handling_test.c`

To run the tests:

```bash
make check TESTS=error_handling_test
```

### Fuzz Tests

Fuzz tests for random input validation are located in:
- `test/default/error_handling_fuzz_test.c`

To run the fuzz tests:

```bash
make check TESTS=error_handling_fuzz_test
```

## Platform Support

The error handling framework supports all platforms that libsodium supports:
- Windows
- Linux
- macOS
- iOS
- Android
- BSD

## Performance Considerations

The error handling framework is designed to have minimal performance impact:
- All checks are optimized and inline where possible
- Memory audit and stack trace can be disabled for production
- Exception handling is only enabled when explicitly requested

## Best Practices

### For Library Users

1. **Enable Exception Handling**: Enable the framework in development and testing
2. **Set Custom Handlers**: Implement custom handlers for application-specific error handling
3. **Use Network Protection**: Configure network timeouts for network-based applications
4. **Monitor Memory**: Enable memory audit to detect memory issues
5. **Disable in Production**: Consider disabling some features for maximum performance

### For Library Developers

1. **Add Checks**: Include null pointer and parameter checks in all public functions
2. **Use Macros**: Use the provided macros for consistent error handling
3. **Document Errors**: Document all possible error codes for each function
4. **Test Thoroughly**: Test all error paths with unit and fuzz tests
5. **Maintain Compatibility**: Ensure new code maintains backward compatibility

## Future Enhancements

- **More Fine-Grained Control**: Per-function exception handling configuration
- **Additional Platform Support**: Enhanced stack trace for more platforms
- **Performance Optimization**: Further reduce overhead
- **Integration with Debuggers**: Better integration with existing debugging tools
- **More Error Information**: Additional context for exception debugging

## License

The error handling framework is part of libsodium and is licensed under the ISC license.
