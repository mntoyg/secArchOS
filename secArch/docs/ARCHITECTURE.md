# SecArch — Architecture

เอกสารสถาปัตยกรรมของโปรเจกต์ SecArch: โครงสร้าง, หลักการออกแบบ, และการไหลของข้อมูล

---

## 1. ภาพรวม

SecArch เป็น security-focused Linux distribution บน **Arch Linux** (rolling release)
ประกอบด้วย 3 ชั้นหลัก:

```
┌─────────────────────────────────────────────────────────┐
│  Layer 3 — Distribution   (ISO, kernel, repo, desktop)   │
├─────────────────────────────────────────────────────────┤
│  Layer 2 — Tools          (C++17 security & trainer CLI) │
├─────────────────────────────────────────────────────────┤
│  Layer 1 — Base / Configs (Arch + hardening configs)     │
└─────────────────────────────────────────────────────────┘
```

- **Layer 1** — ระบบฐาน Arch + config สำหรับ hardening (`configs/`) และ dotfiles (`desktop/dotfiles/`)
- **Layer 2** — เครื่องมือ C++17 (tools/) แบ่งเป็น *security tools* กับ *learning trainers*
- **Layer 3** — ส่วนประกอบระดับ distro: ISO builder, kernel config, package repo, desktop deployment

---

## 2. โครงสร้างโฟลเดอร์

```
secArch/
├── Makefile              build ทุก C++ tool + trainer → ./bin/
├── tools/                security tools + trainers (.cpp)
│   ├── categories/       รายชื่อ package แยกตาม category (ข้อมูลอ้างอิง)
│   └── toollist.txt      master list (มิเรอร์ TOOL_CATEGORIES ใน install-tools.cpp)
├── configs/              hardening configs: pacman/sysctl/sshd/limits/mirrorlist
├── desktop/
│   ├── dotfiles/         .zshrc .vimrc .tmux.conf .bashrc gtk.css
│   ├── setup-desktop.sh  ติดตั้ง XFCE + LightDM + themes
│   ├── setup-i3.sh       ติดตั้ง i3 window manager
│   ├── create-menu.sh    สร้าง .desktop entries จัดหมวดหมู่
│   └── custom-grub.sh    GRUB theme + Plymouth splash
├── iso/                  archiso profile + isobuilder.cpp + build-iso.sh
├── kernel/               config-secarch + patches/ + kconfgen.cpp + build-kernel.sh
├── repo/                 package repository + build-pkg.cpp + build-pkg.sh
└── docs/                 ARCHITECTURE / CHANGELOG / roadmap / hardening / install-guide / tool-guide
```

---

## 3. หลักการออกแบบ (Design Principles)

1. **C++17 เป็นแกน** — เครื่องมือหลักเขียนด้วย C++17 (portable, เร็ว, ไม่ต้องพึ่ง runtime)
   Bash เป็นตัว orchestrate (wrapper ที่เรียก binary + ทำงานระดับระบบ)
2. **Educational + authorized-use เท่านั้น** — เครื่องมือ dual-use ทุกตัวมีคำเตือน
   trainer ใช้ข้อมูลสังเคราะห์ (synthetic) ล้วน ไม่มีมัลแวร์/target จริง
3. **แยก tools ออกเป็น 2 กลุ่มชัดเจน:**
   - *Security tools* — ใช้งานจริงกับระบบที่ได้รับอนุญาต (netscanner, exploitsugg, ...)
   - *Trainers* — โหมดเรียนรู้/จำลอง (seclearn, malware-trainer, forensics-trainer, ...)
4. **Self-contained binaries** — แต่ละ tool เป็นไฟล์เดียว compile เป็น 1 binary ใน `./bin/`
5. **UI ภาษาไทย** — ข้อความผู้ใช้เป็นไทย, technical term เป็นอังกฤษ, ANSI colors สม่ำเสมอ
6. **No-comment code style** — โค้ดส่วนใหญ่ไม่มี comment (อ่านจากโครงสร้างโดยตรง)

---

## 4. Build System

```
make            → build TARGETS (20 tools) + TRAINERS (5) → ./bin/
make <tool>     → build เฉพาะตัว
make trainers   → build เฉพาะ trainer
make status     → ดูว่า binary ไหน build แล้ว
make install    → คัดลอกไป /usr/local/bin/secarch-<tool>
make clean      → ลบ ./bin/
```

- คอมไพเลอร์: `g++ -std=c++17 -Wall -Wextra -O2`
- tools ใช้ POSIX API (`popen`, `unistd.h`, `<filesystem>`) — target คือ Linux/WSL
- artifacts (`bin/`, `*.exe`, `*.iso`) ถูก gitignore

---

## 5. การไหลของข้อมูล (Data Flow)

### 5.1 ติดตั้งเครื่องมือ
```
install-tools.cpp  ──(hardcoded TOOL_CATEGORIES)──►  pacman / yay / BlackArch repo
categories/*.txt, toollist.txt  = ข้อมูลอ้างอิงคู่ขนาน (มิเรอร์ TOOL_CATEGORIES)
```

### 5.2 สร้าง ISO
```
isobuilder --prepare  ──►  เขียน iso/profiledef.sh, packages.x86_64, pacman.conf
isobuilder --build    ──►  เรียก mkarchiso สร้าง .iso
build-iso.sh          =  wrapper (build binary ถ้ายังไม่มี → prepare → build)
```

### 5.3 Hardened kernel
```
kconfgen --generate  ──►  kernel/config-secarch (จาก hardening options)
kconfgen --apply     ──►  ใช้กับ kernel source
patches/             =  patch เสริม (hardened-mm, nozeropage)
build-kernel.sh      =  wrapper รอบ kconfgen + แนะขั้น makepkg
```

### 5.4 Desktop deployment (ลำดับแนะนำ)
```
setup-desktop.sh  (หรือ setup-i3.sh)  ──►  create-menu.sh  ──►  custom-grub.sh  ──►  reboot
```

---

## 6. Multi-AI Coordination

โปรเจกต์ใช้ **`AGENTS.md`** (repo root) เป็นแหล่งกฎกลางเดียวสำหรับ AI assistant ทุกตัว
โดยมี pointer files (`CLAUDE.md`, `.cursorrules`, `CONVENTIONS.md`, `.github/copilot-instructions.md`)
ชี้กลับมา — แก้กฎที่ `AGENTS.md` ที่เดียว ดูรายละเอียดใน [`../../AGENTS.md`](../../AGENTS.md)
