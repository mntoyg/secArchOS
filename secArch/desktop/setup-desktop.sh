#!/usr/bin/env bash
set -euo pipefail

RED=$'\033[0;31m'; GREEN=$'\033[0;32m'; YELLOW=$'\033[1;33m'
CYAN=$'\033[0;36m'; BOLD=$'\033[1m'; RESET=$'\033[0m'

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
DOTFILES_DIR="$SCRIPT_DIR/dotfiles"
ASSUME_YES=0

banner() {
    printf '%s%s' "$CYAN" "$BOLD"
    cat <<'EOF'

   ____            _             _
  / ___|  ___  ___/ \   _ __ ___| |__
  \___ \ / _ \/ __/ _ \ | '__/ __| '_ \
   ___) |  __/ (_| ___ \| | | (__| | | |
  |____/ \___|\___/_/ \_\_|  \___|_| |_|
        Desktop Environment Setup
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

same_file() { [ "$(sha256sum < "$1")" = "$(sha256sum < "$2")" ]; }

install_file() {
    local src="$1" dst="$2"
    if [ -e "$dst" ]; then
        same_file "$src" "$dst" && return 0
        cp -a "$dst" "$dst.bak.$(date +%s)"
    fi
    install -Dm644 "$src" "$dst"
}

PKGS=(
    xorg-server xorg-xinit
    xfce4 xfce4-goodies
    lightdm lightdm-gtk-greeter lightdm-gtk-greeter-settings
    xfce4-terminal
    network-manager-applet networkmanager
    gnome-themes-extra papirus-icon-theme
    ttf-dejavu ttf-jetbrains-mono noto-fonts noto-fonts-emoji
    xdg-user-dirs
)

install_packages() {
    log "อัปเดตระบบและติดตั้ง XFCE + LightDM + themes (${#PKGS[@]} packages)..."
    pacman -Syu --needed --noconfirm "${PKGS[@]}"
    ok "ติดตั้ง packages เสร็จ"
}

enable_services() {
    log "เปิดใช้งาน services..."
    systemctl enable lightdm.service
    systemctl enable NetworkManager.service
    ok "เปิด lightdm + NetworkManager (เริ่มตอน boot)"
}

deploy_dotfiles() {
    [ -d "$DOTFILES_DIR" ] || { warn "ไม่พบ dotfiles ที่ $DOTFILES_DIR — ข้าม"; return 0; }
    log "ติดตั้ง dotfiles ไปยัง /etc/skel และ /root..."
    local home df base
    for home in /etc/skel /root; do
        for df in "$DOTFILES_DIR"/.[!.]* "$DOTFILES_DIR"/*; do
            { [ -f "$df" ] && [ -s "$df" ]; } || continue
            base="$(basename "$df")"
            if [ "$base" = "gtk.css" ]; then
                install_file "$df" "$home/.config/gtk-3.0/gtk.css"
            else
                install_file "$df" "$home/$base"
            fi
        done
    done
    ok "ติดตั้ง dotfiles เสร็จ (ไฟล์ที่เปลี่ยน backup เป็น .bak.<timestamp>, ไฟล์ที่เหมือนเดิมข้าม)"
}

apply_theme() {
    local tm="$SCRIPT_DIR/../bin/thememanager"
    if [ -x "$tm" ]; then
        log "ตั้งค่า theme ด้วย thememanager..."
        "$tm" --apply-all || warn "thememanager --apply-all ไม่สำเร็จ (ข้ามได้)"
    else
        warn "ยังไม่ได้ build thememanager (make thememanager) — ข้ามการตั้ง theme อัตโนมัติ"
    fi
}

usage() {
    cat <<EOF
${BOLD}Usage:${RESET} sudo $0 [options]

  -y, --yes     ไม่ถามยืนยัน (ตอบ yes อัตโนมัติ)
  -h, --help    แสดง help

ติดตั้ง XFCE desktop + LightDM display manager + themes + dotfiles บน Arch Linux
EOF
}

main() {
    while [ $# -gt 0 ]; do
        case "$1" in
            -y|--yes) ASSUME_YES=1 ;;
            -h|--help) usage; exit 0 ;;
            *) die "ไม่รู้จัก option: $1" ;;
        esac
        shift
    done

    banner
    require_root
    require_arch

    warn "สคริปต์นี้จะอัปเดตทั้งระบบ (pacman -Syu) ติดตั้ง packages และแก้ system services บนเครื่องนี้"
    confirm "ดำเนินการต่อ?" || die "ยกเลิกโดยผู้ใช้"

    install_packages
    enable_services
    deploy_dotfiles
    apply_theme

    printf '\n'
    ok "ตั้งค่า desktop เสร็จสมบูรณ์"
    log "ขั้นต่อไป: รัน ${BOLD}create-menu.sh${RESET} เพื่อสร้างเมนู tools แล้ว reboot"
}

main "$@"
