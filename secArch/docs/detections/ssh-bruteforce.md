# Detection: SSH brute force, spraying, success after failures

Reference implementation: `loganalyzer --auth` (`tools/loganalyzer.cpp`). Portable form: `detections/sigma/ssh_bruteforce.yml`.

| Rule | ATT&CK | Fires when | Default |
|---|---|---|---|
| SSH-BRUTE-01 | T1110.001 | failed attempts from one IP inside the window reach the threshold | 10 in 300 s |
| SSH-SPRAY-01 | T1110.003 | distinct usernames failing from one IP inside the window reach the threshold | 5 in 300 s |
| SSH-SUCCESS-AFTER-FAIL-01 | T1078 | a login succeeds from an IP that had enough failures in the preceding window | 5 in 300 s |

## Data source

sshd logs at `LogLevel VERBOSE` (set by `configs/sshd_config`), read from journald on Arch:

```bash
journalctl -t sshd -t sshd-session -o short-iso --no-pager
```

OpenSSH 9.8 and later log authentication under the `sshd-session` identifier, so both tags are needed. `/var/log/auth.log` does not exist on a default Arch install; `loganalyzer` falls back to journald when the file is absent. Classic syslog and `short-iso` timestamps are both parsed. Syslog lines carry no timezone and are treated as UTC.

## What counts as a failed attempt

- `Failed <method> for [invalid user] USER from IP` (the `none` probe is ignored)
- `Invalid user USER from IP`
- `Connection closed by` or `Disconnected from authenticating user USER IP ... [preauth]`, which is what a key-only host such as a hardened SecArch logs for password guessing

Lines of one sshd process (same pid and IP) that describe the same attempt count once, so an invalid user producing `Invalid user` plus `Failed password` is one attempt.

## False positives

- Several users behind one NAT address, or an administrator mistyping a password
- Internet scanners: on a key-only host they generate preauth closures, which raise SSH-BRUTE-01 without any real credential risk. Treat SSH-SUCCESS-AFTER-FAIL-01 as the high-value signal there, because a successful publickey login after failures from the same IP suggests a stolen private key
- The owner's own scanners run in the lab

## Known limits

- Low and slow guessing slower than the threshold per window is not caught; widen `--window` to trade noise for coverage
- The source IP is whatever sshd logged; a jump host or proxy hides the real client
- An attacker with root can clear the journal first (see T1070 work planned for `antiforensics`)

## Test cases

Synthetic data in `tests/data/` (RFC 5737 addresses only). Run `make test-detect` from `secArch/`.

| Scenario in `ssh_journal.log` | Expected |
|---|---|
| 192.0.2.10, 12 attempts including `Invalid user`, `Failed none` and `Failed password` pairs | SSH-BRUTE-01 with failures=12 (no double counting) |
| 198.51.100.23, 8 usernames, one attempt each | SSH-SPRAY-01 only |
| 203.0.113.5, 7 failures then `Accepted password` | SSH-SUCCESS-AFTER-FAIL-01 |
| 198.51.100.99, 10 failures logged by `sshd-session` | SSH-BRUTE-01 |
| 192.0.2.150, 10 preauth closures | SSH-BRUTE-01 |
| 192.0.2.88, 12 failures two minutes apart | none by default, SSH-BRUTE-01 with `--window 3600` |
| 192.0.2.77, one failure then publickey login | none |

`ssh_syslog.log` covers the classic syslog format and `ssh_benign.log` must produce exit code 0.

## Not yet verified

The journald path (`--journal`, auto fallback) and the Sigma file were not run against a real system. The Sigma rules parse as YAML but have not been checked with `sigma-cli`. Verify on Arch with:

```bash
sudo ./bin/loganalyzer --auth --journal --since "24 hours ago"
sigma check detections/sigma/ssh_bruteforce.yml
```
