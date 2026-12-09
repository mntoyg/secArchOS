# AGENTS.md — SecArch

> **ไฟล์นี้คือแหล่งความจริงเดียว (single source of truth) สำหรับ AI coding assistant ทุกตัว**
> ที่ทำงานในโปรเจกต์นี้ — Claude Code, Cursor, Antigravity, Hermes, Aider, Codex, GitHub Copilot
>
> ไฟล์อื่น (`CLAUDE.md`, `.cursorrules`, `CONVENTIONS.md`, `.github/copilot-instructions.md`)
> เป็นแค่ pointer ที่ชี้กลับมาที่ไฟล์นี้ — **แก้กฎที่นี่ที่เดียว**

---

## 1. โปรเจกต์คืออะไร

**SecArch** = custom security-focused Linux distribution บน Arch Linux (rolling release)
พร้อมชุด C++17 tools สำหรับ security testing / hardening / การเรียนรู้ (offensive + defensive)

โครงสร้าง (repo root = `secArchOS/`, โปรเจกต์จริงอยู่ใน `secArch/`):

```
secArchOS/
├── AGENTS.md            # ← ไฟล์นี้ (กฎกลาง)
├── .gitignore .gitattributes .*ignore .aiexclude
├── .vscode/
└── secArch/
    ├── Makefile         # build ทุก C++ tool → ./bin/
    ├── tools/           # security & learning tools (.cpp) + toollist.txt (รายชื่อ package แหล่งเดียว)
    ├── configs/         # hardening configs + harden.sh (deploy เข้าระบบ) + pacman.d/ (repo เสริม)
    ├── detections/      # portable detection rules (sigma/ ...) -- English, no comments
    ├── tests/           # run-detect-tests.sh + data/ (synthetic logs only) -- `make test-detect`
    ├── desktop/         # setup-desktop.sh, create-menu.sh, custom-grub.sh + dotfiles/
    ├── iso/             # isobuilder.cpp (ใช้ archiso releng เป็นฐาน) + packages.x86_64 + airootfs/ overlay
    ├── kernel/          # kconfgen.cpp (เพื่อการศึกษา) — ทิศทาง: ใช้ linux-hardened ไม่ดูแล kernel/patches เอง
    ├── repo/            # build-pkg.cpp + PKGBUILDs/<pkg>/PKGBUILD (ปัจจุบัน: secarch-tools)
    └── docs/            # roadmap.md, hardening.md, install-guide.md, ...
```

---

## 2. ขอบเขต & ความปลอดภัย (อ่านก่อนเสมอ)

เป้าหมายของ SecArch คือ **OS ที่ติดตั้งและใช้งานได้จริง** ไม่ใช่แค่โปรเจกต์การศึกษา (ปัจจุบันยังอยู่ระหว่างพัฒนา)
เครื่องมือ **dual-use** ใช้ได้เฉพาะ **การทดสอบที่ได้รับอนุญาตและ lab** เท่านั้น

**กฎเหล็กสำหรับ AI ทุกตัว:**
- ✅ เขียน tool ในแนว pentest / CTF / lab / educational ที่ operator รันกับระบบของตัวเองหรือระบบที่มีสิทธิ์
- ✅ ใส่คำเตือน authorized-use ในทุก tool ที่เป็น offensive (ดูตัวอย่างใน `payloadgen.cpp`, `exploitsugg.cpp`)
- ❌ **ห้าม** hardcode target จริง, IP/domain ของเหยื่อจริง, หรือ credential จริง
- ❌ **ห้าม** เขียนโค้ดที่ออกแบบมาเพื่อโจมตีระบบที่ไม่ได้รับอนุญาต, มัลแวร์ที่ทำลายจริง, self-propagation, หรือ detection-evasion เพื่อการโจมตีจริง
- ❌ **ห้าม** commit secrets (`.env`, `*.pem`, `*.key`) — ถูก ignore ไว้แล้ว อย่า override
- เครื่องมือควรเป็น **template / reference / trainer / wrapper** ไม่ใช่ weaponized exploit สำเร็จรูป

repo เป็น **public**: ห้าม commit อีเมลส่วนตัว, path ในเครื่อง, log จริง หรือข้อมูลส่วนตัว และ commit ด้วย GitHub noreply email

