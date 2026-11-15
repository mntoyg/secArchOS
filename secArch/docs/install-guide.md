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

deploy configs จาก `configs/` เข้าระบบด้วย `harden.sh`:

```bash
sudo ./configs/harden.sh --dry-run
sudo ./configs/harden.sh
```

| ส่วน | ติดตั้งไปที่ |
|------|-------------|
| sysctl | `/etc/sysctl.d/99-secarch.conf` |
| limits | `/etc/security/limits.d/99-secarch.conf` |
| sshd | `/etc/ssh/sshd_config.d/00-secarch.conf` และ `/etc/ssh/banner` |
| pacman (ต้องใส่ `--pacman`) | `/etc/pacman.conf` |

- ไฟล์เดิมที่ถูกแทนที่จะ backup เป็น `.bak.<timestamp>`
- ถ้ายังไม่มี `authorized_keys` ของผู้ใช้ใน `/home` สคริปต์จะคง `PasswordAuthentication yes` ไว้เพื่อกันล็อกตัวเองออก เพิ่ม public key แล้วรันใหม่เพื่อปิด password login
- ถ้า `sshd -t` ไม่ผ่าน สคริปต์จะคืนค่า sshd config เดิมให้อัตโนมัติ

ดูรายละเอียดการตั้งค่าและ config ที่เกี่ยวข้องใน [`hardening.md`](hardening.md)

## Live ISO

build ISO บน Arch Linux (ต้องมี `archiso` และใช้ root) ผ่านการ build จริงใน container และ boot ทดสอบใน QEMU (ไม่มี KVM) แล้ว แต่ **ยังไม่ได้ทดสอบบน hardware จริงหรือ UEFI** ให้ทดสอบใน VM ก่อนเสมอ

live ISO เปิดเข้า XFCE โดย autologin เป็นผู้ใช้ `secarch` (ไม่มี password, `sudo` ไม่ถามรหัสผ่านเฉพาะใน live) มี NetworkManager จัดการเครือข่าย
และไม่เปิด `sshd` ไว้ (สั่ง `sudo systemctl start sshd` เองถ้าต้องการ — ตั้ง password ให้ผู้ใช้ก่อน เพราะบัญชีไม่มี password) การตั้งค่า service อยู่ที่ `iso/services.txt`

คำสั่งเดียว (รันเป็น user ปกติ จะเรียก `sudo` เฉพาะขั้นที่ต้องใช้ root; ต้องมี `base-devel` และพื้นที่ว่างอย่างน้อย 8 GB):

```bash
sudo pacman -S --needed base-devel archiso
make iso
make iso ISO_ARGS="-y --work /mnt/disk/secarch-work"
sudo ./bin/isobuilder --flash /dev/sdX
```

`make iso` = build `secarch-tools` (makepkg ห้ามรันเป็น root) → `build-pkg --add-repo` → `isobuilder --prepare` → `isobuilder --build` แล้วคืนสิทธิ์ `build/iso-out/` ให้ผู้ใช้
`ISO_ARGS` รับ `-y` (ไม่ถามยืนยัน), `--skip-pkg` (ใช้ repo เดิม), `--work <dir>` (โฟลเดอร์ทำงานของ mkarchiso ค่าเริ่มต้น `/var/tmp/secarch-work` หรือ env `SECARCH_WORK`; ชื่อโฟลเดอร์ต้องมีคำว่า `secarch` เพราะถูกลบทุกครั้งที่ build)

ถ้าต้องการแยกทีละขั้น:

```bash
./bin/build-pkg --build secarch-tools
./bin/build-pkg --add-repo secarch-tools
sudo ./bin/isobuilder --prepare
sudo ./bin/isobuilder --build
```

- `--prepare` สร้าง profile ที่ `build/iso-profile` จาก archiso `releng` แล้ว overlay ทับด้วย `iso/packages.x86_64`, `iso/airootfs/` และ dotfiles
- ถ้ามี `repo/secarch.db.tar.gz` ISO จะรวม package `secarch-tools` ด้วย
- ISO ออกที่ `build/iso-out/` (ขนาดประมาณ 2 GB) ใช้ `isobuilder --info` ดูสถานะ
- `--flash` รับเฉพาะทั้งดิสก์ที่ไม่ได้ mount และต้องพิมพ์ path อุปกรณ์ซ้ำเพื่อยืนยัน

ดูสถานะโครงการที่ [`roadmap.md`](roadmap.md)
