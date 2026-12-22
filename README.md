# Arduino UNO R4 WiFi RTOS

A small cooperative/preemptive RTOS written from scratch for the Arduino UNO R4 WiFi (Renesas RA4M1, ARM Cortex-M4). It runs four Modulino tasks: distance sensing, pixel output, a proximity buzzer, and on-stack telemetry.

This is also my second true embedded project!

## Hardware

- Arduino UNO R4 WiFi
- Arduino Modulino Distance
- Arduino Modulino Pixels
- Arduino Modulino Buzzer

Connect the Modulinos on the Qwiic/I2C chain. The firmware talks to them through `Arduino_Modulino`.

## What the kernel does

- Builds an initial Cortex-M exception frame for each task and starts the first task on PSP
- Uses SysTick for 1 ms ticks and PendSV for context switches
- Saves callee-saved registers and, when needed, FPU state (`s16`–`s31`)
- Round-robins ready tasks, with a kernel-owned idle task that sleeps in `wfi`
- Supports `os_delay()` and a simple mutex (`os_mutex_lock()` / `os_mutex_unlock()`)
- Traps in `os_fatal()` if a task is invalid or the task table is full

Current limits:

| Item | Value |
| --- | --- |
| Max user tasks | 4 |
| Tick | 1 ms |
| Distance / pixels / buzzer stacks | 512 B each |
| Telemetry stack | 4096 B |
| Idle stack | 128 B |

## Tasks

| Task | Period | Role |
| --- | --- | --- |
| `distance` | 50 ms | Reads Modulino Distance into `latestDistanceMm` (`-1` if no reading) |
| `pixels` | 50 ms | Maps distance to 0–8 lit pixels, green → yellow → red as the object gets closer |
| `buzzer` | varies | Beeps faster and higher as the object approaches; silent outside 1–400 mm |
| `telemetry` | 100 ms | Writes a 240-sample ring buffer of `{tick, distanceMm}` on its own stack |

I2C access is serialized with `i2cMutex`. The telemetry log is meant to be inspected from a debugger dump of the telemetry stack, not printed over serial.

## Project layout

```text
include/          Kernel and task headers
src/os/           Kernel C++ and Cortex-M assembly
src/tasks/        Task entry points
src/main.cpp      Arduino setup: Modulino init, mutex, kernel start
src/tasks.cpp     Task objects and registration
tools/            compile_commands.json helper and telemetry analyzer
platformio.ini    UNO R4 WiFi PlatformIO environment
```

## Build and upload

Install [PlatformIO Core](https://docs.platformio.org/en/latest/core/installation/index.html), then from the repo root:

```sh
pio run
pio run --target upload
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

## Telemetry analysis

After the telemetry task has been running, dump its stack from a debugger to `telemetry_stack.bin`, then:

```sh
python3 tools/analyze_telemetry.py telemetry_stack.bin
python3 tools/analyze_telemetry.py telemetry_stack.bin --csv samples.csv --plot samples.png
```

The analyzer reports stack high-water usage, finds the ring buffer, and prints distance stats. Plotting needs matplotlib:

```sh
python3 -m venv .venv
source .venv/bin/activate
pip install matplotlib
```

## License

No license file is included yet. Until one is added, default copyright applies.