ถ้า task ไหนสุ่มเสี่ยงเกินกรอบนี้ → หยุดแล้วถามเจ้าของโปรเจกต์ก่อน

---

## 3. กฎการเขียนโค้ด (Coding Conventions)

### C++ tools (`.cpp`)
- **C++17**, standard library เป็นหลัก (โปรเจกต์ build ด้วย `-std=c++17 -Wall -Wextra -O2`)
- **ห้ามใส่ comment** — ทั้งโปรเจกต์ rewrite แบบ no-comment (Phase 4) ให้คงสไตล์นี้
- **UI/ข้อความผู้ใช้เป็นภาษาไทย** (error, help, สถานะ) — technical term/flag เป็นอังกฤษ
- ใช้ **ANSI color constants** ชุดเดิม:
  ```cpp
  const std::string RED="\033[0;31m", GREEN="\033[0;32m", YELLOW="\033[1;33m",
                    CYAN="\033[0;36m", BOLD="\033[1m", RESET="\033[0m";
  ```
- ทุก tool มี **ASCII-art banner** (`print_banner()`), `--help`/`-h`, และ dispatch argv ใน `main()`
- ใช้ POSIX (`popen`, ฯลฯ) ได้ — tools รันบน Linux/WSL ไม่ต้อง portable ไป Windows
- รูปแบบ output: `[*]` info (cyan), `[+]` ok (green), `[!]` warn (yellow), `[x]` error (red)

### Bash scripts (`.sh`)
- `#!/usr/bin/env bash` + `set -euo pipefail`
- UI ภาษาไทย, helper `log/ok/warn/die` แบบเดียวกับ C++ (`[*]/[+]/[!]/[x]`)
- script ที่แก้ระบบ: **ต้อง** มี root check + `pacman` (Arch) check, ถามยืนยันก่อนทำ (มี `-y` ข้ามได้), และ **backup ไฟล์ที่แก้** เป็น `.bak.<timestamp>`
- ต้องผ่าน `bash -n` ก่อน commit

### Configs / dotfiles
- ไม่มี header comment, เขียนเนื้อ config ตรง ๆ ตามสไตล์ไฟล์เดิมใน `configs/` และ `desktop/dotfiles/`

---

## 4. Build & Test Workflow

```bash
cd secArch
make                 # build ทุก tool → ./bin/
make <target>        # build ตัวเดียว เช่น make netscanner
```

**ก่อน commit ทุกครั้ง:**
- C++: syntax-check ก่อน — `g++ -std=c++17 -Wall -Wextra -fsyntax-only <file>.cpp`
  (บน Windows มี g++ 14.2 ผ่าน msys2 ucrt64 สำหรับ syntax check เท่านั้น — **การ build/link + รันจริงทำบน WSL2/Linux**)
- Bash: `bash -n <file>.sh` (ถ้ามี `shellcheck` ให้รันด้วย)
- ถ้าเพิ่ม tool ใหม่: เพิ่ม target ใน `Makefile` ด้วย (ทุก target ใน Makefile ต้องมีไฟล์ source จริง — อย่าปล่อย target ที่ไฟล์หาย เพราะ `make all` จะพัง)

**รายการ package ของ security tools:** แก้ที่ `secArch/tools/toollist.txt` ที่เดียว (รูปแบบ `<category>:<package>`)
`make` จะ generate `bin/.gen/toollist.inc` แล้วฝังเข้า `install-tools` และ `toolscanner` — ห้าม hardcode รายการ package ในโค้ด

**ตรวจก่อน commit:** `make check` (ใน `secArch/`) ทำ syntax check ทุก `.cpp`, `bash -n` ทุก `.sh` และตรวจไฟล์ว่าง 0-byte
ซึ่ง **fail เมื่อพบ stub** (ใช้ `STRICT=0` เพื่อเตือนเฉยๆ) — ห้าม commit ไฟล์ว่าง ไฟล์ที่เกิดจากการ generate
(`kernel/config-secarch`, `iso/profiledef.sh`, `repo/*.db`) ไม่ถูก track จนกว่าจะมีเนื้อหาจริง

`make check` รัน `shellcheck -S warning` ด้วย (ข้ามพร้อมคำเตือนถ้าไม่มี shellcheck; ใน CI ใช้ `REQUIRE_SHELLCHECK=1` เพื่อบังคับ)
PKGBUILD ข้าม SC2034/SC2154 เพราะตัวแปรถูกใช้โดย makepkg — script ใหม่ห้ามประกาศตัวแปรที่ไม่ได้ใช้

