# Arduino UNO R4 WiFi RTOS

A small cooperative/preemptive RTOS written from scratch for the Arduino UNO R4 WiFi (Renesas RA4M1, ARM Cortex-M4). It runs a Modulino Movement task, a servo task, and an I2C bridge task.

This is also my second true embedded project!

## Hardware

- Arduino UNO R4 WiFi
- Modulino Movement (Qwiic)
- Hobby servo with its signal wire on D9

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
| Movement and servo stacks | 1024 B |
| I2C bridge stack | 2048 B |
| I2C queue | 7 pending requests |
| Idle stack | 128 B |

A task that never blocks starves every lower-priority task.

## Tasks

| Task | Period | Role |
| --- | --- | --- |
| `i2cbridge` | On demand | Sole owner of `Wire1`; sleeps until a request arrives (priority 2) |
| `movement` | ~10 ms | Works out the tilt around the module's X axis from the gyro and accelerometer (priority 1) |
| `servo` | 10 ms | Drives the servo on D9 to match the tilt, flat = 90° (priority 1) |

## I2C and Modulino

Every I2C access goes through one first-in, first-out queue served by `i2cbridge`. Each call blocks the calling task until it is done.

- `i2c_bridge_transact()` runs a raw write, read or write-read.
- `i2c_bridge_call()` runs a function on the bridge task, where it can safely use `Wire1` or the Modulino library.
- `include/i2c/modulino.hpp` has ready-made helpers for Buttons, Joystick, Knob, Buzzer, Vibro, Pixels, both relays, Distance, Movement, Thermo, Pressure and Light. LED Matrix, Motors and Hub are not covered.

```cpp
float mm;
if (modulino_distance_read(mm) == 0) {
  // use mm
}
```

Rules and limits:

- Don't use `Wire1` or `Modulino` from any other task.
- A function passed to `i2c_bridge_call()` must not submit another request.
- Some vendor sensor drivers can retry forever if a device is unplugged mid-transfer. Tasks at priority 2 or lower would stop running.
- A busy task above priority 2 delays all I2C.

## Task timing

Wrap one iteration of a task in `os_cycle_begin()` and `os_cycle_end()`. The kernel then keeps last, min, average and max for:

- **exec:** CPU time the task used, excluding preemption and blocking
- **resp:** elapsed time from begin to end
- **period:** start to start of completed cycles

A cycle that is begun again before it ends is discarded. CPU load is recorded for every task, including idle, without any markers. Interrupt time is charged to the task it interrupts, and I2C work is charged to `i2cbridge`, not to the caller.

In GDB, halt the target and run:

```text
timing         print the table (microseconds)
timing_reset   clear the stats at the next tick, then continue
```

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
