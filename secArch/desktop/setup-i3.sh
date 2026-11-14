#!/usr/bin/env bash
set -euo pipefail

RED=$'\033[0;31m'; GREEN=$'\033[0;32m'; YELLOW=$'\033[1;33m'
CYAN=$'\033[0;36m'; BOLD=$'\033[1m'; RESET=$'\033[0m'

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
DOTFILES_DIR="$SCRIPT_DIR/dotfiles"
ASSUME_YES=0

log()  { printf '%s[*]%s %s\n' "$CYAN" "$RESET" "$1"; }
ok()   { printf '%s[+]%s %s\n' "$GREEN" "$RESET" "$1"; }
warn() { printf '%s[!]%s %s\n' "$YELLOW" "$RESET" "$1"; }
die()  { printf '%s[x]%s %s\n' "$RED" "$RESET" "$1" >&2; exit 1; }

banner() {
    printf '%s%s' "$CYAN" "$BOLD"
    cat <<'EOF'

  SecArch — i3 Window Manager Setup
EOF
    printf '%s\n' "$RESET"
}

confirm() {
    [ "$ASSUME_YES" -eq 1 ] && return 0
    printf '%s[?]%s %s [y/N] ' "$YELLOW" "$RESET" "$1"; read -r a; [[ "$a" =~ ^[Yy]$ ]]
}

require_root() { [ "$(id -u)" -eq 0 ] || die "ต้องรันด้วย root: sudo $0"; }
require_arch() { command -v pacman >/dev/null 2>&1 || die "สคริปต์นี้สำหรับ Arch Linux"; }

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
    i3-wm i3status i3lock
    dmenu rofi
    picom feh
    xfce4-terminal
    lightdm lightdm-gtk-greeter
    networkmanager network-manager-applet
    ttf-dejavu ttf-jetbrains-mono
    scrot dunst
)

install_packages() {
    log "อัปเดตระบบและติดตั้ง i3 stack (${#PKGS[@]} packages)..."
    pacman -Syu --needed --noconfirm "${PKGS[@]}"
    ok "ติดตั้ง packages เสร็จ"
}

enable_services() {
    log "เปิด services..."; systemctl enable lightdm.service; systemctl enable NetworkManager.service
    ok "เปิด lightdm + NetworkManager"
}

write_i3_config() {
    log "เขียน i3 config เริ่มต้น..."
    local tmp home
    tmp="$(mktemp)"
    cat > "$tmp" <<'I3'
set $mod Mod4
font pango:JetBrains Mono 10
floating_modifier $mod

bindsym $mod+Return exec xfce4-terminal
bindsym $mod+d exec rofi -show run
bindsym $mod+Shift+q kill
bindsym $mod+Shift+e exec i3-msg exit
bindsym $mod+Shift+c reload
bindsym $mod+Shift+r restart

bindsym $mod+h focus left
bindsym $mod+j focus down
bindsym $mod+k focus up
bindsym $mod+l focus right

bindsym $mod+1 workspace number 1
bindsym $mod+2 workspace number 2
bindsym $mod+3 workspace number 3
bindsym $mod+4 workspace number 4

bindsym $mod+Shift+1 move container to workspace number 1
bindsym $mod+Shift+2 move container to workspace number 2

bar {
    status_command i3status
    colors {
        background #0b0f14
        statusline #00d7af
    }
}

exec --no-startup-id picom -b
exec --no-startup-id nm-applet
exec --no-startup-id dunst
I3
    for home in /etc/skel /root; do
        install_file "$tmp" "$home/.config/i3/config"
    done
    rm -f "$tmp"
    ok "เขียน i3 config เสร็จ (ถ้ามีการเปลี่ยนแปลง ของเดิม backup แล้ว)"
}

deploy_dotfiles() {
    [ -d "$DOTFILES_DIR" ] || { warn "ไม่พบ dotfiles — ข้าม"; return 0; }
    log "ติดตั้ง shell dotfiles..."
    local home df
    for home in /etc/skel /root; do
        for df in "$DOTFILES_DIR"/.[!.]*; do
            { [ -f "$df" ] && [ -s "$df" ]; } || continue
            install_file "$df" "$home/$(basename "$df")"
        done
    done
    ok "ติดตั้ง dotfiles เสร็จ"
}

usage() {
    cat <<EOF
${BOLD}Usage:${RESET} sudo $0 [-y|--yes] [-h|--help]
ติดตั้ง i3 window manager + LightDM + i3 config เริ่มต้น บน Arch Linux
EOF
}

main() {
    while [ $# -gt 0 ]; do
        case "$1" in
            -y|--yes) ASSUME_YES=1 ;;
            -h|--help) usage; exit 0 ;;
            *) die "ไม่รู้จัก option: $1" ;;
        esac; shift
    done

    banner; require_root; require_arch
    warn "จะอัปเดตทั้งระบบ (pacman -Syu) ติดตั้ง packages และแก้ system services บนเครื่องนี้"
    confirm "ดำเนินการต่อ?" || die "ยกเลิกโดยผู้ใช้"

    install_packages
    enable_services
    write_i3_config
    deploy_dotfiles

    printf '\n'; ok "ตั้งค่า i3 เสร็จ — reboot แล้วเลือก session i3 ที่ LightDM"
    log "ปุ่มลัด: Mod(Super)+Enter=terminal, Mod+d=rofi, Mod+Shift+q=close"
}

main "$@"
