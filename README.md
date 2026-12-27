# System Monitor

System resource and process monitor for the [Freesbee](https://github.com/freesbee-desktop/freesbee) desktop.

![System Monitor screenshot](docs/screenshots/monitor.png)

## Features

- **Resources:** live 60-second CPU chart (overall, kernel/system, and per-core bars), load averages, memory breakdown with **ZFS ARC** separated from Active/Wired/Free memory, swap usage, live network throughput, and a file systems summary.
- **Processes:** real-time search (`Ctrl+F`), **My Processes / All** filter, sortable columns (Process, CPU %, Memory, PID), FreeBSD **Jail** column (`ki_jid` + jail name), and **End Process** (`SIGTERM`) / **Force Quit** (`SIGKILL`) with confirmation restricted to the current user's processes.
- **File Systems:** mounted ZFS datasets, UFS partitions, and tmpfs volumes with used/available space bars.
- **Native FreeBSD backend:** reads directly from `sysctl`, `kstat.zfs.misc.arcstats.size`, `getfsstat`, `getifaddrs`, and `libjail` without spawning shell tools (`ps`, `top`, `df`). Includes a Linux `/proc` backend for development and an offline `--demo` fixture.
- **Desktop integration:** built on `Freesbee.UI`, follows light and dark themes, ships with `pt_BR` translations, and opens integrated `F1` Help documentation.

## Building

### FreeBSD 15.1

```sh
pkg install cmake ninja git pkgconf qt6-base qt6-declarative qt6-tools
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
```

To build against local checkouts of Freesbee and Mahina:

```sh
cmake -B build -G Ninja \
  -DFETCHCONTENT_SOURCE_DIR_FREESBEE=/path/to/freesbee \
  -DFETCHCONTENT_SOURCE_DIR_MAHINA=/path/to/mahina
cmake --build build
```

## Usage

```sh
./build/freesbee-monitor              # Live system metrics
./build/freesbee-monitor --demo       # Deterministic FreeBSD + ZFS + jails fixture
./build/freesbee-monitor --dark       # Start in dark mode
./build/freesbee-monitor --page processes
```

## Shortcuts

- `Ctrl+1` / `Ctrl+2` / `Ctrl+3` — Switch between Resources, Processes, and File Systems
- `Ctrl+F` — Focus process filter
- `Ctrl+R` — Refresh immediately
- `Ctrl+P` — Pause or resume live updates
- `F1` — Open Help
- `Ctrl+Q` — Quit

## Security

> [!IMPORTANT]
> Please do not report security problems in public issues: email
> security@freesbee.dev instead. See [SECURITY.md](SECURITY.md).

## License

BSD-2-Clause. See [LICENSE](LICENSE).
