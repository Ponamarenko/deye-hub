#!/bin/bash

# Deye Hub ESP-IDF 3.0 - Release Verification Script
# Usage: ./verify_release.sh [version]

set -e

# Configuration
VERSION=${1:-"3.0.0-M2-TEST"}
RELEASE_URL="https://github.com/Ponamarenko/deye-hub/releases/download/v$VERSION"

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

# Check if curl is available
if ! command -v curl &> /dev/null; then
    log_error "curl is required but not installed"
    exit 1
fi

# Check if sha256sum is available
if ! command -v sha256sum &> /dev/null; then
    log_error "sha256sum is required but not installed"
    exit 1
fi

log_info "Verifying release v$VERSION..."
echo "Release URL: $RELEASE_URL"
echo ""

# Check if release exists
if ! curl -s -I "$RELEASE_URL/firmware.bin" | grep -q "200 OK"; then
    log_error "Release v$VERSION not found!"
    log_info "Check: https://github.com/Ponamarenko/deye-hub/releases"
    exit 1
fi

log_success "Release v$VERSION exists!"

# Download files
log_info "Downloading release files..."

# Download firmware
curl -s -o "firmware.bin" "$RELEASE_URL/firmware.bin"
log_success "Downloaded: firmware.bin"

# Download checksums
curl -s -o "SHA256SUMS.txt" "$RELEASE_URL/SHA256SUMS.txt"
log_success "Downloaded: SHA256SUMS.txt"

# Download manifest
curl -s -o "manifest.json" "$RELEASE_URL/manifest.json"
log_success "Downloaded: manifest.json"

# Download instructions
curl -s -o "FLASH_INSTRUCTIONS.md" "$RELEASE_URL/FLASH_INSTRUCTIONS.md"
log_success "Downloaded: FLASH_INSTRUCTIONS.md"

# Verify checksums
log_info "Verifying checksums..."
if sha256sum -c SHA256SUMS.txt; then
    log_success "Checksum verification passed!"
else
    log_error "Checksum verification failed!"
    exit 1
fi

# Show file info
echo ""
log_info "File information:"
ls -lh firmware.bin SHA256SUMS.txt manifest.json FLASH_INSTRUCTIONS.md

# Show manifest content
echo ""
log_info "Release manifest:"
cat manifest.json | jq '.' 2>/dev/null || cat manifest.json

# Show flash commands
echo ""
log_info "Flash commands:"
echo "  1. Erase:  esptool.py --chip esp32s3 -p /dev/ttyUSB0 erase_flash"
echo "  2. Flash:  esptool.py --chip esp32s3 -p /dev/ttyUSB0 write_flash -z 0x0 firmware.bin"
echo "  3. Setup:  http://192.168.4.1 (after boot)"

# Cleanup
echo ""
log_info "Cleanup..."
rm -f firmware.bin SHA256SUMS.txt manifest.json FLASH_INSTRUCTIONS.md
log_success "Verification completed successfully!"

# Show release URL
echo ""
log_success "Release URL: https://github.com/Ponamarenko/deye-hub/releases/tag/v$VERSION"