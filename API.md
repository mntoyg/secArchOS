# API

SecArch has no network API. Its interface is the command line: every tool in `secArch/tools/` supports `--help`.

Detectors written in C++ exit `0` for no alert, `2` for an alert and `1` for an error. See [AGENTS.md](AGENTS.md).
