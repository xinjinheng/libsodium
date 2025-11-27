#!/bin/bash

# Build script for libsodium error handling framework

set -e

# Colors for output
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
NC='\033[0m' # No Color

# Configuration
BUILD_DIR="build"
SOURCE_DIR="."
INSTALL_DIR="install"

# Options
ENABLE_ERROR_HANDLING=1
ENABLE_NULL_POINTER_PROTECTION=1
ENABLE_MEMORY_PROTECTION=1
ENABLE_NETWORK_PROTECTION=1
ENABLE_STACK_TRACE=0

# Print header
printf "%b\n" "${GREEN}libsodium Error Handling Framework Build Script${NC}"
printf "%b\n" "==============================================\n"

# Check for cmake
if ! command -v cmake &> /dev/null; then
    printf "%b\n" "${RED}Error: cmake is not installed${NC}"
    exit 1
fi

# Check for make
if ! command -v make &> /dev/null; then
    printf "%b\n" "${RED}Error: make is not installed${NC}"
    exit 1
fi

# Clean previous build
printf "%b\n" "${YELLOW}Cleaning previous build...${NC}"
rm -rf "$BUILD_DIR" "$INSTALL_DIR"

# Create build directory
printf "%b\n" "${YELLOW}Creating build directory...${NC}"
mkdir -p "$BUILD_DIR"
cd "$BUILD_DIR"

# Run cmake
printf "%b\n" "${YELLOW}Configuring with cmake...${NC}"
cmake "$SOURCE_DIR/src/libsodium" \
    -DCMAKE_BUILD_TYPE=Debug \
    -DSODIUM_ENABLE_ERROR_HANDLING=$ENABLE_ERROR_HANDLING \
    -DSODIUM_ENABLE_NULL_POINTER_PROTECTION=$ENABLE_NULL_POINTER_PROTECTION \
    -DSODIUM_ENABLE_MEMORY_PROTECTION=$ENABLE_MEMORY_PROTECTION \
    -DSODIUM_ENABLE_NETWORK_PROTECTION=$ENABLE_NETWORK_PROTECTION \
    -DSODIUM_ENABLE_STACK_TRACE=$ENABLE_STACK_TRACE \
    -DCMAKE_INSTALL_PREFIX="$SOURCE_DIR/$INSTALL_DIR"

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
ctest -R error_handling_test -v

# Run fuzz tests (optional, can be time-consuming)
read -p "${YELLOW}Run fuzz tests? (y/N): ${NC}" -n 1 -r
printf "\n"
if [[ $REPLY =~ ^[Yy]$ ]]; then
    printf "%b\n" "${GREEN}Running fuzz tests...${NC}"
    ctest -R error_handling_fuzz_test -v
fi

# Run example
printf "%b\n" "${YELLOW}\nRunning example...${NC}"
./examples/error_handling_example

# Print summary
printf "%b\n" "\n${GREEN}==============================================${NC}"
printf "%b\n" "${GREEN}Build completed successfully!${NC}"
printf "%b\n" "${GREEN}==============================================${NC}"
printf "%b\n" "${YELLOW}Build directory:${NC} $SOURCE_DIR/$BUILD_DIR"
printf "%b\n" "${YELLOW}Install directory:${NC} $SOURCE_DIR/$INSTALL_DIR"
printf "%b\n" "${YELLOW}Examples directory:${NC} $SOURCE_DIR/$BUILD_DIR/examples"
printf "%b\n" "${YELLOW}Tests directory:${NC} $SOURCE_DIR/$BUILD_DIR/test/default"
printf "%b\n" "\n${GREEN}To run tests again:${NC}"
printf "%b\n" "  cd $SOURCE_DIR/$BUILD_DIR"
printf "%b\n" "  ctest -R error_handling_test -v"
printf "%b\n" "\n${GREEN}To run fuzz tests again:${NC}"
printf "%b\n" "  cd $SOURCE_DIR/$BUILD_DIR"
printf "%b\n" "  ctest -R error_handling_fuzz_test -v"
printf "%b\n" "\n${GREEN}To run the example again:${NC}"
printf "%b\n" "  $SOURCE_DIR/$BUILD_DIR/examples/error_handling_example"
printf "%b\n" "\n${YELLOW}Note:${NC} You can customize the build by modifying the options at the top of this script."
