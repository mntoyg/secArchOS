#!/usr/bin/env bash
set -euo pipefail
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_DIR="$(cd "$SCRIPT_DIR/.." && pwd)"
BIN="$PROJECT_DIR/bin/build-pkg"

CYAN=$'\033[0;36m'; GREEN=$'\033[0;32m'; RED=$'\033[0;31m'; RESET=$'\033[0m'
log(){ printf '%s[*]%s %s\n' "$CYAN" "$RESET" "$1"; }
die(){ printf '%s[x]%s %s\n' "$RED" "$RESET" "$1" >&2; exit 1; }

command -v make >/dev/null 2>&1 || die "ไม่พบ make"
if [ ! -x "$BIN" ]; then log "build build-pkg..."; make -C "$PROJECT_DIR" build-pkg || die "build ล้มเหลว"; fi

log "ส่งต่อไปยัง C++ package builder..."
exec "$BIN" "${@:---list}"
