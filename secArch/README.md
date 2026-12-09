# SecArch

**SecArch** เป็น custom security-focused Linux distribution ที่ build บน **Arch Linux** (rolling release)
พร้อมชุด C++ tools สำหรับงาน security testing, hardening และการเรียนรู้ด้าน offensive/defensive security

> เป้าหมายคือระบบปฏิบัติการที่ใช้งานได้จริง (ยังอยู่ระหว่างพัฒนา ยังไม่ควรใช้กับเครื่องสำคัญ)
> เครื่องมือด้าน security ใช้สำหรับการทดสอบที่ได้รับอนุญาต (authorized testing) เท่านั้น
> อ่านหัวข้อ [Legal & Ethical Use](#legal--ethical-use) ก่อนใช้งาน

---

## Overview

| ด้าน | รายละเอียด |
|------|-----------|
| Base | Arch Linux (rolling) |
| ภาษาหลัก | C++17 |
| Orchestration | Bash |
| Build system | GNU Make |
| Target env | Linux / WSL2 (Ubuntu 24.04 สำหรับ develop/compile) |

## Repository Structure

```
secArch/
├── Makefile              # build ทุก C++ tool ไปที่ ./bin/
├── tools/                # security & learning tools (C++)
│   └── toollist.txt      # รายชื่อ package แยกตามหมวด (แหล่งความจริงเดียว)
├── configs/              # system hardening configs (pacman, sysctl, sshd, ...)
├── desktop/              # desktop setup scripts + dotfiles
├── iso/                  # live ISO builder (archiso profile)
├── kernel/              # hardened kernel config generator (kconfgen)
├── repo/                 # package repository / builder
└── docs/                 # เอกสารโปรเจกต์
```

## Tools

### System & Repo
| Tool | หน้าที่ |
|------|--------|
| `install-tools` | ติดตั้ง security tools ตาม category |
| `toolscanner`   | สแกนสถานะการติดตั้งของ tools |
| `build-pkg`     | package builder |
| `isobuilder`    | live ISO builder |
| `kconfgen`      | kernel config generator |
| `thememanager`  | desktop theme manager |

### Security / Pentest
| Tool | หน้าที่ |
|------|--------|
| `netscanner`    | network scanner (TUI) |
| `exploitsugg`   | auto exploit suggester (nmap → CVE/MSF) |
| `payloadgen`    | payload generator (XSS / SQLi / LFI / cmdi / revshell) |
| `hashcracker`   | hash cracker wrapper |
| `wifidetect`    | wireless detection |
| `passcheck`     | password strength checker |
| `vpnmanager`    | VPN manager |
| `loganalyzer`   | log analyzer + SSH brute force / spraying detection (journald) |
| `persistwatch`  | persistence baseline + detection (cron, systemd, shell rc, ssh keys) |
| `bindiff`       | binary diff |
| `ssltls`        | SSL/TLS inspector |
| `dnsexfil`      | DNS exfiltration detector/demo |
| `canarytoken`   | canary token generator |
| `antiforensics` | anti-forensics utility |
| `osinttimeline` | OSINT timeline builder |

### Learning / Trainer (interactive, safe simulation)
| Tool | หน้าที่ |
|------|--------|
| `seclearn`          | exploit-framework concept trainer |
| `passcrack-trainer` | สอน hashing / salting / rainbow tables |
| `relearn`           | reverse-engineering trainer (`tools/relearn.cpp`) |
| `malware-trainer`   | **Malware Research Lab** — สอนการ *วิเคราะห์* มัลแวร์ (static/dynamic/IOC/YARA) ด้วย sample สังเคราะห์ ไม่มีมัลแวร์จริง |
| `forensics-trainer` | **DFIR Lab** — สอน digital forensics + incident response (timeline / memory / network / disk / IR lifecycle) ด้วยเคสสังเคราะห์ |

trainer สร้างแยกได้ด้วย `make trainers`

## Build

ต้องมี `g++` (C++17) และ `make`

```bash
cd secArch
make          # build ทุก tool ไปที่ ./bin/
make netscanner   # build เฉพาะบางตัว
make check    # syntax check .cpp/.sh + ตรวจไฟล์ว่าง ก่อน commit
```

binaries ทั้งหมดจะอยู่ใน `./bin/`

## Usage

ทุก tool รองรับ `--help`:

```bash
./bin/payloadgen --help
./bin/payloadgen --xss
./bin/exploitsugg --service smb
```

## Roadmap

ดูไทม์ไลน์การพัฒนาและ next milestones ที่ [`docs/roadmap.md`](docs/roadmap.md)

## Legal & Ethical Use

SecArch มีเครื่องมือที่เป็น **dual-use** เจตนาคือการเรียนรู้และการทดสอบความปลอดภัยที่ได้รับอนุญาต

- ✅ ใช้กับระบบ/เครือข่ายของตนเอง, lab, CTF, หรือ engagement ที่มีหนังสืออนุญาต
- ❌ ห้ามใช้กับระบบที่ไม่ได้รับอนุญาต การเข้าถึงคอมพิวเตอร์โดยไม่ได้รับอนุญาตเป็นความผิดตามกฎหมาย

ผู้ใช้เป็นผู้รับผิดชอบต่อการใช้งานเครื่องมือเหล่านี้แต่เพียงผู้เดียว

## License

ดู [`LICENSE`](LICENSE)