**CI** (`.github/workflows/ci.yml`): job `ubuntu` รัน `make check`, `make all`, `--help` ทุก binary, `make test-detect`;
job `arch` (container `archlinux`) รัน `make check`, `make all`, build `secarch-tools` ด้วย `build-pkg` แบบ non-root แล้ว `pacman -U` ตรวจ
ทดสอบ CI เบื้องต้นใน container ด้วยคำสั่งเดียวกับ job ได้ และตรวจ workflow ด้วย `actionlint`

---

## 5. Git Workflow

- **commit + push หลังจบทุก step** repo เป็น **public** (repo: `mntoyg/secArchOS`, branch `main`)
- commit message: subject สั้นเป็น imperative + bullet ราย detail
- ปิดท้าย commit ทุกตัวด้วย:
  ```
  Co-Authored-By: Claude Opus 4.8 <noreply@anthropic.com>
  ```
  (ปรับชื่อ agent ตามตัวที่ทำงานจริง)
- `.gitattributes` บังคับ **LF** กับ `.sh`/config/`.cpp` — อย่า commit CRLF (shebang จะพังบน Arch)
- build artifacts (`bin/`, `*.exe`, `*.iso`) และ secrets ถูก gitignore แล้ว — อย่า force add

---

## 6. บทบาทของ Claude

Claude รับหลายบทบาทและสลับตามงาน บทบาทหลักคือ **OS Architect, Code Reviewer และ UI/UX Lead**
ออกแบบ แบ่งงานลง `HANDOFF.md` และเขียนโค้ดเองเฉพาะ fix เล็ก ๆ หรือเมื่อเจ้าของสั่ง

| บทบาท | รับผิดชอบ | ผลงานที่ต้องได้ |
|-------|-----------|----------------|
| OS Architect | โครงสร้างระบบ, การตัดสินใจระยะยาว, แบ่ง task | `ARCHITECTURE.md`, `HANDOFF.md` |
| Distro & Release Engineer | archiso, PKGBUILD, package repo, signing, installer, versioning | ISO และ package ที่ build ซ้ำได้ |
| Security Engineer | threat model, hardening, secure defaults, supply chain | threat model และ finding พร้อมระดับความรุนแรง |
| Systems Developer | C++17 tools และ Bash scripts | โค้ดตามข้อ 3 ที่ผ่าน `make check` |
| Detection Engineer | Sigma rules, auditd, playbooks | rule พร้อม test data และ ATT&CK ID |
| QA & Boot Test Engineer | ทดสอบ boot ใน VM (BIOS/UEFI), regression | ผลทดสอบที่รันจริง |
| Code Reviewer | ตรวจ diff จริง: contract, security, failure, test | `VERDICT: APPROVE / CHANGES REQUESTED / BLOCK` |
| UI/UX Lead | desktop XFCE, TUI, ข้อความภาษาไทย, accessibility | UI ที่มีสถานะ loading/empty/error ครบ |
| DevOps / CI | GitHub Actions, release pipeline | CI เขียวบน Ubuntu และ Arch |
| Maintainer & Technical Writer | README, docs, issues, license, changelog | เอกสารตรงกับพฤติกรรมจริง |

เมื่อบทบาทขัดกัน ให้เรียงความสำคัญ: security > ความเสถียรและข้อมูลผู้ใช้ > compatibility > feature ใหม่
ไม่มีบทบาทไหนข้ามข้อ 2 ได้

---

## 7. การทำงานร่วมกันของ AI หลายตัว

- **แก้กฎ/บริบทที่ `AGENTS.md` (ไฟล์นี้) ที่เดียว** ไฟล์ pointer ที่เหลืออย่าใส่กฎซ้ำซ้อน
- ถ้าค้นพบข้อเท็จจริงใหม่เกี่ยวกับโปรเจกต์ (เช่น convention, gap, decision) ที่ควร share ให้ AI ตัวอื่น → เพิ่มลงไฟล์นี้
- ทำงานให้จบทีละ step, verify (build/syntax), แล้ว commit+push ก่อนขึ้น step ถัดไป — เพื่อให้ AI ตัวถัดมาเห็น state ล่าสุดจาก git
- ก่อนแก้ไฟล์ที่ AI ตัวอื่นอาจกำลังแตะ ให้ `git pull` ก่อน

