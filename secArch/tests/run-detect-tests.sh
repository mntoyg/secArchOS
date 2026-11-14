#!/usr/bin/env bash
set -euo pipefail

RED=$'\033[0;31m'; GREEN=$'\033[0;32m'; YELLOW=$'\033[1;33m'
CYAN=$'\033[0;36m'; BOLD=$'\033[1m'; RESET=$'\033[0m'

SCRIPT_DIR="$(cd "$(dirname "$(readlink -f "${BASH_SOURCE[0]}")")" && pwd)"
ROOT="$(cd "$SCRIPT_DIR/.." && pwd)"
DATA="$SCRIPT_DIR/data"
WORK="$(mktemp -d)"
OUT="$WORK/out.txt"
PASS=0
FAIL=0

cleanup() { rm -rf "$WORK"; }
trap cleanup EXIT

log()  { printf '%s[*]%s %s\n' "$CYAN" "$RESET" "$1"; }
ok()   { printf '%s[+]%s %s\n' "$GREEN" "$RESET" "$1"; }
warn() { printf '%s[!]%s %s\n' "$YELLOW" "$RESET" "$1"; }
die()  { printf '%s[x]%s %s\n' "$RED" "$RESET" "$1" >&2; exit 1; }

usage() {
    cat <<'EOF'
Usage: tests/run-detect-tests.sh [-h]
  สร้าง loganalyzer แล้วทดสอบ detection กับ log สังเคราะห์ใน tests/data
  LOGANALYZER=<path>   ใช้ binary ที่ build ไว้แล้วแทนการ compile ใหม่
EOF
}

case "${1:-}" in
    -h|--help) usage; exit 0 ;;
    "") ;;
    *) die "ไม่รู้จัก option: $1" ;;
esac

BIN="${LOGANALYZER:-}"
if [ -z "$BIN" ]; then
    command -v g++ >/dev/null 2>&1 || die "ไม่พบ g++"
    BIN="$WORK/loganalyzer"
    log "compile loganalyzer"
    g++ -std=c++17 -Wall -Wextra -O2 -o "$BIN" "$ROOT/tools/loganalyzer.cpp"
fi
[ -x "$BIN" ] || die "ไม่พบ binary: $BIN"

RC=0

run_case() {
    local name="$1"; shift
    local want_rc="$1"; shift
    log "case: $name"
    set +e
    "$BIN" "$@" 2>&1 | sed $'s/\033\\[[0-9;]*m//g' > "$OUT"
    RC="${PIPESTATUS[0]}"
    set -e
    if [ "$RC" -eq "$want_rc" ]; then
        ok "exit code = $want_rc"; PASS=$((PASS+1))
    else
        warn "exit code = $RC (ต้องการ $want_rc)"; FAIL=$((FAIL+1))
    fi
}

expect() {
    if grep -Eq -- "$1" "$OUT"; then
        ok "พบ: $1"; PASS=$((PASS+1))
    else
        warn "ไม่พบ: $1"; FAIL=$((FAIL+1))
    fi
}

reject() {
    if grep -Eq -- "$1" "$OUT"; then
        warn "ไม่ควรพบ: $1"; FAIL=$((FAIL+1))
    else
        ok "ไม่พบ (ถูกต้อง): $1"; PASS=$((PASS+1))
    fi
}

run_case "journald-format log, default thresholds" 2 --auth --source "$DATA/ssh_journal.log"
expect 'SSH-BRUTE-01 T1110\.001 [A-Z]+ ip=192\.0\.2\.10 failures=12 users=2 '
expect 'SSH-BRUTE-01 T1110\.001 [A-Z]+ ip=198\.51\.100\.99 failures=10 '
expect 'SSH-BRUTE-01 T1110\.001 [A-Z]+ ip=192\.0\.2\.150 failures=10 '
expect 'SSH-SPRAY-01 T1110\.003 [A-Z]+ ip=198\.51\.100\.23 failures=8 users=8 '
expect 'SSH-SUCCESS-AFTER-FAIL-01 T1078 HIGH ip=203\.0\.113\.5 failures=7 users=1 .* user=alice method=password'
reject '\[ALERT\].* ip=192\.0\.2\.77 '
reject '\[ALERT\].* ip=192\.0\.2\.88 '
reject '\[ALERT\].* ip=192\.0\.2\.250 '
expect 'Alerts: 5'

run_case "classic syslog format" 2 --auth --source "$DATA/ssh_syslog.log"
expect 'SSH-BRUTE-01 T1110\.001 [A-Z]+ ip=192\.0\.2\.10 failures=10 '
reject '\[ALERT\].* ip=192\.0\.2\.55 '

run_case "benign log produces no alert" 0 --auth --source "$DATA/ssh_benign.log"
expect 'ไม่พบ SSH brute force'
reject '\[ALERT\]'

run_case "higher threshold suppresses brute force" 2 --auth --source "$DATA/ssh_journal.log" --threshold 20
reject 'SSH-BRUTE-01'
expect 'SSH-SPRAY-01'
expect 'SSH-SUCCESS-AFTER-FAIL-01'

run_case "wider window catches slow brute force" 2 --auth --source "$DATA/ssh_journal.log" --window 3600
expect 'SSH-BRUTE-01 T1110\.001 [A-Z]+ ip=192\.0\.2\.88 '

run_case "stdin source" 2 --auth --source - < "$DATA/ssh_journal.log"
expect 'Source +: stdin'

run_case "missing file is an error" 1 --auth --source "$WORK/does-not-exist.log"
run_case "invalid threshold is an error" 1 --auth --source "$DATA/ssh_journal.log" --threshold abc

printf '\n%s[*]%s ผ่าน %s / ไม่ผ่าน %s\n' "$CYAN" "$RESET" "$PASS" "$FAIL"
[ "$FAIL" -eq 0 ] || die "detection tests ไม่ผ่าน"
ok "detection tests ผ่านทั้งหมด"
