# SecArch — Project Roadmap

ไทม์ไลน์การพัฒนาโปรเจกต์ SecArch ตั้งแต่วันแรกจนถึงปัจจุบัน

---

## Phase 1 — Planning & Foundation

**เป้าหมาย:** วางโครงสร้างและตัดสินใจทาง technical เบื้องต้น

- ตัดสินใจสร้าง custom security distribution คล้าย Kali/BlackArch
- เลือก Arch Linux เป็น base (rolling release)
- เลือก C++17 เป็นภาษาหลัก, Bash สำหรับ orchestration, Makefile เป็น build system
- ยืนยันโครงสร้างโฟลเดอร์ (tools/, configs/, desktop/, iso/, kernel/, repo/, docs/)

**Output:** โครงสร้างโปรเจกต์พร้อม, `Makefile`, `README.md` (`install.sh` ที่วางแผนไว้ไม่เคยถูกสร้าง หน้าที่นี้ย้ายไป `desktop/*.sh` และ `configs/harden.sh`)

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

## Phase 13 — Make it real and verifiable

**เป้าหมาย:** ทำให้ pipeline (configs → package → ISO) ใช้งานได้จริงและตรวจสอบได้ ก่อนเพิ่ม tool ใหม่

- 13.1 `make check` — syntax check ทุก `.cpp`/`.sh`/PKGBUILD + ตรวจไฟล์ว่าง 0-byte
- 13.1b sync แก้ compile ของ `passcheck`, `vpnmanager`, `kconfgen` ที่ค้างอยู่แค่ใน WSL กลับเข้า repo
- 13.2 แก้ `configs/pacman.conf` ที่ parse ไม่ได้ และปรับ `sshd_config` (ตรวจด้วย `pacman-conf`/`sshd -t` ใน container Arch)
- 13.3 จัดการไฟล์ 0-byte ทั้ง 19 ไฟล์ (เพิ่ม MIT LICENSE, เติม dotfiles/docs, ลบไฟล์ที่ generate ได้) และทำ `check-stubs` แบบ strict
- 13.4 `configs/harden.sh` deploy sysctl/limits/sshd พร้อม backup, rollback และกันล็อกตัวเองออกจาก ssh
- 13.5 แก้ `build-pkg` และเพิ่ม `PKGBUILD` ของ `secarch-tools` (build, repo-add, `pacman -S` ผ่านจริง)
- 13.6 rework `isobuilder` ให้ใช้ archiso releng เป็นฐาน, ไม่เขียนทับ package list, `--flash` ปลอดภัย; `mkarchiso` ได้ ISO 2.0 GB
- 13.7 `tools/toollist.txt` เป็นแหล่งเดียวของรายการ package (ฝังเข้า `install-tools`/`toolscanner` ตอน build)
- 13.8 ลบ comment 90 จุด, ปรับ log prefix, เปลี่ยน `Relearn.cpp` เป็น `relearn.cpp`, เพิ่ม `--help` ให้ trainer ทุกตัว
- 13.9 sync เอกสาร (ไฟล์นี้, ARCHITECTURE, CHANGELOG, hardening, AGENTS.md)

**ทิศทางที่ตกลง:** ไม่ดูแล custom kernel/patches เอง ใช้ `linux-hardened` (ยังไม่ได้สลับใน ISO)

---

## สถานะปัจจุบัน (Current State)

| ด้าน | สถานะ |
|------|-------|
| C++ Tools (20) + Trainers (5) | ✅ build และตอบ `--help` ครบบน Ubuntu 24.04 และ Arch (gcc 16) |
| `make check` | ✅ ผ่านบน WSL |
| Configs / harden.sh | ✅ ตรวจใน container Arch (ยังไม่ทดสอบบน Arch ที่มี systemd) |
| Package repo (`secarch-tools`) | ✅ build + `pacman -S` จาก repo ท้องถิ่นผ่าน (ยังไม่ทดสอบ `--sign`) |
| Live ISO | ⏳ build ได้ (2.0 GB) และ boot ถึง XFCE autologin ใน QEMU (TCG) แล้ว แต่ยังไม่ได้ทดสอบ UEFI/KVM/hardware จริง |
| Desktop Scripts | ⏳ `bash -n` ผ่าน ยังไม่ทดสอบจริงบน Arch |
| Arch Linux จริง / VM | ❌ ยังไม่เคยติดตั้งเพื่อทดสอบ |
| `toollist.txt` | ⚠️ 22 จาก 71 package ไม่อยู่ใน repo ทางการ และบางชื่อไม่ใช่ package จริง |
| GitHub | ✅ private repo `mntoyg/secArchOS` (branch `main`) |

**Environment ที่ใช้พัฒนา:** Windows + WSL2 (Ubuntu 24.04) สำหรับ compile/`make check` และ Docker (`archlinux`) สำหรับทดสอบ script ระดับระบบและ `mkarchiso`

---

## Next Milestones

1. **Phase 14 gate:** boot ISO ใน QEMU/VM, ทดสอบ `desktop/*.sh` และ `harden.sh` บน Arch ที่มี systemd จริง
2. สลับ kernel ใน ISO เป็น `linux-hardened` (~~`graphical.target` + autologin~~ ทำแล้วด้วย `iso/services.txt`)
3. แก้รายการ `tools/toollist.txt`: ชื่อ package ที่ผิด และตัดสินใจนโยบาย BlackArch (รวม/แยก)
4. ทดสอบ `build-pkg --sign` พร้อม keyring ของโปรเจกต์ (`secarch-keyring`)
5. ~~เพิ่ม CI (รัน `make check` อัตโนมัติ)~~ — เพิ่มแล้วที่ `.github/workflows/ci.yml` (รันผ่านทั้ง 2 job บน GitHub แล้ว)