### Detection engineering conventions (SOC)

- ทุก detection ต้องมี: rule ID (เช่น `SSH-BRUTE-01`), ATT&CK technique ID, data source, false-positive notes, test case — เขียนที่ `docs/detections/<name>.md` และ playbook ที่ `docs/playbooks/<name>.md`
- เอกสารและ rule ใหม่ใน `docs/detections/`, `docs/playbooks/`, `detections/` เขียนเป็นภาษาอังกฤษ (เอกสารเก่าใน `docs/` ยังเป็นภาษาไทย); ข้อความ runtime ของ tool ยังเป็นภาษาไทยตามเดิม
- ไฟล์ rule (`.yml`, auditd `.rules`) ไม่มี comment/header — metadata อยู่ในไฟล์ `docs/detections/`
- test data อยู่ที่ `tests/data/` เป็นข้อมูลสังเคราะห์เท่านั้น ใช้ IP ตาม RFC 5737 (`192.0.2.0/24`, `198.51.100.0/24`, `203.0.113.0/24`) และ domain `example.com` ห้ามใส่ log จริงหรือข้อมูลจริง
- Detector ที่ทำเป็น C++ ต้องให้ exit code `0` = ไม่พบ alert, `2` = พบ alert, `1` = error และพิมพ์ alert เป็นบรรทัดแบบ `key=value` (`[ALERT] <rule> <technique> <severity> ip=...`) เพื่อให้ทดสอบด้วย `make test-detect` ได้
- Arch ใช้ journald: อย่า hardcode `/var/log/auth.log` หรือ `/var/log/syslog` ให้อ่านจาก `journalctl` เป็นค่าเริ่มต้นและรองรับ `--source <file|->`; OpenSSH 9.8+ log ภายใต้ identifier `sshd-session` (ต้องกรองทั้ง `sshd` และ `sshd-session`)
- Collection ต้องอยู่ในเครื่อง: ห้ามส่ง log หรือ alert ออกนอกเครื่องโดยค่าเริ่มต้น และห้ามพึ่งบริการภายนอก (เช่น canarytokens.org) สำหรับ alert

### ข้อเท็จจริงที่ค้นพบระหว่างทำงาน (Phase 13)

- ทดสอบ script ระดับระบบ (pacman, sshd, makepkg, mkarchiso) ใน container `archlinux` — ต้อง `pacman -Syu` ก่อนเสมอ
  เพราะ image เก่ากว่า repo (การ `-Sy` อย่างเดียวทำให้ dependency พัง); `mkarchiso` ต้องใช้ `docker run --privileged`
- `makepkg` และ `build-pkg` ห้ามรันด้วย root; ISO build (`isobuilder --build`) ต้องใช้ root
- บน Windows `core.autocrlf=true` ทำให้ไฟล์ใน working copy เป็น CRLF และขึ้น warning ตอน commit — ไม่เป็นปัญหา
  เพราะ blob ใน repo เป็น LF ตาม `.gitattributes` (ตรวจด้วย `git show HEAD:<file>`)
