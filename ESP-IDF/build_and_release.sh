#!/bin/bash

# Deye Hub ESP-IDF 3.0 - Build and Release Script
# Usage: ./build_and_release.sh [version] [prerelease]

set -e

# Configuration
PROJECT_DIR="/root/.config/openchamber/chats/2026-12-25/session-1798170627001-4k8w00wsso/ESP-IDF"
BUILD_DIR="$PROJECT_DIR/build"
RELEASE_DIR="$PROJECT_DIR/releases"
VERSION=${1:-"3.0.0-M2-TEST"}
PRERELEASE=${2:-false}

# Colors
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
BLUE='\033[0;34m'
NC='\033[0m' # No Color

# Logging
log_info() {
    echo -e "${BLUE}[INFO]${NC} $1"
}

log_success() {
    echo -e "${GREEN}[SUCCESS]${NC} $1"
}

log_warning() {
    echo -e "${YELLOW}[WARNING]${NC} $1"
}

log_error() {
    echo -e "${RED}[ERROR]${NC} $1"
}

# Check if we're in the right directory
if [ ! -f "$PROJECT_DIR/build_test_firmware.py" ]; then
    log_error "Not in ESP-IDF project directory!"
    exit 1
fi

# Create release directory
mkdir -p "$RELEASE_DIR"

# Build firmware
log_info "Building firmware v$VERSION..."
cd "$PROJECT_DIR"

# Clean previous build
rm -rf "$BUILD_DIR"
rm -f SHA256SUMS.txt manifest.json FLASH_INSTRUCTIONS.md

# Build firmware
python3 build_test_firmware.py

# Copy release files
cp SHA256SUMS.txt manifest.json FLASH_INSTRUCTIONS.md "$RELEASE_DIR/"

# Create archive
ARCHIVE_NAME="deye-hub-esp-idf-3.0-test-v$VERSION"
cd "$PROJECT_DIR"
tar -czf "$RELEASE_DIR/$ARCHIVE_NAME.tar.gz" \
    build/firmware.bin \
    SHA256SUMS.txt \
    manifest.json \
    FLASH_INSTRUCTIONS.md

# Create zip archive
zip -r "$RELEASE_DIR/$ARCHIVE_NAME.zip" \
    build/firmware.bin \
    SHA256SUMS.txt \
    manifest.json \
    FLASH_INSTRUCTIONS.md

# Create release tag
log_info "Creating release tag v$VERSION..."
git tag -f "v$VERSION"
git push origin "v$VERSION"

# Wait for GitHub Actions to create release
log_info "Waiting for GitHub Actions to create release..."
sleep 10

# Check if release was created
if curl -s "https://api.github.com/repos/Ponamarenko/deye-hub/releases/tags/v$VERSION" | grep -q "tag_name"; then
    log_success "Release v$VERSION created successfully!"
    log_info "Release URL: https://github.com/Ponamarenko/deye-hub/releases/tag/v$VERSION"
else
    log_warning "Release may not have been created automatically. Check GitHub Actions."
fi

# Display release files
log_success "Release files created:"
cd "$RELEASE_DIR"
ls -la

# Show download commands
echo ""
log_info "Download commands:"
echo "  Firmware: wget https://github.com/Ponamarenko/deye-hub/releases/download/v$VERSION/firmware.bin"
echo "  Archive:  wget https://github.com/Ponamarenko/deye-hub/releases/download/v$VERSION/$ARCHIVE_NAME.tar.gz"
echo "  ZIP:      wget https://github.com/Ponamarenko/deye-hub/releases/download/v$VERSION/$ARCHIVE_NAME.zip"

# Show flash commands
echo ""
log_info "Flash commands:"
echo "  1. Erase:  esptool.py --chip esp32s3 -p /dev/ttyUSB0 erase_flash"
echo "  2. Flash:  esptool.py --chip esp32s3 -p /dev/ttyUSB0 write_flash -z 0x0 firmware.bin"
echo "  3. Setup:  http://192.168.4.1 (after boot)"

log_success "Build and release completed!"