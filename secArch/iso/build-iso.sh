#!/usr/bin/env bash
set -euo pipefail

RED=$'\033[0;31m'; GREEN=$'\033[0;32m'; YELLOW=$'\033[1;33m'
CYAN=$'\033[0;36m'; BOLD=$'\033[1m'; RESET=$'\033[0m'

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_DIR="$(cd "$SCRIPT_DIR/.." && pwd)"
BUILD_PKG="$PROJECT_DIR/bin/build-pkg"
ISOBUILDER="$PROJECT_DIR/bin/isobuilder"
ISO_OUT="$PROJECT_DIR/build/iso-out"
MIN_FREE_KB=$((8 * 1024 * 1024))

ASSUME_YES=0
SKIP_PKG=0
WORK_ARGS=()
WORK_PATH="${SECARCH_WORK:-/var/tmp/secarch-work}"

log()  { printf '%s[*]%s %s\n' "$CYAN" "$RESET" "$1"; }
ok()   { printf '%s[+]%s %s\n' "$GREEN" "$RESET" "$1"; }
warn() { printf '%s[!]%s %s\n' "$YELLOW" "$RESET" "$1"; }
die()  { printf '%s[x]%s %s\n' "$RED" "$RESET" "$1" >&2; exit 1; }

confirm() {
    [ "$ASSUME_YES" -eq 1 ] && return 0
    printf '%s[?]%s %s [y/N] ' "$YELLOW" "$RESET" "$1"
    read -r ans
    [[ "$ans" =~ ^[Yy]$ ]]
}

usage() {
    cat <<EOF
${BOLD}Usage:${RESET} $0 [options]

  -y, --yes        ไม่ถามยืนยัน
  --skip-pkg       ข้ามการ build package secarch-tools (ใช้ repo/secarch.db.tar.gz เดิม)
  --work <dir>     โฟลเดอร์ทำงานของ mkarchiso (ค่าเริ่มต้น $WORK_PATH)
  -h, --help       แสดง help

build ISO ครบวงจร: build package secarch-tools (user ปกติ) -> เพิ่มเข้า repo -> isobuilder --prepare และ --build (root)
รันเป็น user ปกติ (จะเรียก sudo เฉพาะขั้นที่ต้องใช้ root) หรือผ่าน sudo ก็ได้
ISO ออกที่ build/iso-out/ ต้องมีพื้นที่ว่างอย่างน้อย 8 GB ที่โฟลเดอร์ทำงาน
EOF
}

free_kb() {
    local dir="$1"
    while [ ! -d "$dir" ] && [ "$dir" != "/" ]; do dir="$(dirname "$dir")"; done
    df -Pk "$dir" | awk 'NR==2 {print $4}'
}

main() {
    while [ $# -gt 0 ]; do
        case "$1" in
            -y|--yes) ASSUME_YES=1 ;;
            --skip-pkg) SKIP_PKG=1 ;;
            --work)
                [ $# -ge 2 ] || die "ระบุ path: --work <dir>"
                WORK_PATH="$2"; WORK_ARGS=(--work "$2"); shift ;;
            -h|--help) usage; exit 0 ;;
            *) die "ไม่รู้จัก option: $1" ;;
        esac
        shift
    done

    command -v pacman >/dev/null 2>&1 || die "สคริปต์นี้สำหรับ Arch Linux (ไม่พบ pacman)"
    command -v mkarchiso >/dev/null 2>&1 || die "ไม่พบ mkarchiso — ติดตั้งด้วย: pacman -S archiso"
    command -v make >/dev/null 2>&1 || die "ไม่พบ make — ติดตั้งด้วย: pacman -S base-devel"

    local as_user=() as_root=() user_name
    if [ "$(id -u)" -eq 0 ]; then
        [ -n "${SUDO_USER:-}" ] && [ "$SUDO_USER" != "root" ] || \
            die "ห้ามรันเป็น root ตรง ๆ (makepkg ไม่รับ root) — รันเป็น user ปกติ หรือใช้ sudo $0"
        user_name="$SUDO_USER"
        as_user=(sudo -u "$user_name")
    else
        command -v sudo >/dev/null 2>&1 || die "ไม่พบ sudo (ขั้น --prepare/--build ต้องใช้ root)"
        user_name="$(id -un)"
        as_root=(sudo)
    fi

    local free; free="$(free_kb "$WORK_PATH")"
    [ "${free:-0}" -ge "$MIN_FREE_KB" ] || \
        die "พื้นที่ว่างไม่พอที่ $WORK_PATH ($((free / 1024)) MB, ต้องการอย่างน้อย $((MIN_FREE_KB / 1024)) MB) — ใช้ --work <dir> ชี้ไปดิสก์อื่น"

    warn "จะ build package และ ISO (ใช้เวลานานและใช้ดิสก์หลาย GB) ผู้ใช้ build: $user_name, work: $WORK_PATH"
    confirm "ดำเนินการต่อ?" || die "ยกเลิกโดยผู้ใช้"

    log "build isobuilder และ build-pkg..."
    "${as_user[@]+"${as_user[@]}"}" make -C "$PROJECT_DIR" build-pkg isobuilder

    if [ "$SKIP_PKG" -eq 1 ]; then
        warn "ข้ามการ build secarch-tools (--skip-pkg)"
    else
        log "build package secarch-tools..."
        "${as_user[@]+"${as_user[@]}"}" "$BUILD_PKG" --build secarch-tools
        "${as_user[@]+"${as_user[@]}"}" "$BUILD_PKG" --add-repo secarch-tools
    fi

    log "เตรียม archiso profile..."
    "${as_root[@]+"${as_root[@]}"}" "$ISOBUILDER" "${WORK_ARGS[@]+"${WORK_ARGS[@]}"}" --prepare
    log "เริ่ม build ISO (ใช้เวลานาน)..."
    "${as_root[@]+"${as_root[@]}"}" "$ISOBUILDER" "${WORK_ARGS[@]+"${WORK_ARGS[@]}"}" --build

    "${as_root[@]+"${as_root[@]}"}" chown -R "$user_name": "$ISO_OUT"
    ok "เสร็จ — ไฟล์ .iso อยู่ที่ $ISO_OUT"
    ls -lh "$ISO_OUT"/*.iso
}

main "$@"
