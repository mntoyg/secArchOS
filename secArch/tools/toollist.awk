{ sub(/\r$/, "") }
/^[a-z0-9_]+:[A-Za-z0-9@._+-]+$/ {
    split($0, f, ":")
    printf "{\"%s\", \"%s\"},\n", f[1], f[2]
    next
}
!/^[[:space:]]*(#|$)/ {
    printf "tools/toollist.txt:%d: รูปแบบไม่ถูกต้อง: %s\n", NR, $0 > "/dev/stderr"
    bad = 1
}
END { exit bad }
