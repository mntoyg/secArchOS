# GitHub Copilot Instructions — SecArch

> ⚙️ กฎและบริบทของโปรเจกต์นี้อยู่รวมที่ **[`AGENTS.md`](AGENTS.md)** ที่เดียว
> โปรด **อ่านและทำตาม `AGENTS.md`** เป็นหลัก (coding style, build/test, git workflow, ขอบเขต/ความปลอดภัย)
> อย่าเขียนกฎซ้ำในไฟล์นี้ — แก้ที่ `AGENTS.md` ที่เดียว

สรุปกฎเหล็ก (ฉบับเต็มใน AGENTS.md):
- OS ใช้งานจริง (กำลังพัฒนา) เครื่องมือ dual-use ใช้เฉพาะการทดสอบที่ได้รับอนุญาต อย่า hardcode target/secret จริง
- C++17 no-comment, UI ภาษาไทย, ANSI colors, ASCII banner
- Bash: set -euo pipefail + root/pacman check + backup
- commit + push หลังจบทุก step, repo public ห้ามมีข้อมูลส่วนตัว (repo mntoyg/secArchOS, branch main)
