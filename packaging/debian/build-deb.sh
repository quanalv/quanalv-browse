#!/bin/sh
# Builds a native Debian (.deb) package via CMake + CPack and generates/verifies its SHA-256 checksum.
set -eu

SCRIPT_DIR="$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)"
REPO_ROOT="$(CDPATH= cd -- "$SCRIPT_DIR/../.." && pwd)"
BUILD_DIR="${BUILD_DIR:-$REPO_ROOT/build}"

cd "$REPO_ROOT"
cmake -B "$BUILD_DIR" -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX=/usr
cmake --build "$BUILD_DIR"

cd "$BUILD_DIR"
cpack -G DEB

DEB_FILE="$(ls -t "$BUILD_DIR"/quanalv-browse_*.deb | head -n 1)"
sh "$REPO_ROOT/packaging/unix/verify-sha256.sh" --generate "$DEB_FILE"
sh "$REPO_ROOT/packaging/unix/verify-sha256.sh" --verify "$DEB_FILE"
echo "Native Debian package ready: $DEB_FILE"
