#!/usr/bin/env bash
set -euo pipefail

RED=$'\033[0;31m'; GREEN=$'\033[0;32m'; YELLOW=$'\033[1;33m'
CYAN=$'\033[0;36m'; BOLD=$'\033[1m'; RESET=$'\033[0m'

SCRIPT_DIR="$(cd "$(dirname "$(readlink -f "${BASH_SOURCE[0]}")")" && pwd)"
SYSCTL_DST="/etc/sysctl.d/99-secarch.conf"
LIMITS_DST="/etc/security/limits.d/99-secarch.conf"
SSH_DROPIN="/etc/ssh/sshd_config.d/00-secarch.conf"
SSH_BANNER="/etc/ssh/banner"
PACMAN_DST="/etc/pacman.conf"

ASSUME_YES=0
DRY_RUN=0
WITH_PACMAN=0
WITH_SSH=1
FAILED=0
CHANGED=0
BACKUP_PATH=""
TMP_FILES=()

cleanup() {
    if [ "${#TMP_FILES[@]}" -gt 0 ]; then rm -f "${TMP_FILES[@]}"; fi
    return 0
}
trap cleanup EXIT

banner() {
    printf '%s%s' "$CYAN" "$BOLD"
    cat <<'EOF'

   ____            _             _
  / ___|  ___  ___/ \   _ __ ___| |__
  \___ \ / _ \/ __/ _ \ | '__/ __| '_ \
   ___) |  __/ (_| ___ \| | | (__| | | |
  |____/ \___|\___/_/ \_\_|  \___|_| |_|
          System Hardening Deployer
EOF
    printf '%s\n' "$RESET"
}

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

require_root() {
    [ "$(id -u)" -eq 0 ] || die "ต้องรันด้วย root: sudo $0"
}

require_arch() {
    command -v pacman >/dev/null 2>&1 || die "สคริปต์นี้สำหรับ Arch Linux (ไม่พบ pacman)"
}

install_file() {
    local src="$1" dst="$2" mode="$3"
    CHANGED=0
    BACKUP_PATH=""
    if [ ! -s "$src" ]; then
        warn "ไม่พบไฟล์ต้นทางหรือไฟล์ว่าง: $src"
        return 1
    fi
    if [ -e "$dst" ] && [ "$(sha256sum < "$src")" = "$(sha256sum < "$dst")" ]; then
        ok "ตรงกับของเดิมแล้ว: $dst"
        return 0
    fi
    if [ "$DRY_RUN" -eq 1 ]; then
        log "[dry-run] จะติดตั้ง: $dst"
        return 0
    fi
    mkdir -p "$(dirname "$dst")"
    if [ -e "$dst" ]; then
        BACKUP_PATH="$dst.bak.$(date +%s)"
        cp -a "$dst" "$BACKUP_PATH"
        log "backup: $dst -> $BACKUP_PATH"
    fi
    install -m "$mode" "$src" "$dst"
    CHANGED=1
    ok "ติดตั้ง: $dst"
}

rollback_file() {
    local dst="$1" changed="$2" backup="$3"
    [ "$changed" -eq 1 ] || return 0
    if [ -n "$backup" ]; then
        mv -f "$backup" "$dst"
    else
        rm -f "$dst"
    fi
}

has_user_keys() {
    local f
    for f in /home/*/.ssh/authorized_keys; do
        if [ -s "$f" ]; then return 0; fi
    done
    return 1
}

deploy_sysctl() {
    log "sysctl: kernel/network hardening"
    install_file "$SCRIPT_DIR/sysctl.conf" "$SYSCTL_DST" 644 || return 1
    if [ "$DRY_RUN" -eq 1 ]; then return 0; fi
    if sysctl -p "$SYSCTL_DST" >/dev/null 2>&1; then
        ok "apply sysctl สำเร็จ"
    else
        warn "apply sysctl ไม่ครบทุกค่า (kernel อาจไม่รองรับบางค่า หรือรันใน container) — ดู: sysctl -p $SYSCTL_DST"
    fi
}

deploy_limits() {
    log "limits: resource limits"
    install_file "$SCRIPT_DIR/limits.conf" "$LIMITS_DST" 644 || return 1
    if [ "$DRY_RUN" -eq 0 ]; then log "limits จะมีผลเมื่อ login ใหม่"; fi
}

deploy_ssh() {
    log "sshd: hardening drop-in"
    if ! command -v sshd >/dev/null 2>&1; then
        warn "ไม่พบ sshd (pacman -S openssh) — ข้ามส่วน ssh"
        return 0
    fi
    if ! grep -Eq '^[[:space:]]*Include[[:space:]]+/etc/ssh/sshd_config\.d/' /etc/ssh/sshd_config 2>/dev/null; then
        warn "/etc/ssh/sshd_config ไม่มี Include sshd_config.d — ข้ามส่วน ssh เพื่อไม่ให้ config ไม่มีผล"
        return 0
    fi

    local use_src="$SCRIPT_DIR/sshd_config"
    if ! has_user_keys; then
        warn "ไม่พบ authorized_keys ของผู้ใช้ใน /home — คง PasswordAuthentication yes เพื่อกันล็อกตัวเองออก"
        warn "เพิ่ม public key ให้ผู้ใช้แล้วรันสคริปต์นี้ใหม่เพื่อปิด password login"
        local tmp; tmp="$(mktemp)"
        TMP_FILES+=("$tmp")
        sed 's/^PasswordAuthentication no$/PasswordAuthentication yes/' "$use_src" > "$tmp"
        use_src="$tmp"
    fi

    install_file "$use_src" "$SSH_DROPIN" 644 || return 1
    local drop_changed="$CHANGED" drop_backup="$BACKUP_PATH"
    install_file "$SCRIPT_DIR/ssh_banner" "$SSH_BANNER" 644 || return 1

    if [ "$DRY_RUN" -eq 1 ]; then return 0; fi

    if ! sshd -t; then
        warn "sshd -t ไม่ผ่าน — คืนค่า $SSH_DROPIN"
        rollback_file "$SSH_DROPIN" "$drop_changed" "$drop_backup"
        return 1
    fi
    ok "sshd -t ผ่าน"

    if command -v systemctl >/dev/null 2>&1 && systemctl is-active --quiet sshd.service 2>/dev/null; then
        systemctl reload sshd.service
        ok "reload sshd.service (session ที่เชื่อมต่ออยู่ไม่ถูกตัด)"
    else
        log "sshd ยังไม่ทำงาน — config จะมีผลเมื่อเริ่ม service"
    fi
}

deploy_pacman() {
    log "pacman: แทนที่ $PACMAN_DST"
    command -v pacman-conf >/dev/null 2>&1 || die "ไม่พบ pacman-conf"
    pacman-conf -c "$SCRIPT_DIR/pacman.conf" >/dev/null || die "configs/pacman.conf ไม่ผ่านการตรวจ pacman-conf"
    install_file "$SCRIPT_DIR/pacman.conf" "$PACMAN_DST" 644 || return 1
}

usage() {
    cat <<EOF
${BOLD}Usage:${RESET} sudo $0 [options]

  -y, --yes       ไม่ถามยืนยัน
  -n, --dry-run   แสดงสิ่งที่จะทำโดยไม่แก้ระบบ (ไม่ต้อง root)
  --pacman        แทนที่ /etc/pacman.conf ด้วย configs/pacman.conf (ปิดไว้เป็นค่าเริ่มต้น)
  --no-ssh        ข้ามส่วน sshd
  -h, --help      แสดง help

deploy sysctl, limits และ sshd hardening จาก configs/ ไปยังระบบ Arch Linux
ไฟล์เดิมที่ถูกแทนที่จะ backup เป็น .bak.<timestamp>
ถ้ายังไม่มี authorized_keys ของผู้ใช้ จะคง PasswordAuthentication yes ไว้ก่อน
EOF
}

main() {
    while [ $# -gt 0 ]; do
        case "$1" in
            -y|--yes) ASSUME_YES=1 ;;
            -n|--dry-run) DRY_RUN=1 ;;
            --pacman) WITH_PACMAN=1 ;;
            --no-ssh) WITH_SSH=0 ;;
            -h|--help) usage; exit 0 ;;
            *) die "ไม่รู้จัก option: $1" ;;
        esac
        shift
    done

    banner
    if [ "$DRY_RUN" -eq 0 ]; then require_root; fi
    require_arch

    if [ "$DRY_RUN" -eq 1 ]; then
        warn "โหมด dry-run: จะไม่แก้ไขระบบ"
    else
        warn "สคริปต์นี้จะแก้ config ระบบ: sysctl, limits$([ "$WITH_SSH" -eq 1 ] && printf ', sshd')$([ "$WITH_PACMAN" -eq 1 ] && printf ', pacman.conf')"
        confirm "ดำเนินการต่อ?" || die "ยกเลิกโดยผู้ใช้"
    fi

    deploy_sysctl || FAILED=1
    deploy_limits || FAILED=1
    if [ "$WITH_SSH" -eq 1 ]; then deploy_ssh || FAILED=1; fi
    if [ "$WITH_PACMAN" -eq 1 ]; then deploy_pacman || FAILED=1; fi

    printf '\n'
    if [ "$FAILED" -eq 1 ]; then
        die "hardening ไม่สมบูรณ์ — ดูข้อความ [!] ด้านบน"
    fi
    ok "hardening เสร็จสมบูรณ์"
}

main "$@"
