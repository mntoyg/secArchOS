#!/usr/bin/env bash
set -euo pipefail

RED=$'\033[0;31m'; GREEN=$'\033[0;32m'; YELLOW=$'\033[1;33m'
CYAN=$'\033[0;36m'; BOLD=$'\033[1m'; RESET=$'\033[0m'

THEME_NAME="secarch"
THEME_DIR="/boot/grub/themes/$THEME_NAME"
GRUB_DEFAULT="/etc/default/grub"
GRUB_CFG="/boot/grub/grub.cfg"
MKINITCPIO="/etc/mkinitcpio.conf"
PLYMOUTH_THEME="${SECARCH_PLYMOUTH:-spinner}"
ASSUME_YES=0

log()  { printf '%s[*]%s %s\n' "$CYAN" "$RESET" "$1"; }
ok()   { printf '%s[+]%s %s\n' "$GREEN" "$RESET" "$1"; }
warn() { printf '%s[!]%s %s\n' "$YELLOW" "$RESET" "$1"; }
die()  { printf '%s[x]%s %s\n' "$RED" "$RESET" "$1" >&2; exit 1; }

banner() {
    printf '%s%s' "$CYAN" "$BOLD"
    cat <<'EOF'

  SecArch — GRUB Theme + Plymouth Splash
EOF
    printf '%s\n' "$RESET"
}

confirm() {
    [ "$ASSUME_YES" -eq 1 ] && return 0
    printf '%s[?]%s %s [y/N] ' "$YELLOW" "$RESET" "$1"
    read -r ans
    [[ "$ans" =~ ^[Yy]$ ]]
}

require_root() { [ "$(id -u)" -eq 0 ] || die "ต้องรันด้วย root: sudo $0"; }
require_arch() { command -v pacman >/dev/null 2>&1 || die "สคริปต์นี้สำหรับ Arch Linux (ไม่พบ pacman)"; }

BACKUP_SRC=""
BACKUP_FILE=""

same_file() { [ "$(sha256sum < "$1")" = "$(sha256sum < "$2")" ]; }

backup() {
    BACKUP_SRC="$1"
    BACKUP_FILE=""
    [ -f "$BACKUP_SRC" ] || return 0
    BACKUP_FILE="$BACKUP_SRC.bak.$(date +%s)"
    cp -a "$BACKUP_SRC" "$BACKUP_FILE"
}

finish_backup() {
    [ -n "$BACKUP_FILE" ] || return 0
    if same_file "$BACKUP_SRC" "$BACKUP_FILE"; then
        rm -f "$BACKUP_FILE"
    else
        log "backup: $BACKUP_SRC -> $BACKUP_FILE"
    fi
    BACKUP_FILE=""
}

install_plymouth() {
    log "ติดตั้ง plymouth..."
    pacman -S --needed --noconfirm plymouth
    ok "ติดตั้ง plymouth เสร็จ"
}

create_grub_theme() {
    log "สร้าง GRUB theme ที่ $THEME_DIR..."
    mkdir -p "$THEME_DIR"
    cat > "$THEME_DIR/theme.txt" <<'EOF'
title-text: "SecArch Linux"
title-font: "DejaVu Sans Bold 18"
title-color: "#00d7af"
message-color: "#c0c0c0"
desktop-color: "#0b0f14"
terminal-font: "DejaVu Sans Mono 12"
terminal-box: "terminal_box_*.png"

+ boot_menu {
    left = 25%
    top = 30%
    width = 50%
    height = 45%
    item_font = "DejaVu Sans 14"
    item_color = "#a8b3bd"
    selected_item_color = "#00d7af"
    item_height = 32
    item_padding = 8
    item_spacing = 4
    selected_item_pixmap_style = ""
}

+ label {
    top = 82%
    left = 0
    width = 100%
    align = "center"
    color = "#5c6773"
    font = "DejaVu Sans 11"
    text = "SecArch — security-focused Arch Linux"
}

+ progress_bar {
    id = "__timeout__"
    left = 25%
    top = 78%
    width = 50%
    height = 16
    fg_color = "#00d7af"
    bg_color = "#1c2530"
    border_color = "#2d3b49"
    text_color = "#c0c0c0"
    text = "@TIMEOUT_NOTIFICATION_LONG@"
}
EOF
    ok "สร้าง theme.txt เสร็จ (text-based, ไม่ต้องใช้ image assets)"
}

