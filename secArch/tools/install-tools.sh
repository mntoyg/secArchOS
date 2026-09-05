#!/usr/bin/env bash
set -euo pipefail
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_DIR="$(cd "$SCRIPT_DIR/.." && pwd)"
BIN="$PROJECT_DIR/bin/install-tools"

CYAN=$'\033[0;36m'; GREEN=$'\033[0;32m'; RED=$'\033[0;31m'; RESET=$'\033[0m'
log(){ printf '%s[*]%s %s\n' "$CYAN" "$RESET" "$1"; }
die(){ printf '%s[x]%s %s\n' "$RED" "$RESET" "$1" >&2; exit 1; }

if [ ! -x "$BIN" ]; then
    log "ยังไม่ได้ build install-tools — กำลัง make..."
    command -v make >/dev/null 2>&1 || die "ไม่พบ make (ติดตั้ง base-devel)"
    make -C "$PROJECT_DIR" install-tools || die "build ล้มเหลว"
fi
printf '%s[+]%s ส่งต่อไปยัง C++ installer...\n' "$GREEN" "$RESET"
exec "$BIN" "$@"
