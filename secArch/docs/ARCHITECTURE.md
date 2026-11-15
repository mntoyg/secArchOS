# SecArch — Architecture

เอกสารสถาปัตยกรรมของโปรเจกต์ SecArch: โครงสร้าง, หลักการออกแบบ, การไหลของข้อมูล และสถานะการตรวจสอบจริง

---

## 1. ภาพรวม

SecArch เป็น security-focused Linux distribution บน **Arch Linux** (rolling release)
ประกอบด้วย 3 ชั้นหลัก:

```
┌─────────────────────────────────────────────────────────┐
│  Layer 3 — Distribution   (ISO, package repo, desktop)   │
├─────────────────────────────────────────────────────────┤
│  Layer 2 — Tools          (C++17 security & trainer CLI) │
├─────────────────────────────────────────────────────────┤
│  Layer 1 — Base / Configs (Arch + hardening configs)     │
└─────────────────────────────────────────────────────────┘
```

- **Layer 1** — ระบบฐาน Arch + config สำหรับ hardening (`configs/`) และ dotfiles (`desktop/dotfiles/`)
- **Layer 2** — เครื่องมือ C++17 (`tools/`) แบ่งเป็น *security tools* กับ *learning trainers*
- **Layer 3** — ส่วนประกอบระดับ distro: ISO builder, package repo, desktop deployment

---

## 2. โครงสร้างโฟลเดอร์

```
secArch/
├── Makefile              build ทุก C++ tool + trainer → ./bin/, make check
├── LICENSE               MIT
├── tools/                security tools + trainers (.cpp)
│   ├── toollist.txt      รายชื่อ package แยกตาม category (แหล่งความจริงเดียว)
│   ├── toollist.awk      แปลง toollist.txt เป็น bin/.gen/toollist.inc ตอน build
│   └── install-tools.sh  wrapper ของ install-tools
├── configs/              hardening configs และตัว deploy
│   ├── harden.sh         deploy sysctl / limits / sshd (/ pacman) เข้าระบบ
│   ├── sysctl.conf  limits.conf  sshd_config  ssh_banner  pacman.conf  mirrorlist
│   └── pacman.d/         repo เสริม: secarch.conf, blackarch.conf
├── detections/           rule แบบพกพา (sigma/) — ดู AGENTS.md หัวข้อ Detection engineering
├── tests/                run-detect-tests.sh + data/ (log สังเคราะห์)
├── desktop/
│   ├── dotfiles/         .zshrc .bashrc .vimrc .tmux.conf gtk.css
│   ├── setup-desktop.sh  ติดตั้ง XFCE + LightDM + themes (setup-xfce.sh ส่งต่อมาที่นี่)
│   ├── setup-i3.sh       ติดตั้ง i3 window manager
│   ├── create-menu.sh    สร้าง .desktop entries จัดหมวดหมู่
│   ├── custom-grub.sh    GRUB theme + Plymouth splash
│   └── thememanager.cpp  จัดการ theme
├── iso/
│   ├── isobuilder.cpp    assemble archiso profile + เรียก mkarchiso
│   ├── build-iso.sh      `make iso`: build-pkg (user) → isobuilder --prepare/--build (root)
│   ├── packages.x86_64   รายการ package เสริมของ SecArch (รวมกับ releng ตอน prepare)
│   └── airootfs/         overlay ที่ทับลง rootfs ของ live ISO (hostname, motd)
├── kernel/
│   ├── kconfgen.cpp      generate/แสดง/เทียบ hardened kernel config (เพื่อการศึกษา)
│   └── build-kernel.sh   wrapper รอบ kconfgen
├── repo/
│   ├── build-pkg.cpp     build package, sign, เพิ่มเข้า repo database
│   ├── build-pkg.sh      wrapper
│   └── PKGBUILDs/        PKGBUILD ต่อ package (ปัจจุบัน: secarch-tools)
└── docs/                 ARCHITECTURE / CHANGELOG / roadmap / hardening / install-guide / tool-guide / contributing
```

ไฟล์ที่ **generate** และไม่ถูก track: `bin/`, `build/` (iso profile + output), `repo/*.pkg.tar*`, `repo/*.db*`, `repo/*.files*`

---

## 3. หลักการออกแบบ (Design Principles)

1. **C++17 เป็นแกน** — เครื่องมือหลักเขียนด้วย C++17 ล้วน Bash เป็นตัว orchestrate และทำงานระดับระบบ
2. **Educational + authorized-use เท่านั้น** — เครื่องมือ dual-use ทุกตัวมีคำเตือน trainer ใช้ข้อมูลสังเคราะห์ล้วน
3. **แยก tools เป็น 2 กลุ่ม** — *Security tools* (netscanner, exploitsugg, ...) กับ *Trainers* (seclearn, malware-trainer, ...)
4. **Self-contained binaries** — แต่ละ tool เป็นไฟล์เดียว compile เป็น 1 binary ไม่ต้องอ่านไฟล์ข้อมูลตอนรัน
   (รายการ package ถูกฝังตอน build ผ่าน `toollist.inc`)
