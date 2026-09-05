# SecArch — Project Roadmap

ไทม์ไลน์การพัฒนาโปรเจกต์ SecArch ตั้งแต่วันแรกจนถึงปัจจุบัน

---

## Phase 1 — Planning & Foundation

**เป้าหมาย:** วางโครงสร้างและตัดสินใจทาง technical เบื้องต้น

- ตัดสินใจสร้าง custom security distribution คล้าย Kali/BlackArch
- เลือก Arch Linux เป็น base (rolling release)
- เลือก C++17 เป็นภาษาหลัก, Bash สำหรับ orchestration, Makefile เป็น build system
- ยืนยันโครงสร้างโฟลเดอร์ (tools/, configs/, desktop/, iso/, kernel/, repo/, docs/)

**Output:** โครงสร้างโปรเจกต์พร้อม, `Makefile`, `install.sh`, `README.md`

---

## Phase 2 — Core C++ Tools ชุดแรก

**เป้าหมาย:** เขียน tools พื้นฐานสำหรับจัดการระบบ

- `install-tools.cpp` — ติดตั้ง security tools ตาม category
- `toolscanner.cpp` — สแกนสถานะการติดตั้ง
- `build-pkg.cpp` — package builder
- `isobuilder.cpp` — ISO builder เบื้องต้น
- `kconfgen.cpp` — kernel config generator
- `thememanager.cpp` — theme manager

**Output:** 6 C++ tools แรกของโปรเจกต์

---

## Phase 3 — System Configs และ Dotfiles

**เป้าหมาย:** เขียน configuration files สำหรับ hardening และ shell environment

- `pacman.conf`, `sysctl.conf`, `sshd_config`, `limits.conf`, `mirrorlist`
- `.zshrc`, `.tmux.conf`, `.vimrc`

**Output:** configs/ และ desktop/dotfiles/ ครบ

---

## Phase 4 — Code Cleanup

**เป้าหมาย:** เขียนโค้ดใหม่ทั้งหมดโดยไม่มี comment ตามความต้องการ

- Rewrite ทุกไฟล์ .cpp และ config โดยไม่มี comment
- อัปเดต Makefile ให้ตรงกับไฟล์ที่ rewrite ใหม่

---

## Phase 5 — เพิ่ม Security Tools ชุดที่ 2

**เป้าหมาย:** ขยาย toolset ให้ครอบคลุมมากขึ้น

- `passcheck.cpp` — password strength checker
- ปรับปรุง `toolscanner.cpp`, `build-pkg.cpp`, `kconfgen.cpp`, `isobuilder.cpp`, `thememanager.cpp`

**Output:** รวม 6-7 tools

---

## Phase 6 — เพิ่ม Tools ชุดที่ 3 (Requested Features)

**เป้าหมาย:** เพิ่มตามที่ผู้ใช้ระบุ features ที่ต้องการ

- `netscanner.cpp` — network scanner TUI
- `exploitsugg.cpp` — auto exploit suggester
- `vpnmanager.cpp` — VPN manager
- `loganalyzer.cpp` — log analyzer
- `payloadgen.cpp` — payload generator
- `hashcracker.cpp` — hash cracker wrapper

**Output:** รวม 13 tools

---

## Phase 7 — Unique/Advanced Tools

**เป้าหมาย:** เพิ่ม tools แนวใหม่ที่ไม่ค่อยมีคนทำ

- `wifidetect.cpp` — WiFi deauth detector
- `bindiff.cpp` — binary diff analyzer
- `canarytoken.cpp` — canary token generator
- `ssltls.cpp` — SSL/TLS auditor
- `dnsexfil.cpp` — DNS exfiltration detector
- `antiforensics.cpp` — anti-forensics detector
- `osinttimeline.cpp` — OSINT timeline builder

**Output:** รวม 20 tools

---

## Phase 8 — WSL Setup & Real Build Testing

**เป้าหมาย:** ทดสอบ build จริงและแก้ปัญหาที่เจอ

