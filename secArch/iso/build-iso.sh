#!/usr/bin/env bash
set -euo pipefail
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_DIR="$(cd "$SCRIPT_DIR/.." && pwd)"
BIN="$PROJECT_DIR/bin/isobuilder"

CYAN=$'\033[0;36m'; GREEN=$'\033[0;32m'; YELLOW=$'\033[1;33m'; RED=$'\033[0;31m'; RESET=$'\033[0m'
log(){ printf '%s[*]%s %s\n' "$CYAN" "$RESET" "$1"; }
die(){ printf '%s[x]%s %s\n' "$RED" "$RESET" "$1" >&2; exit 1; }

[ "$(id -u)" -eq 0 ] || die "การ build ISO ต้องใช้ root: sudo $0"
command -v mkarchiso >/dev/null 2>&1 || printf '%s[!]%s ยังไม่ได้ติดตั้ง archiso (pacman -S archiso)\n' "$YELLOW" "$RESET"

if [ ! -x "$BIN" ]; then
    log "build isobuilder..."; make -C "$PROJECT_DIR" isobuilder || die "build ล้มเหลว"
fi

log "เตรียม archiso profile..."; "$BIN" --prepare
log "เริ่ม build ISO (ใช้เวลานาน)..."; "$BIN" --build
printf '%s[+]%s เสร็จ — ไฟล์ .iso อยู่ที่ %s/build/iso-out/\n' "$GREEN" "$RESET" "$PROJECT_DIR"
