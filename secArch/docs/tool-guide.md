# SecArch Tool Guide

รายการ tool ทั้งหมดและวิธีเรียกใช้ ทุก tool รองรับ `--help` ซึ่งเป็นแหล่งข้อมูลที่ตรงกับเวอร์ชันที่ build ที่สุด

```bash
cd secArch
make
./bin/<tool> --help
```

> เครื่องมือกลุ่ม security ใช้กับระบบของตนเอง, lab, CTF หรือ engagement ที่ได้รับอนุญาตเท่านั้น

---

## System & Repo

| Tool | หน้าที่ | ตัวอย่าง |
|------|--------|----------|
| `install-tools` | ติดตั้ง security tools ตาม category | `./bin/install-tools --list` |
| `toolscanner` | สแกนสถานะการติดตั้งของ tools | `./bin/toolscanner --missing` |
| `build-pkg` | package builder | `./bin/build-pkg --list` |
| `isobuilder` | สร้าง live ISO (archiso) | `sudo ./bin/isobuilder --prepare` |
| `kconfgen` | generate hardened kernel config | `./bin/kconfgen --show` |
| `thememanager` | จัดการ desktop theme | `./bin/thememanager --list` |

## Security / Pentest

| Tool | หน้าที่ |
|------|--------|
| `netscanner` | network scanner (TUI) |
| `exploitsugg` | แนะนำ exploit จากผล nmap |
| `payloadgen` | สร้าง payload template (XSS / SQLi / LFI / cmdi / revshell) |
| `hashcracker` | wrapper สำหรับ hash cracking |
| `wifidetect` | ตรวจจับ WiFi deauth |
| `passcheck` | ตรวจความแข็งแรงของรหัสผ่าน |
| `vpnmanager` | จัดการ VPN |
| `loganalyzer` | วิเคราะห์ log และตรวจ SSH brute force / spraying / success-after-failures (ดู `docs/detections/ssh-bruteforce.md`) |
| `persistwatch` | baseline และตรวจการเปลี่ยนแปลง persistence: cron, systemd, shell rc, ssh keys (ดู `docs/detections/persistence.md`) |
| `bindiff` | เปรียบเทียบ binary |
| `ssltls` | ตรวจ SSL/TLS |
| `dnsexfil` | ตรวจจับ DNS exfiltration |
| `canarytoken` | สร้าง canary token |
| `antiforensics` | ตรวจจับร่องรอย anti-forensics |
| `osinttimeline` | สร้าง OSINT timeline |

## Learning / Trainer

trainer ใช้ข้อมูลสังเคราะห์ล้วน ไม่มีมัลแวร์หรือ target จริง build เฉพาะกลุ่มนี้ด้วย `make trainers`

| Tool | หน้าที่ |
|------|--------|
| `seclearn` | สอนแนวคิด exploit framework |
| `passcrack-trainer` | สอน hashing, salting, rainbow tables |
| `relearn` | สอน reverse engineering (source: `tools/relearn.cpp`) |
| `malware-trainer` | Malware Research Lab: สอนการวิเคราะห์ด้วย sample สังเคราะห์ |
| `forensics-trainer` | DFIR Lab: สอน digital forensics และ incident response |

## ติดตั้งเข้าระบบ

```bash
sudo make install
```

binary จะถูกติดตั้งที่ `/usr/local/bin/secarch-<tool>` เช่น `secarch-passcheck`
