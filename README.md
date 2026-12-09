# secArchOS

**SecArch** is a security-focused Linux distribution built on Arch Linux. It ships a bootable XFCE live ISO, system hardening scripts and a set of native C++17 security tools.

The goal is a real, installable operating system for security work and daily use. It is **not there yet**: treat it as early development and do not use it on a machine you depend on.

## Status

| Area | State |
|------|-------|
| C++ tools and trainers | Build and answer `--help` on Ubuntu 24.04 and Arch |
| Package repository (`secarch-tools`) | Builds and installs from a local repo; signing untested |
| Hardening (`configs/harden.sh`) | Checked in an Arch container; not tested on a systemd host |
| Live ISO | Builds and boots to XFCE in QEMU (emulation only); UEFI, KVM and real hardware untested |
| Installer to disk | Not available |

Details and next milestones: [roadmap](secArch/docs/roadmap.md) (Thai).

## Quick start

Build the tools (Linux or WSL2, `g++` and `make`):

```bash
cd secArch
make
./bin/passcheck --help
```

Build the live ISO (Arch Linux with `archiso`, run as a normal user with `sudo`):

```bash
cd secArch
make iso
```

## Layout

| Path | Contents |
|------|----------|
| `secArch/tools/` | C++17 security and learning tools |
| `secArch/configs/` | Hardening configs and `harden.sh` |
| `secArch/desktop/` | Desktop setup scripts and dotfiles |
| `secArch/iso/` | Live ISO builder (archiso profile) |
| `secArch/repo/` | Package builder and PKGBUILDs |
| `secArch/detections/` | Sigma detection rules |
| `secArch/docs/` | Architecture, guides, playbooks, roadmap |

## Contributing

See [contributing](secArch/docs/contributing.md) (Thai). Rules for AI coding assistants are in [AGENTS.md](AGENTS.md).

## Authorized use only

SecArch includes dual-use security tools. Use them only on systems you own or have written permission to test. Unauthorized access to computer systems is illegal, and you are responsible for how you use these tools.

## License

[MIT](LICENSE)
