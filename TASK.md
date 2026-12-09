# Current task

**Goal:** publish the repository and define the path from live ISO to a real OS.

**Done:** project docs, roles, root README and LICENSE.

**Next:** boot the ISO under UEFI/KVM, test `desktop/*.sh` and `harden.sh` on a systemd host, switch to `linux-hardened`. See [roadmap](secArch/docs/roadmap.md).

**Open:** audience and first release scope in [PRD.md](PRD.md).

**Verify:** `cd secArch && make check && make all && make test-detect`
