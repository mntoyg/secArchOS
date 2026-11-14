# Playbook: SSH brute force or suspicious SSH login

Trigger: `loganalyzer --auth` reports SSH-BRUTE-01, SSH-SPRAY-01 or SSH-SUCCESS-AFTER-FAIL-01. Addresses below are RFC 5737 placeholders; replace `203.0.113.5` and `alice` with the values from the alert. Run as root on the affected host.

## 1. Triage

Decide first whether this is noise (SSH-BRUTE-01 or SSH-SPRAY-01 only, no success) or a possible compromise (SSH-SUCCESS-AFTER-FAIL-01, or any success from the offending IP).

```bash
loganalyzer --auth --journal --since "24 hours ago"
journalctl -t sshd -t sshd-session --since "24 hours ago" --no-pager | grep 203.0.113.5
last -n 20
who
ss -tnp state established '( sport = :22 )'
```

Escalate to containment immediately if there is a successful login from the IP, or a successful login for an account that never uses SSH.

## 2. Containment

Block the source. The ruleset in `docs/hardening.md` accepts port 22 before any later rule, so insert the drop at the top:

```bash
nft insert rule inet filter input ip saddr 203.0.113.5 drop
```

If a login succeeded, end the session and lock the account until the investigation finishes:

```bash
loginctl list-sessions
loginctl terminate-user alice
passwd -l alice
```

Do not reboot; volatile evidence is still needed.

## 3. Evidence collection

Collect before changing anything else, and keep the files off the compromised disk when possible.

```bash
mkdir -p /root/ir-ssh && cd /root/ir-ssh
journalctl -t sshd -t sshd-session -o short-iso --no-pager > sshd.log
journalctl --since "48 hours ago" -o short-iso --no-pager > journal-48h.log
last -F > last.txt
ss -tanp > ss.txt
ps auxwf > ps.txt
ls -la /home/alice/.ssh > alice-ssh-dir.txt
sha256sum * > SHA256SUMS
```

## 4. Eradication

For each account that logged in from the offending IP:

```bash
cat /home/alice/.ssh/authorized_keys
ssh-keygen -lf /home/alice/.ssh/authorized_keys
crontab -u alice -l
ls -la /home/alice/.bashrc /home/alice/.zshrc /home/alice/.config/systemd/user
find /home/alice /tmp /var/tmp -xdev -newermt "24 hours ago" -type f
```

Remove any key you cannot attribute, then continue with the persistence checks (a dedicated playbook is planned). If the account ran commands you cannot explain, treat the host as compromised and rebuild it.

## 5. Recovery

```bash
sudo ./configs/harden.sh --dry-run
sudo ./configs/harden.sh
sshd -t && systemctl reload sshd
passwd -u alice
```

Make sure `PasswordAuthentication no` is active, which `harden.sh` only applies once an `authorized_keys` exists. Rotate the user's SSH keys and any secrets readable from that account, then monitor:

```bash
loganalyzer --auth --journal --since "1 hour ago"
```

## 6. Lessons learned

- Was password login enabled, and why? Was the account protected by a key?
- How long between the first failure and detection? Would a lower `--threshold` or `--window` have helped?
- Add the offending pattern to `tests/data` if it was not detected, then re-run `make test-detect`.