- ติดตั้ง WSL2 (Ubuntu 24.04) บน Windows
- ติดตั้ง build-essential, g++
- Copy โปรเจกต์เข้า WSL (`~/secarch`)
- แก้ compile errors ทีละไฟล์:
  - `install-tools.cpp` — build สำเร็จ
  - `toolscanner.cpp` — build สำเร็จ (มี warning)
  - `isobuilder.cpp` — แก้ raw string literal ที่มี quote ปนกับ bash array
  - `kconfgen.cpp` — แก้ `geteuid()` ไม่ compatible
  - `passcheck.cpp` — เพิ่ม `<iomanip>`, `<cstdint>`, `<random>`
  - `vpnmanager.cpp` — เพิ่ม `<thread>`, `<chrono>`
  - `payloadgen.cpp` — ไฟล์ว่างจาก terminal ตัด heredoc, สร้างใหม่ด้วย nano
  - `hashcracker.cpp` — ไฟล์หาย, สร้างใหม่ด้วย nano
  - `wifidetect.cpp` — แก้ `geteuid()`, ลบ `pwd.h` ที่ไม่มี, เปลี่ยนเป็น `exec_cmd("id -u")`

**Output:** `make` สำเร็จทั้งหมด 20 tools ไม่มี error

---

## Phase 9 — ทดสอบ Tools บน WSL

**เป้าหมาย:** ทดลองรัน tools ที่ไม่ต้องการ root/hardware

- ทดสอบ `passcheck --interactive`
- ทดสอบ `bindiff --diff` ด้วยไฟล์ทดลอง
- ทดสอบ `hashcracker --identify/--generate`
- ทดสอบ `payloadgen --xss/--sqli`
- ทดสอบ `osinttimeline --domain`

**Output:** ยืนยันว่า tools ทำงานได้จริงบน Linux environment

---

## Phase 10 — Educational Trainer Tools

**เป้าหมาย:** เปลี่ยนทิศทางจาก "attack tools" เป็น "learning tools" (defensive/educational)

- `seclearn.cpp` — Exploit Framework learning (คล้าย Metasploit แต่สอน concept)
- `passcrack-trainer.cpp` — สอน hashing, salting, rainbow tables
- `relearn.cpp` — Reverse Engineering trainer (assembly, ELF, anti-RE)
- `malware-trainer.cpp` — Malware analysis trainer (safe, simulation-based)
- `forensics-trainer.cpp` — Digital Forensics trainer + AI-assisted analysis

**Output:** 5 interactive learning CLI tools แยกจาก real attack tools ชัดเจน

---

## Phase 11 — Desktop OS Preparation

**เป้าหมาย:** เตรียมทำให้โปรเจกต์กลายเป็น real desktop OS

- วาง roadmap 5 ขั้นตอนก่อนเพิ่ม tools เข้า desktop จริง
- `setup-desktop.sh` — ติดตั้ง XFCE + LightDM + themes อัตโนมัติ
- `create-menu.sh` — สร้าง `.desktop` entries ให้ทุก tool จัดหมวดหมู่
- `custom-grub.sh` — custom GRUB theme + Plymouth splash

**Output:** 3 desktop deployment scripts (เขียนแล้ว ยังไม่ทดสอบจริง)

---

## Phase 12 — Documentation

**เป้าหมาย:** สรุปโปรเจกต์เป็นเอกสารสำหรับอ้างอิงและ portfolio

- `ARCHITECTURE.md` — system architecture, folder structure, design principles
- `CHANGELOG.md` — checklist สิ่งที่ทำไปแล้วทั้งหมด
- `roadmap.md` (ไฟล์นี้) — ไทม์ไลน์การพัฒนา

---

## สถานะปัจจุบัน (Current State)

| ด้าน | สถานะ |
|------|-------|
| C++ Tools (20 ตัว) | ✅ build สำเร็จบน WSL |
| Trainer Tools (5 ตัว) | ✅ build และทดสอบผ่าน |
| Configs/Dotfiles | ✅ เขียนเสร็จ |
| Desktop Scripts | ⏳ เขียนเสร็จ ยังไม่ทดสอบจริง |
| Arch Linux จริง | ❌ ยังไม่เคยติดตั้ง |
| Live ISO | ❌ ยังไม่เคย build |
| GitHub | ❌ ยังไม่ได้ push |

**Environment ที่ใช้พัฒนา:** WSL2 (Ubuntu 24.04) บน Windows — ใช้สำหรับ develop/compile เท่านั้น

---

## Next Milestones

1. ติดตั้ง Arch Linux บน VirtualBox หรือเครื่องจริง
2. รัน `install.sh` บน Arch จริง เพื่อ setup base system
3. รัน `setup-desktop.sh` → `create-menu.sh` → `custom-grub.sh`
4. Build live ISO ด้วย `isobuilder --build`
5. Flash ลง USB และทดสอบ boot จริง
6. Push โปรเจกต์ขึ้น GitHub