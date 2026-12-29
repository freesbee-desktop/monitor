# Changelog

## Unreleased

- Build: built as C++20 (C++17 before), the standard Freesbee and its apps
  follow.
- Fix: the File, View and Help menus showed no name in the menu bar, and Help
  appeared twice.

## 0.45.0

- New: first public release of System Monitor (`freesbee-monitor`):
  - Live **Resources** view with 60-second CPU chart, per-core bars, load averages, memory breakdown separating ZFS ARC from Active/Wired/Free memory, swap usage, live network throughput, and mounted file systems summary.
  - **Processes** view with real-time search (`Ctrl+F`), My Processes / All filter, sortable columns, FreeBSD Jail column, and confirmed `SIGTERM` / `SIGKILL` actions restricted to processes owned by the current user, and checked against the process start time so a reused PID is never signaled.
  - **File Systems** view listing mounted ZFS datasets, local partitions, and tmpfs volumes.
  - Native FreeBSD sampler (`sysctl`, `getfsstat`, `getifaddrs`, `libjail`), Linux `/proc` development sampler, and offline `--demo` mode.
  - Light and dark Freesbee themes, Brazilian Portuguese (`pt_BR`) translation, and `F1` Help documentation in English and Portuguese.
