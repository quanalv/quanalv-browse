#!/bin/sh
# Builds a native FreeBSD / Molcore 1.0 (.pkg) package and generates/verifies its SHA-256 checksum.
set -eu

SCRIPT_DIR="$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)"
REPO_ROOT="$(CDPATH= cd -- "$SCRIPT_DIR/../.." && pwd)"
BUILD_DIR="${BUILD_DIR:-$REPO_ROOT/build}"
STAGE_DIR="$BUILD_DIR/freebsd-stage"
OUT_DIR="$BUILD_DIR/freebsd-pkg"
VERSION="${VERSION:-0.1.0}"

command -v pkg >/dev/null 2>&1 || {
    echo "ERROR: FreeBSD 'pkg' tool is required to build a .pkg package." >&2
    exit 1
}

cd "$REPO_ROOT"
cmake -B "$BUILD_DIR" -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX=/usr/local
cmake --build "$BUILD_DIR"

rm -rf "$STAGE_DIR" "$OUT_DIR"
mkdir -p "$STAGE_DIR" "$OUT_DIR"
DESTDIR="$STAGE_DIR" cmake --install "$BUILD_DIR"

sed "s/@VERSION@/$VERSION/g" "$SCRIPT_DIR/+MANIFEST.in" > "$BUILD_DIR/+MANIFEST"

(
    cd "$STAGE_DIR/usr/local"
    find . -type f | sed 's|^\./||' | sort
) > "$BUILD_DIR/pkg-plist"

pkg create -m "$BUILD_DIR" -r "$STAGE_DIR" -p "$BUILD_DIR/pkg-plist" -o "$OUT_DIR"

PKG_FILE="$(ls -t "$OUT_DIR"/quanalv-browse-*.pkg | head -n 1)"
sh "$REPO_ROOT/packaging/unix/verify-sha256.sh" --generate "$PKG_FILE"
sh "$REPO_ROOT/packaging/unix/verify-sha256.sh" --verify "$PKG_FILE"
echo "Native FreeBSD / Molcore package ready: $PKG_FILE"
