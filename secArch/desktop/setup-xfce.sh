#!/usr/bin/env bash
set -euo pipefail
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
YELLOW=$'\033[1;33m'; RESET=$'\033[0m'
printf '%s[i]%s XFCE + LightDM setup อยู่ใน setup-desktop.sh — ส่งต่อให้...\n' "$YELLOW" "$RESET"
exec "$SCRIPT_DIR/setup-desktop.sh" "$@"
