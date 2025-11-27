# CMakeLists.txt for sodium error handling framework

# Add error handling source files
set(ERROR_HANDLING_SOURCES
    error_handling.c
)

# Add error handling header files
set(ERROR_HANDLING_HEADERS
    ${CMAKE_CURRENT_SOURCE_DIR}/../include/sodium/error_handling.h
)

# Add to sodium library
list(APPEND SODIUM_SOURCES ${ERROR_HANDLING_SOURCES})
list(APPEND SODIUM_HEADERS ${ERROR_HANDLING_HEADERS})

# Update parent scope variables
set(SODIUM_SOURCES ${SODIUM_SOURCES} PARENT_SCOPE)
set(SODIUM_HEADERS ${SODIUM_HEADERS} PARENT_SCOPE)

# Add include directories
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/../include)

# Platform-specific configuration
if(WIN32)
    # Windows-specific flags and libraries
    add_definitions(-DWIN32_LEAN_AND_MEAN)
    target_link_libraries(sodium PRIVATE kernel32 user32 gdi32 winspool comdlg32 advapi32 shell32 ole32 oleaut32 uuid odbc32 odbccp32)
elseif(UNIX)
    # Unix-specific flags and libraries
    target_link_libraries(sodium PRIVATE pthread dl)
    if(APPLE)
        # macOS-specific flags
        add_definitions(-DOSX)
    else()
        # Linux/BSD-specific flags
        add_definitions(-DLINUX)
    endif()
endif()

# Compilation options
if(CMAKE_COMPILER_IS_GNUCC OR CMAKE_COMPILER_IS_GNUCXX)
    # GCC-specific options
    add_compile_options(-Wall -Wextra -Wpedantic -Werror)
    add_compile_options(-fstack-protector-strong)
    add_compile_options(-D_FORTIFY_SOURCE=2)
elseif(MSVC)
    # MSVC-specific options
    add_compile_options(/W4 /WX)
    add_compile_options(/GS /guard:cf)
    add_compile_options(/D_SCL_SECURE_NO_WARNINGS)
endif()

# Enable error handling by default
option(SODIUM_ENABLE_ERROR_HANDLING "Enable error handling framework" ON)
option(SODIUM_ENABLE_NULL_POINTER_PROTECTION "Enable null pointer protection" ON)
option(SODIUM_ENABLE_MEMORY_PROTECTION "Enable memory protection" ON)
option(SODIUM_ENABLE_NETWORK_PROTECTION "Enable network protection" ON)
option(SODIUM_ENABLE_STACK_TRACE "Enable stack trace support" OFF)

# Add compile definitions based on options
if(SODIUM_ENABLE_ERROR_HANDLING)
    add_definitions(-DSODIUM_ENABLE_ERROR_HANDLING)
    if(SODIUM_ENABLE_NULL_POINTER_PROTECTION)
        add_definitions(-DSODIUM_ENABLE_NULL_POINTER_PROTECTION)
    endif()
    if(SODIUM_ENABLE_MEMORY_PROTECTION)
        add_definitions(-DSODIUM_ENABLE_MEMORY_PROTECTION)
    endif()
    if(SODIUM_ENABLE_NETWORK_PROTECTION)
        add_definitions(-DSODIUM_ENABLE_NETWORK_PROTECTION)
    endif()
    if(SODIUM_ENABLE_STACK_TRACE)
        add_definitions(-DSODIUM_ENABLE_STACK_TRACE)
    endif()
endif()
