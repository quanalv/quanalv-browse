#!/bin/sh
# Portable SHA-256 generator and verifier for Linux (sha256sum) and FreeBSD/Molcore (sha256).
set -eu

compute_hash() {
    if command -v sha256sum >/dev/null 2>&1; then
        sha256sum "$1" | awk '{print $1}'
    elif command -v sha256 >/dev/null 2>&1; then
        sha256 -q "$1"
    else
        echo "ERROR: Neither sha256sum nor sha256 is installed." >&2
        exit 1
    fi
}

usage() {
    echo "Usage:" >&2
    echo "  $0 --generate <file>" >&2
    echo "  $0 --verify <file> [file.sha256]" >&2
    exit 2
}

[ "$#" -ge 2 ] || usage
MODE="$1"
TARGET="$2"

[ -f "$TARGET" ] || { echo "ERROR: File not found: $TARGET" >&2; exit 1; }

case "$MODE" in
    --generate)
        HASH="$(compute_hash "$TARGET")"
        BASE="$(basename "$TARGET")"
        OUT="${TARGET}.sha256"
        printf '%s  %s\n' "$HASH" "$BASE" > "$OUT"
        echo "SHA-256 written to $OUT"
        echo "$HASH  $BASE"
        ;;
    --verify)
        SUMFILE="${3:-${TARGET}.sha256}"
        [ -f "$SUMFILE" ] || { echo "ERROR: Checksum file not found: $SUMFILE" >&2; exit 1; }
        EXPECTED="$(awk 'NR==1 {print tolower($1)}' "$SUMFILE")"
        ACTUAL="$(compute_hash "$TARGET" | tr 'A-Z' 'a-z')"
        if [ "$EXPECTED" = "$ACTUAL" ] && [ -n "$ACTUAL" ]; then
            echo "OK: SHA-256 verified for $(basename "$TARGET") ($ACTUAL)"
            exit 0
        else
            echo "FAIL: SHA-256 mismatch for $(basename "$TARGET")" >&2
            echo "  Expected: $EXPECTED" >&2
            echo "  Actual:   $ACTUAL" >&2
            exit 1
        fi
        ;;
    *)
        usage
        ;;
esac
