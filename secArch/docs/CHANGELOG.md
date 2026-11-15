# SecArch — Changelog

บันทึกการเปลี่ยนแปลงของโปรเจกต์ SecArch
รูปแบบอิงตาม [Keep a Changelog](https://keepachangelog.com/) — โปรเจกต์ยังอยู่ก่อน 1.0 release

---

## [Unreleased]

### Added
- `make check` — syntax check ทุก `.cpp` (g++ `-fsyntax-only`), `bash -n` ทุก `.sh` และ PKGBUILD, ตรวจไฟล์ว่าง 0-byte (fail โดยค่าเริ่มต้น, `STRICT=0` เพื่อเตือนเฉยๆ)
- `configs/harden.sh` — deploy sysctl, limits, sshd drop-in (+ `--pacman` เป็นทางเลือก) พร้อม `--dry-run`, `-y`, backup `.bak.<timestamp>`,
  `sshd -t` แล้ว rollback ถ้าไม่ผ่าน, และคง `PasswordAuthentication yes` เมื่อยังไม่มี `authorized_keys`
- `configs/ssh_banner`, `configs/pacman.d/secarch.conf`, `configs/pacman.d/blackarch.conf`
- `repo/PKGBUILDs/secarch-tools/PKGBUILD` — package ที่รวมทุก binary (`/usr/bin/secarch-*`), `configs/` และ `secarch-harden`
- `iso/airootfs/` overlay (`hostname`, `motd`)
- `tools/toollist.awk` — generate `bin/.gen/toollist.inc` จาก `tools/toollist.txt`
- `LICENSE` (MIT), และเนื้อหาจริงของ `.bashrc`, `.tmux.conf`, `.vimrc`, `gtk.css`, `docs/contributing.md`, `docs/install-guide.md`, `docs/tool-guide.md`
- `--help`/`-h` ใน `seclearn`, `passcrack-trainer`, `relearn`
- (ก่อนหน้า) `malware-trainer`, `forensics-trainer`, `payloadgen`, desktop scripts (`setup-desktop.sh`, `setup-i3.sh`, `create-menu.sh`, `custom-grub.sh`),
  wrappers (`install-tools.sh`, `build-iso.sh`, `build-kernel.sh`, `build-pkg.sh`, `setup-xfce.sh`), `README.md`, `AGENTS.md` และไฟล์ pointer ของ AI

### Changed
- `isobuilder` — assemble profile ที่ `build/iso-profile` จาก archiso `releng` + overlay แทนการเขียนทั้งหมดเอง;
  รวม package list โดยไม่เขียนทับ `iso/packages.x86_64`; เพิ่ม `secarch-tools` และ repo `[secarch]` เมื่อมี `repo/secarch.db.tar.gz`;
  `--prepare` ไม่ต้องใช้ root; `--flash` ปฏิเสธ partition/ดิสก์ที่ mount อยู่ และต้องพิมพ์ path ซ้ำเพื่อยืนยัน
- `install-tools` — ดาวน์โหลด BlackArch `strap.sh` มาแสดง sha1 และถามยืนยันก่อนรัน แทน `curl | bash`
- `install-tools` และ `toolscanner` อ่านรายการ package จาก `tools/toollist.txt` ตอน build (แหล่งเดียว); `toolscanner` สแกนครบทุกรายการ
- `build-pkg` — ต้องรันเป็น user ปกติ, validate ชื่อ package, quote path, คืน exit code ตามผลจริง, หา `repo/` จากตำแหน่ง binary
- `configs/sshd_config` — `PasswordAuthentication no` และติดตั้งเป็น drop-in; ลบ directive ที่ deprecated/ไม่รองรับ
- `configs/pacman.conf` — เหลือเฉพาะ core/extra/multilib; repo เสริมย้ายไป `configs/pacman.d/`; repo `secarch` ใช้ `SigLevel = Optional TrustedOnly`
- log prefix ของ `.cpp` ทั้งหมดตรงกับ convention: `[*]` info, `[+]` ok, `[!]` warn, `[x]` error
- `tools/Relearn.cpp` → `tools/relearn.cpp`
- package ที่ไม่มีใน repo ของ Arch แล้ว: `arc-gtk-theme` → `gnome-themes-extra`, `neofetch` → `fastfetch`, `exiftool` → `perl-image-exiftool` (ใน ISO list)
- `setup-desktop.sh`/`setup-i3.sh` ข้าม dotfiles ที่ว่างแทนการเขียนทับ; `setup-desktop.sh` เรียก `thememanager --apply-all`
- `.gitattributes` บังคับ LF ให้ `sshd_config`, `mirrorlist`, `ssh_banner`, `PKGBUILD`, `*.awk`

### Fixed
- `passcheck`, `vpnmanager`, `kconfgen` compile บน Linux ไม่ผ่านใน repo (การแก้อยู่แค่ใน WSL copy)
- `configs/pacman.conf` ที่ pacman parse ไม่ได้ (ไม่มี `[options]`, สะกดผิด, path ผิด)
- `build-pkg`: `cd` ขาดช่องว่าง, ชื่อ db ผิด, สี `CYAN`/`RESET` พิมพ์ผิด, เลือกไฟล์ `.sig` แทน package
- `isobuilder`: `profiledef.sh` ว่างทำให้ข้ามขั้น prepare, `bootmodes` ชื่อเก่า, `pacman.conf` อยู่ผิดที่
- `canarytoken`: `std:getline` พิมพ์ผิด
- `create-menu.sh`: ชื่อ binary `Relearn` ผิด และขาด `malware-trainer`, `forensics-trainer`, `thememanager`

### Removed
- ไฟล์ 0-byte ที่ generate ได้หรือเป็น placeholder: `secArch/.gitignore`, `iso/profiledef.sh`, `iso/airootfs/etc/{pacman.conf,locale.conf}`, `iso/airootfs/root/*`,
  `kernel/config-secarch`, `kernel/patches/*`, `repo/secarch.db`
- `tools/categories/*.txt` (ซ้ำกับ `toollist.txt`)
- comment ทั้งหมด 90 จุดใน `thememanager`, `kconfgen`, `install-tools`, `toolscanner`

---

## สถานะ Checklist

| ส่วน | สถานะ |
|------|-------|
| C++ Security Tools (20) + Trainers (5) | ✅ build + `--help` ผ่านบน Ubuntu 24.04 และ Arch (gcc 16) |
| `make check` | ✅ ผ่านบน WSL |
| Configs + `harden.sh` | ✅ ตรวจใน container Arch (ยังไม่ทดสอบบน Arch ที่มี systemd) |
| Package repo `secarch-tools` | ✅ build, repo-add, `pacman -S` จาก repo ท้องถิ่น (ยังไม่ทดสอบ `--sign`) |
| Live ISO build | ✅ `mkarchiso` ได้ ISO 2.0 GB ใน container Arch |
| Live ISO boot | ⏳ boot ถึง XFCE autologin ใน QEMU (TCG) ใน container แล้ว ยังไม่ทดสอบ UEFI/KVM/hardware จริง |
| Desktop scripts (setup/menu/grub/i3) | ⏳ `bash -n` ผ่าน ยังไม่ทดสอบบน Arch จริง |
| Reference data | ✅ `toollist.txt` (71 รายการ) แต่ 22 รายการไม่อยู่ใน repo ทางการของ Arch |
| Docs (README/ARCHITECTURE/CHANGELOG/roadmap/hardening/install/tool/contributing) | ✅ sync กับ repo แล้ว |
| AGENTS.md + AI coordination | ✅ |
| GitHub (private) | ✅ `mntoyg/secArchOS` |
| Arch Linux ติดตั้งจริง (VM) | ❌ ยังไม่เคยรัน |

---

## Next

1. boot ISO ใน QEMU/VM และทดสอบ `desktop/*.sh`, `harden.sh` บน Arch ที่มี systemd จริง
2. สลับ kernel ใน ISO เป็น `linux-hardened` (`graphical.target` + autologin ทำแล้วใน Phase 14 step 4)
3. แก้ชื่อ package ใน `tools/toollist.txt` และตัดสินใจนโยบาย BlackArch
4. ทดสอบ `build-pkg --sign` พร้อม `secarch-keyring`; เพิ่ม CI สำหรับ `make check`