5. **แหล่งความจริงเดียวต่อข้อมูล** — รายการ package อยู่ที่ `tools/toollist.txt`, กฎของ AI อยู่ที่ `AGENTS.md`,
   รายการ package ของ ISO อยู่ที่ `iso/packages.x86_64` (ไม่ถูกเขียนทับ)
6. **UI ภาษาไทย** — ข้อความผู้ใช้เป็นไทย, technical term เป็นอังกฤษ, prefix `[*] [+] [!] [x]`
7. **No-comment code style** — บังคับโดยการตรวจ (ปัจจุบัน 0 comment ใน `.cpp`)
8. **ปลอดภัยตอน deploy** — script ที่แก้ระบบมี root + pacman check, ถามยืนยัน (`-y`), backup `.bak.<timestamp>`

---

## 4. Build System

```
make              → build 21 tools + 5 trainers → ./bin/
make test-detect  → ทดสอบ detection (loganalyzer, persistwatch) กับข้อมูลสังเคราะห์ใน tests/
make <tool>       → build เฉพาะตัว
make trainers     → build เฉพาะ trainer
make check        → syntax check .cpp (g++ -fsyntax-only), bash -n + shellcheck ทุก .sh/PKGBUILD, ตรวจไฟล์ว่าง 0-byte
make status       → ดูว่า binary ไหน build แล้ว
make install      → คัดลอกไป /usr/local/bin/secarch-<tool>
make clean        → ลบ ./bin/
```

- คอมไพเลอร์: `g++ -std=c++17 -Wall -Wextra -O2`
- `make check` fail เมื่อพบไฟล์ว่าง (`STRICT=0` เพื่อให้เตือนเฉยๆ) และ fail เมื่อ shellcheck พบ warning (`REQUIRE_SHELLCHECK=1` ให้ fail ถ้าไม่มี shellcheck)
- CI: `.github/workflows/ci.yml` รันบน push ไป `main` และ pull request — job `ubuntu` (check, build, `--help`, test-detect) และ job `arch` (check, build, build/ติดตั้ง package `secarch-tools` แบบ non-root)
- `bin/.gen/toollist.inc` ถูกสร้างจาก `tools/toollist.txt` และ build ล้มถ้ามีบรรทัดผิดรูปแบบ
- `make BINDIR=<dir>` ย้ายตำแหน่ง output (PKGBUILD ใช้ตัวนี้)
- tools ใช้ POSIX API — target คือ Linux/WSL (บน Windows ใช้ g++ ได้เฉพาะ syntax check)

---

## 5. การไหลของข้อมูล (Data Flow)

### 5.1 รายการ package ของ security tools
```
tools/toollist.txt ──(toollist.awk)──► bin/.gen/toollist.inc ──► install-tools, toolscanner
```
`install-tools` ติดตั้งด้วย pacman (fallback `yay`) และเพิ่ม BlackArch ผ่าน `strap.sh` ที่ดาวน์โหลดมาตรวจ sha1 และถามยืนยันก่อนรัน

### 5.2 Package repository
```
repo/PKGBUILDs/<pkg>/PKGBUILD ──(build-pkg --build)──► <pkg>.pkg.tar.zst
build-pkg --add-repo ──► repo/secarch.db.tar.gz  (repo-add)
```
`secarch-tools` ติดตั้งทุก binary เป็น `/usr/bin/secarch-<tool>`, `configs/` ไปที่ `/usr/share/secarch/configs/`
และลิงก์ `/usr/bin/secarch-harden` `build-pkg` ต้องรันเป็น user ปกติ (makepkg ไม่รับ root)

### 5.3 สร้าง ISO
```
archiso releng ─┐
iso/packages.x86_64 (รวม, ไม่ซ้ำ) ─┼─ isobuilder --prepare ─► build/iso-profile ─ isobuilder --build (mkarchiso) ─► build/iso-out/*.iso
iso/airootfs/ + dotfiles ──────────┤
repo/secarch.db.tar.gz (ถ้ามี) ────┘  → เพิ่ม [secarch] repo และ package secarch-tools
```
คำสั่งเดียว: `make iso` (build package แบบ user ปกติ แล้ว prepare/build ด้วย sudo) work dir ตั้งด้วย `--work`/`SECARCH_WORK`
`[secarch]` ใน `pacman.conf` ของ profile ใช้ตอน build เท่านั้น ไม่ถูกคัดลอกเข้า live system
profile ของ releng เป็นฐาน (boot config, bootmodes) แก้เฉพาะชื่อ/label/publisher `--flash` รับเฉพาะดิสก์ทั้งก้อนที่ไม่ได้ mount

