# SecArch Install Guide

> **สถานะ:** scripts ในคู่มือนี้ผ่านแค่ `bash -n` และการตรวจ syntax ยังไม่เคยทดสอบบน Arch Linux จริง
> และยังไม่เคย build live ISO ให้ทดสอบใน VM ก่อนใช้กับเครื่องจริง

---

## ภาพรวม

SecArch ยังไม่มี ISO ที่พร้อมใช้ วิธีติดตั้งในปัจจุบันคือติดตั้ง **Arch Linux ปกติก่อน** แล้วรัน scripts ของโปรเจกต์ทับ

## ขั้นที่ 1: ติดตั้ง Arch Linux

ติดตั้ง Arch ตาม [Installation guide](https://wiki.archlinux.org/title/Installation_guide) หรือใช้ `archinstall`
แนะนำให้ลองใน VM (VirtualBox หรือ QEMU) ก่อน

## ขั้นที่ 2: เตรียม build environment

```bash
sudo pacman -S --needed base-devel git
git clone <repo-url> secArchOS
cd secArchOS/secArch
make
```

ตรวจผล build ด้วย `make status`

## ขั้นที่ 3: ติดตั้ง desktop

ทุก script ต้องรันด้วย root, ถามยืนยันก่อนทำ (ใช้ `-y` ข้ามได้) และ backup ไฟล์ที่แก้เป็น `.bak.<timestamp>`

```bash
sudo ./desktop/setup-desktop.sh
sudo ./desktop/create-menu.sh
sudo ./desktop/custom-grub.sh
```

| Script | หน้าที่ |
|--------|--------|
| `setup-desktop.sh` | ติดตั้ง XFCE, LightDM, themes และ dotfiles (หรือใช้ `setup-i3.sh` สำหรับ i3) |
| `create-menu.sh` | สร้าง `.desktop` entries จัดหมวดหมู่ให้ tools (`--user` สำหรับเฉพาะผู้ใช้ปัจจุบัน) |
| `custom-grub.sh` | ติดตั้ง GRUB theme และ Plymouth splash |

จากนั้น reboot

## ขั้นที่ 4: ติดตั้ง security tools

```bash
sudo ./bin/install-tools --list
sudo ./bin/install-tools --category recon
```

หรือใช้ `--install-all` เพื่อติดตั้งทั้งหมด ตรวจสถานะด้วย `./bin/toolscanner --scan`

## Hardening

ดูรายละเอียดการตั้งค่าและ config ที่เกี่ยวข้องใน [`hardening.md`](hardening.md)

## Live ISO

ยังไม่พร้อมใช้งาน กำลังอยู่ใน roadmap ดูสถานะที่ [`roadmap.md`](roadmap.md)
