#!/bin/bash

# Build script for libsodium error handling framework (Autotools)

set -e

# Colors for output
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
NC='\033[0m' # No Color

# Configuration
BUILD_DIR="build-autotools"
SOURCE_DIR="."
INSTALL_DIR="install-autotools"

# Options
ENABLE_ERROR_HANDLING=yes
ENABLE_NULL_POINTER_PROTECTION=yes
ENABLE_MEMORY_PROTECTION=yes
ENABLE_NETWORK_PROTECTION=yes
ENABLE_STACK_TRACE=no
ENABLE_ASM=yes
ENABLE_SSP=yes

# Print header
printf "%b\n" "${GREEN}libsodium Error Handling Framework Build Script (Autotools)${NC}"
printf "%b\n" "=============================================================\n"

# Check for autotools
if ! command -v autoreconf &> /dev/null; then
    printf "%b\n" "${RED}Error: autoreconf is not installed${NC}"
    exit 1
fi

if ! command -v automake &> /dev/null; then
    printf "%b\n" "${RED}Error: automake is not installed${NC}"
    exit 1
fi

if ! command -v autoconf &> /dev/null; then
    printf "%b\n" "${RED}Error: autoconf is not installed${NC}"
    exit 1
fi

# Check for make
if ! command -v make &> /dev/null; then
    printf "%b\n" "${RED}Error: make is not installed${NC}"
    exit 1
fi

# Clean previous build
printf "%b\n" "${YELLOW}Cleaning previous build...${NC}"
rm -rf "$BUILD_DIR" "$INSTALL_DIR" "config.log" "config.status" "Makefile"
rm -rf "src/libsodium/config.log" "src/libsodium/config.status" "src/libsodium/Makefile"

# Run autoreconf
printf "%b\n" "${YELLOW}Running autoreconf...${NC}"
autoreconf -i

# Create build directory
printf "%b\n" "${YELLOW}Creating build directory...${NC}"
mkdir -p "$BUILD_DIR"
cd "$BUILD_DIR"

# Run configure
printf "%b\n" "${YELLOW}Configuring with autotools...${NC}"
../configure \
    --prefix="$SOURCE_DIR/$INSTALL_DIR" \
    --enable-error-handling=$ENABLE_ERROR_HANDLING \
    --enable-null-pointer-protection=$ENABLE_NULL_POINTER_PROTECTION \
    --enable-memory-protection=$ENABLE_MEMORY_PROTECTION \
    --enable-network-protection=$ENABLE_NETWORK_PROTECTION \
    --enable-stack-trace=$ENABLE_STACK_TRACE \
    --enable-asm=$ENABLE_ASM \
    --enable-ssp=$ENABLE_SSP \
    CFLAGS="-O2 -g -Wall -Wextra -Wpedantic"

# Build
printf "%b\n" "${YELLOW}Building libsodium...${NC}"
make -j$(nproc)

# Install
printf "%b\n" "${YELLOW}Installing libsodium...${NC}"
make install

# Build examples
printf "%b\n" "${YELLOW}Building examples...${NC}"
cd "$SOURCE_DIR"
mkdir -p "$BUILD_DIR/examples"
cd "$BUILD_DIR/examples"

cmake "$SOURCE_DIR/examples" \
    -DCMAKE_BUILD_TYPE=Debug \
    -DCMAKE_PREFIX_PATH="$SOURCE_DIR/$INSTALL_DIR"

make -j$(nproc)

# Run tests
printf "%b\n" "${YELLOW}Running tests...${NC}"
cd "$SOURCE_DIR/$BUILD_DIR"

# Run unit tests
printf "%b\n" "${GREEN}\nRunning unit tests...${NC}"
make check TESTS=error_handling_test VERBOSE=1

# Run fuzz tests (optional, can be time-consuming)
read -p "${YELLOW}Run fuzz tests? (y/N): ${NC}" -n 1 -r
printf "\n"
if [[ $REPLY =~ ^[Yy]$ ]]; then
    printf "%b\n" "${GREEN}Running fuzz tests...${NC}"
    make check TESTS=error_handling_fuzz_test VERBOSE=1
fi

# Run example
printf "%b\n" "${YELLOW}\nRunning example...${NC}"
./examples/error_handling_example

# Print summary
printf "%b\n" "\n${GREEN}=============================================================${NC}"
printf "%b\n" "${GREEN}Build completed successfully!${NC}"
printf "%b\n" "${GREEN}=============================================================${NC}"
printf "%b\n" "${YELLOW}Build directory:${NC} $SOURCE_DIR/$BUILD_DIR"
printf "%b\n" "${YELLOW}Install directory:${NC} $SOURCE_DIR/$INSTALL_DIR"
printf "%b\n" "${YELLOW}Examples directory:${NC} $SOURCE_DIR/$BUILD_DIR/examples"
printf "%b\n" "${YELLOW}Tests directory:${NC} $SOURCE_DIR/$BUILD_DIR/test/default"
printf "%b\n" "\n${GREEN}To run tests again:${NC}"
printf "%b\n" "  cd $SOURCE_DIR/$BUILD_DIR"
printf "%b\n" "  make check TESTS=error_handling_test VERBOSE=1"
printf "%b\n" "\n${GREEN}To run fuzz tests again:${NC}"
printf "%b\n" "  cd $SOURCE_DIR/$BUILD_DIR"
printf "%b\n" "  make check TESTS=error_handling_fuzz_test VERBOSE=1"
printf "%b\n" "\n${GREEN}To run the example again:${NC}"
printf "%b\n" "  $SOURCE_DIR/$BUILD_DIR/examples/error_handling_example"
printf "%b\n" "\n${YELLOW}Note:${NC} You can customize the build by modifying the options at the top of this script."
