# SecArch — Changelog

บันทึกการเปลี่ยนแปลงของโปรเจกต์ SecArch
รูปแบบอิงตาม [Keep a Changelog](https://keepachangelog.com/) — โปรเจกต์ยังอยู่ก่อน 1.0 release

---

## [Unreleased]

### Added
- `tools/malware-trainer.cpp` — Malware Research Lab (analysis trainer, synthetic samples, static/dynamic/IOC/YARA/quiz)
- `tools/forensics-trainer.cpp` — DFIR Lab (synthetic IR cases, timeline/memory/network/disk/report + lessons/quiz)
- `tools/payloadgen.cpp` — recreate payload generator (XSS/SQLi/LFI/cmdi/revshell templates)
- `desktop/setup-desktop.sh` — ติดตั้ง XFCE + LightDM + themes + dotfiles
- `desktop/setup-i3.sh` — ติดตั้ง i3 window manager + config เริ่มต้น
- `desktop/create-menu.sh` — สร้าง .desktop entries จัดหมวดหมู่ให้ทุก tool
- `desktop/custom-grub.sh` — GRUB theme + Plymouth splash
- orchestration wrappers: `tools/install-tools.sh`, `iso/build-iso.sh`, `kernel/build-kernel.sh`, `repo/build-pkg.sh`, `desktop/setup-xfce.sh`
- reference data: `tools/categories/*.txt` (7 หมวด), `tools/toollist.txt` (72 tools), `iso/packages.x86_64`
- docs: `docs/ARCHITECTURE.md`, `docs/CHANGELOG.md` (ไฟล์นี้)
- `README.md` — เอกสารโปรเจกต์หลัก
- repo config: `.gitignore`, `.gitattributes` (LF), AI-assistant ignore files, `AGENTS.md` + pointer files

### Changed
- `Makefile` — เพิ่มกลุ่ม `TRAINERS` (seclearn, passcrack-trainer, relearn, malware-trainer, forensics-trainer),
  `ALLBINS`, target `make trainers`, และรวม trainers ใน all/install/uninstall/status

### Fixed
- กู้ `payloadgen.cpp` ที่ถูกลบ (target ใน Makefile หา source ไม่เจอ → `make all` พัง)

---

## สถานะ Checklist

| ส่วน | สถานะ |
|------|-------|
| C++ Security Tools (20) | ✅ อยู่ใน Makefile, compile ได้ |
| Trainer Tools (5) | ✅ อยู่ใน Makefile (`make trainers`), build+run ผ่าน |
| Configs / Dotfiles | ✅ เขียนแล้ว |
| Desktop scripts (setup/menu/grub/i3) | ✅ เขียนแล้ว, `bash -n` ผ่าน (ยังไม่ทดสอบบน Arch จริง) |
| Reference data (categories/toollist/packages) | ✅ populate แล้ว |
| Docs (README/ARCHITECTURE/CHANGELOG/roadmap) | ✅ ครบ |
| AGENTS.md + AI coordination | ✅ ตั้งค่าแล้ว |
| GitHub (private) | ✅ push แล้ว (mntoyg/secArchOS) |
| Arch Linux ติดตั้งจริง | ❌ ยังไม่เคยรัน |
| Live ISO build | ❌ ยังไม่เคย build |

---

## Next

1. ทดสอบ desktop scripts + build tools บน Arch จริง (VM)
2. Build live ISO ด้วย `iso/build-iso.sh`
3. ปรับ `install-tools.cpp` ให้ (ตัวเลือก) อ่าน category จาก `tools/categories/*.txt` แทน hardcode
