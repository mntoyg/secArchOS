# GitHub Copilot Instructions — SecArch

> ⚙️ กฎและบริบทของโปรเจกต์นี้อยู่รวมที่ **[`AGENTS.md`](AGENTS.md)** ที่เดียว
> โปรด **อ่านและทำตาม `AGENTS.md`** เป็นหลัก (coding style, build/test, git workflow, ขอบเขต/ความปลอดภัย)
> อย่าเขียนกฎซ้ำในไฟล์นี้ — แก้ที่ `AGENTS.md` ที่เดียว

สรุปกฎเหล็ก (ฉบับเต็มใน AGENTS.md):
- โปรเจกต์เพื่อการศึกษา + ทดสอบที่ได้รับอนุญาตเท่านั้น อย่า hardcode target/secret จริง
- C++17 no-comment, UI ภาษาไทย, ANSI colors, ASCII banner
- Bash: set -euo pipefail + root/pacman check + backup
- commit + push private หลังจบทุก step (repo mntoyg/secArchOS, branch main)