configure_grub() {
    log "ปรับ $GRUB_DEFAULT..."
    backup "$GRUB_DEFAULT"

    set_kv() {
        local key="$1" val="$2"
        if grep -qE "^#?${key}=" "$GRUB_DEFAULT"; then
            sed -i -E "s|^#?${key}=.*|${key}=${val}|" "$GRUB_DEFAULT"
        else
            printf '%s=%s\n' "$key" "$val" >> "$GRUB_DEFAULT"
        fi
    }

    set_kv "GRUB_DISTRIBUTOR" '"SecArch"'
    set_kv "GRUB_THEME" "\"$THEME_DIR/theme.txt\""
    set_kv "GRUB_TIMEOUT" "5"
    set_kv "GRUB_GFXMODE" '"1920x1080,1280x720,auto"'
    set_kv "GRUB_GFXPAYLOAD_LINUX" '"keep"'

    if grep -qE '^GRUB_CMDLINE_LINUX_DEFAULT=' "$GRUB_DEFAULT"; then
        local w
        for w in quiet splash; do
            grep -qw "$w" < <(grep -E '^GRUB_CMDLINE_LINUX_DEFAULT=' "$GRUB_DEFAULT") || \
                sed -i -E "s|^(GRUB_CMDLINE_LINUX_DEFAULT=\"[^\"]*)(\")|\1 $w\2|" "$GRUB_DEFAULT"
        done
        sed -i -E 's|^(GRUB_CMDLINE_LINUX_DEFAULT=")[[:space:]]+|\1|' "$GRUB_DEFAULT"
    else
        echo 'GRUB_CMDLINE_LINUX_DEFAULT="quiet splash"' >> "$GRUB_DEFAULT"
    fi
    finish_backup
    ok "ตั้งค่า GRUB เสร็จ"
}

configure_plymouth() {
    log "ตั้งค่า plymouth theme: $PLYMOUTH_THEME..."
    backup "$MKINITCPIO"
    if ! grep -qE '^HOOKS=' "$MKINITCPIO"; then
        warn "ไม่พบ HOOKS= ใน $MKINITCPIO — เพิ่ม hook plymouth เอง (หลัง base และ udev/systemd)"
    elif ! grep -qw plymouth < <(grep -E '^HOOKS=' "$MKINITCPIO"); then
        sed -i -E 's#^(HOOKS=\([^)]*\b(udev|systemd)\b)#\1 plymouth#' "$MKINITCPIO"
        grep -qw plymouth < <(grep -E '^HOOKS=' "$MKINITCPIO") || \
            warn "ไม่พบ udev/systemd ใน HOOKS — เพิ่ม hook plymouth เอง (หลัง base และ udev/systemd)"
    fi
    finish_backup
    if command -v plymouth-set-default-theme >/dev/null 2>&1; then
        plymouth-set-default-theme -R "$PLYMOUTH_THEME" || \
            warn "ตั้ง plymouth theme ไม่สำเร็จ (theme '$PLYMOUTH_THEME' อาจไม่มี)"
    fi
    ok "ตั้งค่า plymouth เสร็จ"
}

regenerate() {
    log "regenerate initramfs (mkinitcpio -P)..."
    mkinitcpio -P || warn "mkinitcpio มี warning (ตรวจสอบด้านบน)"
    log "regenerate GRUB config..."
    grub-mkconfig -o "$GRUB_CFG"
    ok "regenerate เสร็จ"
}

usage() {
    cat <<EOF
${BOLD}Usage:${RESET} sudo $0 [options]

  -y, --yes           ไม่ถามยืนยัน
  --plymouth <name>   plymouth theme (ค่าเริ่มต้น: $PLYMOUTH_THEME)
  -h, --help          แสดง help

ติดตั้ง GRUB theme แบบ text-based + plymouth boot splash สำหรับ SecArch
EOF
}

main() {
    while [ $# -gt 0 ]; do
        case "$1" in
            -y|--yes) ASSUME_YES=1 ;;
            --plymouth) PLYMOUTH_THEME="$2"; shift ;;
            -h|--help) usage; exit 0 ;;
            *) die "ไม่รู้จัก option: $1" ;;
        esac
        shift
    done

    banner
    require_root
    require_arch

    warn "สคริปต์นี้จะแก้ $GRUB_DEFAULT, $MKINITCPIO และ regenerate boot config"
    warn "ไฟล์ที่แก้จะถูก backup เป็น .bak.<timestamp>"
    confirm "ดำเนินการต่อ?" || die "ยกเลิกโดยผู้ใช้"

    install_plymouth
    create_grub_theme
    configure_grub
    configure_plymouth
    regenerate

    printf '\n'
    ok "ตั้งค่า GRUB + Plymouth เสร็จสมบูรณ์"
    log "reboot เพื่อดูผล: ${BOLD}systemctl reboot${RESET}"
}

main "$@"