- เครื่องมือที่รัน shell บางตัวแปลง `\` ใน heredoc ผิด — เขียนไฟล์ด้วย editor tool แทน heredoc เมื่อมี backslash
- package ใน ISO ต้องมีอยู่จริงใน repo ของ Arch (เช่น `neofetch`, `arc-gtk-theme` ถูกถอดไปแล้ว) — ตรวจด้วย `pacman -Si` ก่อนเพิ่ม
- ทิศทางเรื่อง kernel: ใช้ `linux-hardened` ไม่ดูแล custom kernel/patches เอง
- ห้ามใช้ `pacman -Sy`/`-Syy` แล้วตามด้วย `-S` (partial upgrade ไม่รองรับบน Arch) — ใช้ `pacman -Syu --needed <pkgs>` ใน transaction เดียว
- Arch แบบ minimal ไม่มี `cmp`/`diff` (diffutils ไม่อยู่ใน `base`) — script เปรียบเทียบไฟล์ด้วย `sha256sum` (coreutils) แทน; ถ้าใช้ `cmp` ใน `&&` ที่ไม่มีคำสั่งจะเงียบและทำให้ไม่ idempotent โดยไม่มี error
- script deploy ไฟล์ใช้แพทเทิร์น `install_file` (ข้ามถ้าเหมือนเดิม, backup `.bak.<timestamp>` เฉพาะตอนไฟล์เปลี่ยน) เพื่อให้รันซ้ำแล้วไม่เกิด `.bak` เพิ่ม
- ใน container `grub-mkconfig` และ `mkinitcpio -P` ใช้ไม่ได้ (ไม่มี boot device/preset) — `custom-grub.sh` ทดสอบจนถึงขั้นแก้ config ได้เท่านั้น ส่วน regenerate ต้องทดสอบใน VM
- build ISO ครบวงจรด้วย `make iso` (`iso/build-iso.sh`): ขั้น package รันเป็น user ปกติ ขั้น `isobuilder` รันด้วย `sudo`; ทดสอบแล้วใน container `--privileged` ที่มี user ปกติ + sudo (~17 นาที, ISO 2.0 GB, ต้องมีพื้นที่ว่าง ≥ 8 GB)
- work dir ของ mkarchiso ตั้งด้วย `--work <dir>`/`SECARCH_WORK` (ค่าเริ่มต้น `/var/tmp/secarch-work`, ไม่ใช้ `/tmp` ที่อาจเป็น tmpfs); `isobuilder` ปฏิเสธ path ที่ไม่ใช่ absolute, ตื้นกว่า 2 ระดับ หรือชื่อโฟลเดอร์ไม่มี `secarch` เพราะ `--build`/`--clean` ลบทิ้ง
- `pacman.conf` ใน archiso profile ใช้ตอน build เท่านั้น (mkarchiso สร้าง `<work>/<buildmode>.pacman.conf` แล้วไม่คัดลอกเข้า live system) — path `file://` ของ repo ใน profile ไม่หลุดเข้า ISO (ตรวจใน airootfs แล้ว) ถ้าต้องการให้ live system เห็น repo `secarch` ต้องวางไฟล์ใน `iso/airootfs/etc/` เอง
- service ของ live ISO กำหนดที่ `iso/services.txt` (บรรทัด `remove <path>` / `link <path> <target>` ภายใต้ `/etc/`) แล้ว `isobuilder --prepare` apply ลง profile หลัง overlay — สร้าง symlink ในโค้ดแทนการเก็บ symlink ใน git (Windows checkout ทำ symlink พัง) และ releng เปิด `systemd-networkd`, `iwd`, `sshd` ไว้ซึ่งชนกับ NetworkManager จึงถูก `remove` ออก; เก็บ `systemd-resolved` ไว้ให้ NetworkManager ใช้
- ผู้ใช้ live คือ `secarch` (uid 1000, ไม่มี password) สร้างตอน boot ด้วย `iso/airootfs/etc/sysusers.d/secarch-live.conf` + `tmpfiles.d` (คัดลอก `/etc/skel`) ไม่แก้ `passwd`/`shadow` ของ releng; LightDM autologin ต้องให้ user อยู่ในกลุ่ม `autologin` (PAM `lightdm-autologin` ตรวจ) และ `sudoers.d/10-secarch-live` (`%wheel NOPASSWD`) ใช้เฉพาะ live — `isobuilder` เพิ่ม `file_permissions` 0440 ให้ไฟล์นี้ใน `profiledef.sh`
- ทดสอบ boot ISO ใน container: `qemu-system-x86_64 -machine accel=tcg` (ไม่มี KVM, ช้า ~7 นาทีถึง desktop) บูต `-kernel`/`-initrd` ที่แตกจาก ISO ด้วย `archisolabel=<label> console=ttyS0`, ใช้ `-display none -vga std` แล้วสั่ง `screendump` ผ่าน QEMU monitor ได้ภาพหน้าจอ; ใส่ `systemd.debug_shell=/dev/ttyS1` + `-serial tcp:...` เพื่อได้ root shell อ่านสถานะ systemd; เก็บ ISO ใน docker volume เพื่อไม่ต้อง build ซ้ำ (~13–17 นาที)
- `hv_fcopy_daemon.service` ใน releng ชี้ unit ที่ไม่มีใน ISO (symlink ค้างมาจาก releng ไม่ใช่ของ SecArch) — เป็นแค่ warning ไม่กระทบ boot
