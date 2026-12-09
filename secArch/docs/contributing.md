# Contributing to SecArch

คู่มือสำหรับผู้ร่วมพัฒนา (คนและ AI assistant) — กฎฉบับเต็มอยู่ที่ [`../../AGENTS.md`](../../AGENTS.md)
ถ้าเนื้อหาในไฟล์นี้ขัดกับ `AGENTS.md` ให้ยึด `AGENTS.md`

---

## ขอบเขต

SecArch ตั้งเป้าเป็น OS ที่ใช้งานได้จริง โดยเครื่องมือ dual-use ใช้เฉพาะ **การทดสอบที่ได้รับอนุญาต** เท่านั้น

- tool ต้องเป็น template / reference / trainer / wrapper ไม่ใช่ exploit สำเร็จรูป
- ห้าม hardcode target, IP/domain ของเหยื่อจริง หรือ credential จริง
- ห้ามมัลแวร์ที่ทำลายจริง, self-propagation และ detection-evasion เพื่อโจมตีจริง
- ทุก tool ที่เป็น offensive ต้องมีคำเตือน authorized-use
- ห้าม commit secrets (`.env`, `*.pem`, `*.key`)

ถ้า task ไหนสุ่มเสี่ยงเกินกรอบนี้ ให้หยุดแล้วถามเจ้าของโปรเจกต์ก่อน

## ตั้งค่าสภาพแวดล้อม

- build และรันจริงบน Linux หรือ WSL2 (Ubuntu 24.04 ใช้ได้) ต้องมี `g++` และ `make`
- บน Windows ใช้ g++ ได้เฉพาะ syntax check ไม่ใช่การ build

## กฎการเขียนโค้ด

**C++ (`.cpp`)**
- C++17 เท่านั้น คอมไพล์ด้วย `-std=c++17 -Wall -Wextra -O2` ใช้ standard library เป็นหลัก
- ห้ามใส่ comment
- ข้อความที่ผู้ใช้เห็นเป็นภาษาไทย (technical term และ flag เป็นอังกฤษ)
- ใช้ ANSI color constants ชุดเดิม, `print_banner()`, `--help`/`-h` และ dispatch argv ใน `main()`
- prefix ของ output: `[*]` info, `[+]` ok, `[!]` warn, `[x]` error

**Bash (`.sh`)**
- `#!/usr/bin/env bash` และ `set -euo pipefail`
- script ที่แก้ระบบต้องมี root check, `pacman` check, ถามยืนยันก่อนทำ (มี `-y` ข้ามได้) และ backup ไฟล์ที่แก้เป็น `.bak.<timestamp>`
- ต้องผ่าน `bash -n`

**Configs / dotfiles**: ไม่มี header comment เขียนเนื้อ config ตรงๆ

**ไฟล์ทั้งหมด**: ใช้ LF เท่านั้น (บังคับด้วย `.gitattributes`)

## ก่อน commit

```bash
cd secArch
make check
```

`make check` ทำ 3 อย่าง: syntax check ทุก `.cpp`, `bash -n` ทุก `.sh` และตรวจไฟล์ว่าง 0-byte
ถ้าเพิ่ม tool ใหม่ ต้องเพิ่ม target ใน `Makefile` ด้วย และทุก target ต้องมี source จริง

## Git workflow

- `git pull` ก่อนแก้ไฟล์ที่อาจมีคนอื่นแตะ
- ทำทีละ step: implement, verify, commit, push
- commit message เป็นภาษาอังกฤษ: subject สั้นแบบ imperative แล้วตามด้วย bullet รายละเอียด
- ปิดท้ายด้วยบรรทัด `Co-Authored-By:` ของ agent ที่ทำงานจริง
- repo เป็น public ห้ามมีข้อมูลส่วนตัว ห้าม force add artifacts (`bin/`, `*.iso`)
