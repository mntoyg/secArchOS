# Playbook: suspicious persistence (cron, systemd, shell rc, SSH keys)

Trigger: `persistwatch --check` or `--scan` reports PERSIST-CRON-01, PERSIST-SYSTEMD-01, PERSIST-SHELLRC-01 or PERSIST-SSHKEY-01, or `ausearch -k secarch_cron|secarch_systemd|secarch_shellrc|secarch_sshkey` shows an unexpected write. Run as root. Paths and the user `alice` below are placeholders.

## 1. Triage

Decide whether the change is expected (package install, your own edit) or not.

```bash
persistwatch --check
pacman -Qo /etc/cron.d/evil
ausearch -k secarch_cron -i --start today
ausearch -k secarch_shellrc -i --start today
last -n 10
```

`pacman -Qo` shows whether a package owns the file. A HIGH alert (an indicator such as `pipe-to-shell` or `dev-tcp`, or a world-writable mode) or a change nobody can explain means treat it as an incident.

## 2. Containment

Disable the mechanism without deleting it, so the evidence stays intact:

```bash
mkdir -p /root/ir-persist/quarantine
chmod 000 /etc/cron.d/evil
systemctl disable --now update.service
systemctl list-timers --all
ss -tanp
```

Look for and stop processes started by the persistence item (`ps auxwf`, `ss -tanp`). If an unknown SSH key was added, remove only that line after copying the file (step 3), and review the SSH playbook for how the attacker got in. If a remote session is active, follow `playbooks/ssh-bruteforce.md` containment. Do not reboot yet.

## 3. Evidence collection

```bash
cd /root/ir-persist
persistwatch --check > persistwatch-check.txt
persistwatch --list > persistwatch-inventory.txt
cp -a /etc/cron.d quarantine/cron.d
cp -a /etc/systemd/system quarantine/systemd-system
cp -a /home/alice/.bashrc /home/alice/.zshrc /home/alice/.ssh/authorized_keys quarantine/ 2>/dev/null || true
stat /etc/cron.d/evil > stat-evil.txt
ausearch -k secarch_cron -i > audit-cron.txt
ausearch -k secarch_shellrc -i > audit-shellrc.txt
ausearch -k secarch_systemd -i > audit-systemd.txt
ausearch -k secarch_sshkey -i > audit-sshkey.txt
journalctl --since "48 hours ago" -o short-iso --no-pager > journal-48h.log
sha256sum * quarantine/* > SHA256SUMS
```

Identify the writer: the audit records carry `auid` (the original login user), `exe` and `pid`. Search the journal around the same time for the SSH login that started that session.

## 4. Eradication

- Remove the malicious cron entry, unit and its `.wants` symlink, rc line or key, then run `systemctl daemon-reload`
- Check the other three locations too; attackers often plant more than one mechanism: `persistwatch --scan`
- Check what the persistence item executed (`ExecStart=`, the cron command) and delete the payload from `/tmp`, `/dev/shm` and `/var/tmp`
- If a package-owned file was changed, reinstall the package; do not trust a modified binary
- If `root` ran attacker commands that you cannot fully account for, rebuild the host from a known-good image

## 5. Recovery

```bash
persistwatch --scan
persistwatch --baseline
sudo ./configs/harden.sh --audit
systemctl status auditd
```

Take a new baseline only after you are confident the host is clean. Rotate credentials and SSH keys of every account that was exposed on the host.

## 6. Lessons learned

- Which control would have stopped the initial access (key-only SSH, patching)?
- Did auditd and `persistwatch` both see the change, and how long did detection take?
- Add the pattern to `tests/run-detect-tests.sh` if it was missed, and extend `persistwatch` if it used an uncovered location (`at`, XDG autostart, udev, PAM)
