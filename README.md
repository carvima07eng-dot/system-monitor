# System Monitor

[![Build and test](https://github.com/carvima07eng-dot/system-monitor/actions/workflows/test.yml/badge.svg)](https://github.com/carvima07eng-dot/system-monitor/actions/workflows/test.yml)

Record CPU and physical memory usage on **Windows and Linux** with a small C++20 command-line tool. It writes one row per interval to standard output, so you can save a CSV or pipe the data into another tool.

[**Explore the interactive viewer**](https://carvima07eng-dot.github.io/monitor.html) · [Download the sample data](sample.csv)

The viewer starts with a labelled simulation. Choose **Linux recording** to see the two real measurements below, or open a local CSV. The file stays in your browser.

## Example

Two samples collected on Linux ([CSV](sample.csv))

```csv
sample,cpu_pct,ram_pct,available_mib
1,17.68,15.99,8373
2,15.14,15.77,8395
```

CPU usage is the busy fraction of elapsed CPU ticks across the reported processors. RAM usage is the share of physical memory unavailable to new workloads. The last column gives available memory in whole MiB.

## Build and test

Use CMake 3.20+ with Visual Studio 2022 (Desktop development with C++) or a recent GCC.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

Record a minute of activity in PowerShell with a Visual Studio build.

```powershell
.\build\Release\monitor.exe 60 | Set-Content -Encoding utf8 session.csv
```

On Linux with a single-configuration CMake build, run `./build/monitor 60 > session.csv`.

The optional argument sets the number of samples (1–86400, default 5). Each sample waits one second plus collection time. Exit codes are 0 for success, 1 for a collection or output error and 2 for invalid arguments.

## How sampling works

[Platform adapters](monitor.cpp) collect snapshots. [Counter functions](metrics.hpp) calculate changes between them. For example, if total time increases by 100 ticks and idle time increases by 25, the interval is 75% busy. A counter reset or a zero-length interval stops collection to avoid misleading values.

| Platform | Source | Interpretation |
| --- | --- | --- |
| Windows | `GetSystemTimes`, `GlobalMemoryStatusEx` | Kernel ticks include idle time. Systems with multiple processor groups may report only the calling group. |
| Linux | `/proc/stat`, `/proc/meminfo` | I/O wait counts as idle. Containers may expose host counters. |

## Verification

[Eleven checks](tests.cpp) cover counter rollover, invalid ranges, boundaries and large values. The [CLI contract test](tests/cli.cmake) checks six invalid invocations, the CSV header, row count, sample order and percentage ranges. On Linux it also checks that a full output device returns status 1. [First successful Windows and Ubuntu run](https://github.com/carvima07eng-dot/system-monitor/actions/runs/50854488241).

This initial implementation was generated with AI assistance.
