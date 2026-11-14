#!/usr/bin/env bash
set -euo pipefail

RED=$'\033[0;31m'; GREEN=$'\033[0;32m'; YELLOW=$'\033[1;33m'
CYAN=$'\033[0;36m'; BOLD=$'\033[1m'; RESET=$'\033[0m'

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_DIR="$(cd "$SCRIPT_DIR/.." && pwd)"

BIN_DIR="${SECARCH_BIN:-$PROJECT_DIR/bin}"
TERMINAL="${SECARCH_TERM:-xfce4-terminal}"
SCOPE="system"

log()  { printf '%s[*]%s %s\n' "$CYAN" "$RESET" "$1"; }
ok()   { printf '%s[+]%s %s\n' "$GREEN" "$RESET" "$1"; }
warn() { printf '%s[!]%s %s\n' "$YELLOW" "$RESET" "$1"; }
die()  { printf '%s[x]%s %s\n' "$RED" "$RESET" "$1" >&2; exit 1; }

banner() {
    printf '%s%s' "$CYAN" "$BOLD"
    cat <<'EOF'

  SecArch — Application Menu Generator
  สร้าง .desktop entries สำหรับ tools ทั้งหมด
EOF
    printf '%s\n' "$RESET"
}

TOOLS=(
    "netscanner|Network Scanner|Recon|สแกนเครือข่ายแบบ TUI"
    "wifidetect|WiFi Detect|Recon|ตรวจจับ wireless networks"
    "ssltls|SSL/TLS Inspector|Recon|ตรวจสอบ SSL/TLS certificate"
    "osinttimeline|OSINT Timeline|Recon|สร้าง OSINT timeline"
    "exploitsugg|Exploit Suggester|Exploitation|แนะนำ exploit จากผลสแกน"
    "payloadgen|Payload Generator|Exploitation|สร้าง payload สำหรับทดสอบ"
    "hashcracker|Hash Cracker|Password|crack hash (wrapper)"
    "passcheck|Password Checker|Password|ตรวจความแข็งแรงรหัสผ่าน"
    "loganalyzer|Log Analyzer|Forensics|วิเคราะห์ log ระบบ"
    "persistwatch|Persistence Watch|Forensics|ตรวจ persistence (cron, systemd, shell rc)"
    "bindiff|Binary Diff|Forensics|เปรียบเทียบไฟล์ binary"
    "canarytoken|Canary Token|Forensics|สร้าง canary token"
    "antiforensics|Anti-Forensics|Forensics|เครื่องมือ anti-forensics"
    "dnsexfil|DNS Exfil Detect|Forensics|ตรวจจับ DNS exfiltration"
    "vpnmanager|VPN Manager|System|จัดการการเชื่อมต่อ VPN"
    "toolscanner|Tool Scanner|System|สแกนสถานะการติดตั้ง tools"
    "install-tools|Install Tools|System|ติดตั้ง security tools ตามหมวด"
    "seclearn|Security Learn|Learning|เรียนรู้ exploit framework"
    "passcrack-trainer|Password Crack Trainer|Learning|เรียน hashing/salting/rainbow"
    "relearn|Reverse Eng Trainer|Learning|เรียน reverse engineering"
    "malware-trainer|Malware Research Lab|Learning|เรียนวิเคราะห์มัลแวร์ (sample สังเคราะห์)"
    "forensics-trainer|DFIR Lab|Learning|เรียน digital forensics และ incident response"
    "thememanager|Theme Manager|System|จัดการ theme ของ desktop"
)

declare -A CAT_STDCAT=(
    [Recon]="Network;Security"
    [Exploitation]="Security;System"
    [Password]="Security;System"
    [Forensics]="Security;System"
    [System]="System;Settings"
    [Learning]="Education;Security"
)

resolve_dirs() {
    if [ "$SCOPE" = "user" ]; then
        APP_DIR="$HOME/.local/share/applications"
        DIR_DIR="$HOME/.local/share/desktop-directories"
        MENU_DIR="$HOME/.config/menus/applications-merged"
    else
        [ "$(id -u)" -eq 0 ] || die "system scope ต้องใช้ root (หรือใช้ --user)"
        APP_DIR="/usr/share/applications"
        DIR_DIR="/usr/share/desktop-directories"
        MENU_DIR="/etc/xdg/menus/applications-merged"
    fi
    mkdir -p "$APP_DIR" "$DIR_DIR" "$MENU_DIR"
}

