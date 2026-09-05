# SecArch System Hardening Guide

คู่มือการทำ hardening ระบบสำหรับ SecArch โดยใช้ configs และ tools ที่มีอยู่ในโปรเจกต์

---

## Kernel Hardening

ใช้ `kconfgen` เพื่อ generate และ apply hardened kernel config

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

Apply ด้วย config ที่มีอยู่ใน `configs/sysctl.conf`

```bash
sudo cp configs/sysctl.conf /etc/sysctl.d/99-secarch.conf
sudo sysctl -p /etc/sysctl.d/99-secarch.conf
```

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

Apply ด้วย config ที่มีอยู่ใน `configs/sshd_config`

```bash
sudo cp configs/sshd_config /etc/ssh/sshd_config
sudo sshd -t
sudo systemctl restart sshd
```

### สิ่งที่ sshd_config ทำ

- ปิด root login (`PermitRootLogin no`)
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
sudo cp configs/limits.conf /etc/security/limits.conf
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

- [ ] Apply `configs/sysctl.conf`
- [ ] Apply `configs/sshd_config`
- [ ] Apply `configs/limits.conf`
- [ ] Apply `configs/pacman.conf` (BlackArch repo + SigLevel)
- [ ] Generate และ apply hardened kernel config ด้วย `kconfgen`
- [ ] ติดตั้งและตั้งค่า nftables firewall
- [ ] ติดตั้งและเปิด AppArmor
- [ ] ตั้งค่า fail2ban สำหรับ SSH brute force protection
- [ ] Disable unused services (`systemctl list-unit-files --state=enabled`)
- [ ] ตรวจสอบ SUID/SGID binaries ที่ไม่จำเป็น (`find / -perm -4000`)
- [ ] เปิด audit logging (`auditd`)
- [ ] ตั้งค่า automatic security updates