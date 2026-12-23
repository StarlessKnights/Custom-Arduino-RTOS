# Arduino UNO R4 WiFi RTOS

A small cooperative/preemptive RTOS written from scratch for the Arduino UNO R4 WiFi (Renesas RA4M1, ARM Cortex-M4). It runs a single demo task that prints a counter over serial.

This is also my second true embedded project!

## Hardware

- Arduino UNO R4 WiFi

## What the kernel does

- Builds an initial Cortex-M exception frame for each task and starts the first task on PSP
- Uses SysTick for 1 ms ticks and PendSV for context switches
- Saves callee-saved registers and, when needed, FPU state (`s16`–`s31`)
- Runs the highest-priority ready task (higher number wins) and round-robins equal priorities, with a kernel-owned idle task that sleeps in `wfi`
- Supports `os_delay()` and a simple mutex (`os_mutex_lock()` / `os_mutex_unlock()`) with priority inheritance
- Traps in `os_fatal()` if a task is invalid or the task table is full

Current limits:

| Item | Value |
| --- | --- |
| Max user tasks | 4 |
| Tick | 1 ms |
| Counter stack | 1024 B |
| Idle stack | 128 B |

A task that never blocks starves every lower-priority task.

## Tasks

| Task | Period | Role |
| --- | --- | --- |
| `counter` | 1000 ms | Prints an incrementing count over `Serial` at 115200 baud |

## Project layout

```text
include/          Kernel and task headers
src/os/           Kernel C++ and Cortex-M assembly
src/tasks/        Task entry points
src/main.cpp      Arduino setup: serial init, kernel start
src/tasks.cpp     Task objects and registration
tools/            compile_commands.json helper
platformio.ini    UNO R4 WiFi PlatformIO environment
```

## Build and upload

Install [PlatformIO Core](https://docs.platformio.org/en/latest/core/installation/index.html), then from the repo root:

```sh
pio run
pio run --target upload
pio device monitor
```

The default environment is `uno_r4_wifi`. Debug builds use CMSIS-DAP (`debug_tool = cmsis-dap` in `platformio.ini`).

## clangd

clangd needs a compilation database and permission to query the ARM GCC driver for system headers.

```sh
./tools/gen_compdb.sh
```

That script runs `pio run -t compiledb` and writes `compile_commands.json` in the repo root. `compile_commands.json` is gitignored because it contains machine-local toolchain paths.

VS Code and Zed are already configured to launch clangd with:

```text
--query-driver=**/.platformio/packages/toolchain-gccarmnoneeabi/bin/arm-none-eabi-*
```

That glob matches PlatformIO’s ARM toolchain without hard-coding a home directory.

## License

No license file is included yet. Until one is added, default copyright applies.