write_desktop_entry() {
    local bin="$1" name="$2" cat="$3" comment="$4"
    local exec_path="$BIN_DIR/$bin"
    local stdcat="${CAT_STDCAT[$cat]:-System}"
    local file="$APP_DIR/secarch-$bin.desktop"

    if [ ! -x "$exec_path" ]; then
        warn "ยังไม่ได้ build: $bin (ข้าม — รัน make $bin ก่อน)"
        return 1
    fi

    cat > "$file" <<EOF
[Desktop Entry]
Version=1.0
Type=Application
Name=$name
GenericName=SecArch $cat
Comment=$comment
Exec=$TERMINAL --title="$name" --hold -e "$exec_path"
Terminal=false
Icon=utilities-terminal
Categories=$stdcat;X-SecArch-$cat;
Keywords=secarch;security;$cat;
EOF
    return 0
}

write_directory_files() {
    for cat in Recon Exploitation Password Forensics System Learning; do
        cat > "$DIR_DIR/secarch-$cat.directory" <<EOF
[Desktop Entry]
Version=1.0
Type=Directory
Name=SecArch $cat
Icon=applications-system
EOF
    done
}

write_menu_file() {
    local menu_file="$MENU_DIR/secarch.menu"
    {
        echo '<!DOCTYPE Menu PUBLIC "-//freedesktop//DTD Menu 1.0//EN" "http://www.freedesktop.org/standards/menu-spec/menu-1.0.dtd">'
        echo '<Menu>'
        echo '  <Name>Applications</Name>'
        echo '  <Menu>'
        echo '    <Name>SecArch</Name>'
        echo '    <Directory>secarch.directory</Directory>'
        for cat in Recon Exploitation Password Forensics System Learning; do
            echo "    <Menu>"
            echo "      <Name>SecArch $cat</Name>"
            echo "      <Directory>secarch-$cat.directory</Directory>"
            echo "      <Include><And><Category>X-SecArch-$cat</Category></And></Include>"
            echo "    </Menu>"
        done
        echo '  </Menu>'
        echo '</Menu>'
    } > "$menu_file"

    cat > "$DIR_DIR/secarch.directory" <<EOF
[Desktop Entry]
Version=1.0
Type=Directory
Name=SecArch
Icon=security-high
EOF
}

refresh_cache() {
    command -v update-desktop-database >/dev/null 2>&1 && \
        update-desktop-database "$APP_DIR" 2>/dev/null || true
}

usage() {
    cat <<EOF
${BOLD}Usage:${RESET} $0 [options]

  --user        ติดตั้งเมนูเฉพาะ user ปัจจุบัน (ไม่ต้อง root)
  --system      ติดตั้งทั้งระบบ (ค่าเริ่มต้น, ต้อง root)
  --bin <dir>   ระบุ path ของ binaries (ค่าเริ่มต้น: $BIN_DIR)
  --term <name> terminal emulator (ค่าเริ่มต้น: $TERMINAL)
  -h, --help    แสดง help

สร้าง .desktop entries จัดหมวดหมู่ให้ tools ทั้งหมดในเมนูแอปพลิเคชัน
EOF
}

main() {
    while [ $# -gt 0 ]; do
        case "$1" in
            --user)   SCOPE="user" ;;
            --system) SCOPE="system" ;;
            --bin)    BIN_DIR="$2"; shift ;;
            --term)   TERMINAL="$2"; shift ;;
            -h|--help) usage; exit 0 ;;
            *) die "ไม่รู้จัก option: $1" ;;
        esac
        shift
    done

    banner
    [ -d "$BIN_DIR" ] || warn "ไม่พบ bin dir: $BIN_DIR (รัน make ก่อน)"
    resolve_dirs

    log "สร้างเมนูจาก binaries ใน: $BIN_DIR"
    local created=0 skipped=0
    for entry in "${TOOLS[@]}"; do
        IFS='|' read -r bin name cat comment <<< "$entry"
        if write_desktop_entry "$bin" "$name" "$cat" "$comment"; then
            created=$((created+1))
        else
            skipped=$((skipped+1))
        fi
    done

    write_directory_files
    write_menu_file
    refresh_cache

    printf '\n'
    ok "สร้างเมนูเสร็จ: $created รายการ (ข้าม $skipped ที่ยังไม่ได้ build)"
    log ".desktop อยู่ที่: $APP_DIR/secarch-*.desktop"
    log "ขั้นต่อไป: รัน ${BOLD}custom-grub.sh${RESET} แล้ว reboot"
}

main "$@"