### 5.4 Hardening
```
configs/harden.sh ──► /etc/sysctl.d/99-secarch.conf
                  ├─► /etc/security/limits.d/99-secarch.conf
                  ├─► /etc/ssh/sshd_config.d/00-secarch.conf + /etc/ssh/banner  (sshd -t แล้ว rollback ถ้าไม่ผ่าน)
                  └─► /etc/pacman.conf  (เฉพาะ --pacman)
```
ถ้ายังไม่มี `authorized_keys` ของผู้ใช้ใน `/home` จะคง `PasswordAuthentication yes` เพื่อกันล็อกตัวเองออก

### 5.5 Kernel
**ทิศทางที่ตกลง:** ไม่ดูแล custom kernel/patches เอง ใช้ package `linux-hardened` ของ Arch ร่วมกับ sysctl ข้างบน
`kconfgen` คงไว้เป็น tool เพื่อการศึกษา (generate/เทียบ config) ไม่ใช่ส่วนของ pipeline
**สถานะจริง:** ISO ที่ build ได้ตอนนี้ยังใช้ `linux` ของ releng ยังไม่ได้สลับเป็น `linux-hardened`

### 5.6 Desktop deployment (ลำดับแนะนำ)
```
setup-desktop.sh  (หรือ setup-i3.sh)  ──►  create-menu.sh  ──►  custom-grub.sh  ──►  reboot
```
Live ISO boot เข้า XFCE ด้วย LightDM autologin เป็นผู้ใช้ `secarch` (ไม่มี password, `sudo` แบบ NOPASSWD เฉพาะ live) โดย `iso/services.txt` เปิด `NetworkManager` + `lightdm`
และถอด `systemd-networkd`, `iwd`, `sshd` ของ releng ออก (เก็บ `systemd-resolved` ไว้ให้ NetworkManager) ไม่รวม `plymouth` ใน ISO (ไม่ได้ตั้งค่าไว้ และพบว่าทำให้ boot ค้างในการทดสอบ — `custom-grub.sh` ติดตั้งเองบนระบบที่ติดตั้งจริง)

---

## 6. สถานะการตรวจสอบ (Verification)

| ส่วน | ตรวจแล้วที่ไหน | ยังไม่ได้ตรวจ |
|------|---------------|---------------|
| 25 binaries | `make` + `--help` ทุกตัวบน Ubuntu 24.04 (g++ 13) และ container Arch (gcc 16) | การทำงานเต็มของ tools ที่ต้องใช้ root/hardware |
| `make check` | WSL Ubuntu 24.04 | — |
| `pacman.conf`, `sshd_config` | `pacman-conf`, `sshd -t` ใน container Arch | บน Arch ที่มี systemd จริง |
| `harden.sh` | container Arch: dry-run, มี/ไม่มี key, รันซ้ำ, rollback, `--pacman` | `systemctl reload`, `sysctl -p` จริง |
| `build-pkg` + PKGBUILD | container Arch: build, repo-add, `pacman -S` จาก repo ท้องถิ่น | `--sign` (ต้องมี GPG key) |
| `isobuilder` | container Arch (privileged): `mkarchiso` ได้ ISO 2.0 GB ที่มี secarch-tools | `--flash` กับ USB จริง |
| live ISO boot | container Arch + QEMU (TCG, ไม่มี KVM): ถึง XFCE autologin, NetworkManager ได้ IP (user-mode net), `lightdm` ขึ้นภายใน ~4 นาที | UEFI boot, KVM/hardware จริง (GPU, Wi-Fi), ทดสอบซ้ำหลายรอบ (หลังถอด plymouth รันสำเร็จ 1 รอบ) |
| `desktop/*.sh` | `bash -n` | รันจริงบน Arch |
| รายการ `toollist.txt` | — | 22 จาก 71 package ไม่อยู่ใน repo ทางการของ Arch (พึ่ง BlackArch) และบางชื่อไม่ใช่ package จริง |

---

## 7. Multi-AI Coordination

โปรเจกต์ใช้ **`AGENTS.md`** (repo root) เป็นแหล่งกฎกลางเดียวสำหรับ AI assistant ทุกตัว
โดยมี pointer files (`CLAUDE.md`, `.cursorrules`, `CONVENTIONS.md`, `.github/copilot-instructions.md`)
ชี้กลับมา — แก้กฎที่ `AGENTS.md` ที่เดียว ดูรายละเอียดใน [`../../AGENTS.md`](../../AGENTS.md)
