# SecArch System Hardening Guide

คู่มือการทำ hardening ระบบสำหรับ SecArch โดยใช้ configs และ tools ที่มีอยู่ในโปรเจกต์

## วิธีที่แนะนำ: `harden.sh`

deploy sysctl, limits และ sshd ทั้งหมดในครั้งเดียว (ถามยืนยัน, backup ไฟล์เดิมเป็น `.bak.<timestamp>`)

```bash
sudo ./configs/harden.sh --dry-run
sudo ./configs/harden.sh
sudo ./configs/harden.sh --pacman
```

- `--pacman` แทนที่ `/etc/pacman.conf` ด้วย `configs/pacman.conf` (ปิดไว้เป็นค่าเริ่มต้น)
- `--no-ssh` ข้ามส่วน sshd
- ถ้ายังไม่มี `authorized_keys` ของผู้ใช้ใน `/home` จะคง `PasswordAuthentication yes` ไว้ก่อนเพื่อไม่ให้ล็อกตัวเองออก เพิ่ม key แล้วรันใหม่เพื่อปิด password login
- ถ้าติดตั้งแพ็กเกจ `secarch-tools` แล้วเรียกได้ด้วย `sudo secarch-harden`

ส่วนด้านล่างอธิบายว่าแต่ละส่วนทำอะไร และวิธี apply เองแบบ manual

---

## Kernel Hardening

> **ทิศทางของโปรเจกต์:** ไม่ดูแล custom kernel เอง แนะนำใช้ package `linux-hardened` ของ Arch ร่วมกับ sysctl ด้านล่าง
> `kconfgen` เป็นเครื่องมือเพื่อการศึกษา (generate/เทียบ config) ไม่ใช่ขั้นตอนที่จำเป็น และ ISO ปัจจุบันยังใช้ `linux` ปกติ
> หมายเหตุ: `CONFIG_DEVKMEM` ถูกลบออกจาก kernel ตั้งแต่ 5.13 แล้ว

ใช้ `kconfgen` เพื่อ generate และเทียบ hardened kernel config

```bash
./bin/kconfgen --show
./bin/kconfgen --generate
sudo ./bin/kconfgen --apply
```

### สิ่งที่ hardened config ทำ

**Memory Protection**
- `CONFIG_RANDOMIZE_BASE` — KASLR, randomize kernel base address
- `CONFIG_RANDOMIZE_MEMORY` — randomize memory layout ทั้งหมด
- `CONFIG_STACKPROTECTOR_STRONG` — stack canaries ป้องกัน stack overflow
- `CONFIG_PAGE_TABLE_ISOLATION` — KPTI ป้องกัน Meltdown
- `CONFIG_INIT_ON_ALLOC_DEFAULT_ON` / `INIT_ON_FREE` — zero memory เพื่อป้องกัน data leak

**Access Control**
- `CONFIG_SECURITY_YAMA` — จำกัด ptrace scope
- `CONFIG_SECURITY_APPARMOR` — mandatory access control
- `CONFIG_SECCOMP` — จำกัด system calls
- `CONFIG_STRICT_KERNEL_RWX` / `STRICT_MODULE_RWX` — ป้องกัน code injection

**ปิด Dangerous Features**
- `CONFIG_KEXEC` — ปิด (ป้องกัน kernel replacement)
- `CONFIG_DEVKMEM` — ปิด (ป้องกัน memory read ผ่าน /dev/kmem)
- `CONFIG_PROC_KCORE` — ปิด
- `CONFIG_MAGIC_SYSRQ` — ปิด SysRq

---

## Sysctl Hardening

Apply ด้วย config ที่มีอยู่ใน `configs/sysctl.conf` (หรือใช้ `harden.sh`)

```bash
sudo cp configs/sysctl.conf /etc/sysctl.d/99-secarch.conf
sudo sysctl -p /etc/sysctl.d/99-secarch.conf
```

ข้อควรระวัง: `net.ipv4.ip_forward = 0` จะทำให้ Docker หรือการทำ routing/NAT ในเครื่องใช้ไม่ได้
และ `kernel.perf_event_paranoid = 3` ใช้ได้เฉพาะ kernel ที่มี patch ของ Debian/hardened (ค่าที่ไม่รองรับจะถูกเตือนตอน apply)

### สิ่งที่ sysctl ทำ

**Network**
- Reverse path filtering — ป้องกัน IP spoofing
- SYN cookies — ป้องกัน SYN flood
- ปิด ICMP redirects — ป้องกัน MITM
- ปิด source routing — ป้องกัน packet injection
- Log martian packets — บันทึก suspicious traffic

**Memory**
- `kernel.randomize_va_space = 2` — full ASLR
- `kernel.kptr_restrict = 2` — ซ่อน kernel pointers
- `kernel.dmesg_restrict = 1` — จำกัดการอ่าน dmesg

**Process**
- `kernel.yama.ptrace_scope = 1` — จำกัด ptrace
- `kernel.sysrq = 0` — ปิด magic SysRq

**Filesystem**
- `fs.protected_hardlinks` / `protected_symlinks` — ป้องกัน symlink attacks
- `fs.suid_dumpable = 0` — ปิด core dump ของ SUID binaries

---

## SSH Hardening

Apply ด้วย config ที่มีอยู่ใน `configs/sshd_config` (หรือใช้ `harden.sh`) โดยติดตั้งเป็น drop-in ไม่ทับ `/etc/ssh/sshd_config`

```bash
sudo install -m 644 configs/sshd_config /etc/ssh/sshd_config.d/00-secarch.conf
sudo install -m 644 configs/ssh_banner /etc/ssh/banner
sudo sshd -t
sudo systemctl reload sshd
```

