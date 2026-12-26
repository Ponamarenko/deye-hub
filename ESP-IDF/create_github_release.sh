#!/bin/bash

# Create GitHub Release manually
# Usage: ./create_github_release.sh [version] [title] [description]

set -e

VERSION=${1:-"3.0.0-M2-TEST"}
TITLE=${2:-"Deye Hub ESP-IDF 3.0 - Test Release"}
DESCRIPTION=${3:-"Test release for development purposes"}

# Check if gh CLI is available
if ! command -v gh &> /dev/null; then
    echo "GitHub CLI (gh) is required but not installed"
    echo "Install it from: https://github.com/cli/cli"
    exit 1
fi

echo "Creating GitHub release: $VERSION"
echo "Title: $TITLE"
echo "Description: $DESCRIPTION"

# Create release
gh release create "$VERSION" \
    --title "$TITLE" \
    --notes "$DESCRIPTION" \
    "build/firmware.bin" \
    "SHA256SUMS.txt" \
    "manifest.json" \
    "FLASH_INSTRUCTIONS.md"

echo "Release created successfully!"