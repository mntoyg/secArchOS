#!/usr/bin/env bash
set -euo pipefail
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_DIR="$(cd "$SCRIPT_DIR/.." && pwd)"
BIN="$PROJECT_DIR/bin/kconfgen"

CYAN=$'\033[0;36m'; GREEN=$'\033[0;32m'; YELLOW=$'\033[1;33m'; RED=$'\033[0;31m'; RESET=$'\033[0m'
log(){ printf '%s[*]%s %s\n' "$CYAN" "$RESET" "$1"; }
die(){ printf '%s[x]%s %s\n' "$RED" "$RESET" "$1" >&2; exit 1; }

command -v make >/dev/null 2>&1 || die "ไม่พบ make"
if [ ! -x "$BIN" ]; then log "build kconfgen..."; make -C "$PROJECT_DIR" kconfgen || die "build ล้มเหลว"; fi

log "แสดง hardened kernel config diff..."; "$BIN" --diff || true
log "generate hardened config (kernel/config-secarch)..."; "$BIN" --generate

printf '%s[!]%s ขั้นตอน compile kernel จริงต้องมี kernel source + เวลานาน\n' "$YELLOW" "$RESET"
printf '    แนะนำ: ใช้ config ที่ generate ไว้กับ PKGBUILD ของ linux (makepkg -s)\n'
printf '    patches อยู่ที่: %s/patches/\n' "$SCRIPT_DIR"
printf '%s[+]%s config พร้อมใช้แล้ว\n' "$GREEN" "$RESET"