**ก่อนปิด password login:** ต้องมี public key ใน `~/.ssh/authorized_keys` ของผู้ใช้ก่อน เพราะ config นี้ตั้ง `PasswordAuthentication no`

### สิ่งที่ sshd_config ทำ

- ปิด root login (`PermitRootLogin no`) และปิด password login (`PasswordAuthentication no`)
- จำกัด auth tries เป็น 3 ครั้ง (`MaxAuthTries 3`)
- ปิด X11/agent/TCP forwarding
- ใช้ strong ciphers เท่านั้น (AES-GCM, ChaCha20-Poly1305)
- ปิด weak key exchange algorithms
- Disconnect หลัง idle 5 นาที (`ClientAliveInterval 300`)
- Log level VERBOSE สำหรับ audit

---

## Resource Limits

Apply ด้วย `configs/limits.conf`

```bash
sudo install -m 644 configs/limits.conf /etc/security/limits.d/99-secarch.conf
```

### สิ่งที่ทำ

- ปิด core dumps ทั้งหมด (ป้องกัน sensitive data leak)
- จำกัด file descriptors ต่อ process
- จำกัด process count ต่อ user
- ปิด realtime priority สำหรับ user ทั่วไป

---

## Password & Authentication Hardening

ใช้ `passcheck` ตรวจสอบ policy และแนะนำ password ที่แข็งแกร่ง

```bash
./bin/passcheck --check <password>
./bin/passcheck --generate 20
```

แนะนำ:
- บังคับ password ยาว >= 12 ตัวอักษร
- เปิด PAM module สำหรับ password complexity (`pam_pwquality`)
- ใช้ `hashcracker --identify` ตรวจสอบว่า hash algorithm ที่ระบบใช้ปลอดภัยหรือไม่ (bcrypt/Argon2 เท่านั้น)

---

## Firewall Setup

ติดตั้งและตั้งค่า nftables (ยังไม่มี tool อัตโนมัติ ต้องตั้งค่าด้วยมือ)

```bash
sudo pacman -S nftables
sudo systemctl enable nftables
sudo systemctl start nftables
```

Basic ruleset (default deny):

```bash
sudo nft add table inet filter
sudo nft add chain inet filter input { type filter hook input priority 0 \; policy drop \; }
sudo nft add chain inet filter forward { type filter hook forward priority 0 \; policy drop \; }
sudo nft add chain inet filter output { type filter hook output priority 0 \; policy accept \; }
sudo nft add rule inet filter input ct state established,related accept
sudo nft add rule inet filter input iif lo accept
sudo nft add rule inet filter input tcp dport 22 accept
```

---

## AppArmor Setup

```bash
sudo pacman -S apparmor
sudo systemctl enable apparmor
sudo systemctl start apparmor
sudo aa-status
```

---

## Network Monitoring & Detection

ใช้ tools ที่มีในโปรเจกต์เพื่อ monitor และ detect threats ต่อเนื่อง

```bash
# ตรวจจับ WiFi deauth attacks
sudo ./bin/wifidetect --iface wlan0 --monitor

# ตรวจจับ DNS exfiltration
sudo ./bin/dnsexfil --live eth0

# วิเคราะห์ log หา brute force
sudo ./bin/loganalyzer --auth

# บันทึก baseline ของ persistence แล้วตรวจการเปลี่ยนแปลง (cron, systemd, shell rc, ssh keys)
sudo ./bin/persistwatch --baseline
sudo ./bin/persistwatch --check

# ติดตั้ง auditd rules สำหรับ persistence (ต้องมีแพ็กเกจ audit)
sudo ./configs/harden.sh --audit

# ตรวจจับ anti-forensics techniques
sudo ./bin/antiforensics --all

# audit SSL/TLS ของ services ตัวเอง
./bin/ssltls yourdomain.com --full
```

---

## Verify Hardening

เช็คว่า config ต่างๆ apply เรียบร้อยหรือยัง

```bash
# เช็ค ASLR
cat /proc/sys/kernel/randomize_va_space   # ต้องได้ 2

# เช็ค ptrace scope
cat /proc/sys/kernel/yama/ptrace_scope    # ต้องได้ 1 หรือมากกว่า

# เช็ค sysctl ทั้งหมด
sudo sysctl -a | grep -E "randomize|kptr|dmesg|ptrace|sysrq"

# เช็ค SSH config
sudo sshd -t

# เช็ค AppArmor
sudo aa-status

# เช็ค firewall
sudo nft list ruleset
```

---

## Hardening Checklist

- [ ] รัน `configs/harden.sh` (sysctl, limits, sshd) หรือ apply แต่ละไฟล์เอง
- [ ] เพิ่ม public key ให้ผู้ใช้ แล้วรัน `harden.sh` ซ้ำเพื่อปิด password login
- [ ] Apply `configs/pacman.conf` ด้วย `harden.sh --pacman` (SigLevel; BlackArch เพิ่มเองผ่าน `configs/pacman.d/blackarch.conf` ถ้าต้องการ)
- [ ] ใช้ kernel `linux-hardened` (หรือศึกษา config ด้วย `kconfgen`)
- [ ] ติดตั้งและตั้งค่า nftables firewall
- [ ] ติดตั้งและเปิด AppArmor
- [ ] ตั้งค่า fail2ban สำหรับ SSH brute force protection
- [ ] Disable unused services (`systemctl list-unit-files --state=enabled`)
- [ ] ตรวจสอบ SUID/SGID binaries ที่ไม่จำเป็น (`find / -perm -4000`)
- [ ] เปิด audit logging (`auditd`): `pacman -S audit`, `harden.sh --audit`, `systemctl enable --now auditd`
- [ ] บันทึก baseline ด้วย `persistwatch --baseline` และตรวจเป็นระยะด้วย `--check`
- [ ] ตั้งค่า automatic security updates