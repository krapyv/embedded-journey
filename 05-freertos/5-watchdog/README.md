# FreeRTOS Watchdog Supervisor

The IWDG resets the MCU when any monitored part of the system stops running on time, and never resets while everything is healthy. The monitored work runs as periodic tasks, one monitored participant is a software timer, and the timeout is sized from accuracy numbers (LSI at 17 / 32 / 47 kHz).

## What changed

- Base system (sensor and CAN tasks, print mutex, OSAL, command processor): see the FreeRTOS Command Processor README.
- New: fast task (with 10 ms period), hog task (for fault command), check-ins mechanism, max and min real periods for every task, supervisor task, software timer, reset of min/max periods for all tasks after `stats` command.
- Reused: IWDG driver (with some updates), the print mutex for every reply.
- The LED task was removed relative to the previous project.
- The acceptable range of `rate` command shrank to 500 ms since the supervised window is constant and does not change.
- `configMAX_PRIORITIES` set to 6.

The CAN TX task no longer blocks on the xQueueReceive(sensorQueue, ...). Now if there is no entry in the mailbox, it sends the previous frame with status of STALE (0x01), or if there is no previous frame, then the frame filled with zeros and the status code of NO_DATA_YET (0x02) is sent.

The timer callback sets its check-in bit and toggles PC13 onboard led.

## Updated CAN frame

- TXB0:
Temperature and pressure as one consistent snapshot, and a 1-byte alive counter as in real ECUs.

The single-frame sensor layout (ID 0x100, DLC 8):
- bytes 0-1  temperature int16, 0.01 degC, MSB first
- bytes 2-5  pressure uint32, Q24.8 Pa, MSB first
- byte  6    sequence counter uint8 (wraps 255 -> 0)
- byte  7    status byte (0x00 FRESH, 0x01 STATE, 0x02 NO DATA YET)

- TXB1 (boot frame):

The single-frame boot layout (ID 0x101, DLC 1):
- byte 0  reset cause, the top byte of the `RCC->CSR` snapshot (`reset_snapshot >> 24U`), since all the reset flags sit in bits 25 to 31.

In `candump` the watchdog reset shows up as `24`, which is `IWDGRSTF` plus `PINRSTF`, meanwhile `04` is `PINRSTF` only.
Every internal reset source drives the NRST pin low, so `PINRSTF` is set on any reset.

| Bit in byte | `RCC_CSR` bit | Flag | Value |
| ----------- | ------------- | ---- | ----- |
| 2 | 26 | `PINRSTF` | 0x04 |
| 3 | 27 | `PORRSTF` | 0x08 |
| 5 | 29 | `IWDGRSTF` | 0x20 |

The reset flags are cleared with `RMVF` after reading them after boot.

`decode_frame.py` does not decode the status byte and 0x101, so use `candump` to see them.

## Project Structure

```text
third_party/FreeRTOS-Kernel/
├── tasks.c     # Task creation, scheduling, and lifecycle management
├── list.c      # Circular, doubly linked list implementation
├── event_groups.c # Event bits for signaling between tasks
├── timers.c  # Software timers
├── queue.c     # Inter-task communication and synchronization primitives implementation, FIFO queues
└── portable/GCC/ARM_CM4F/     # Hardware- and compiler-specific FreeRTOS port directory for ARM Cortex-M4F
    └── port.c      # Low-level hardware functions implementation: SysTick timer, PendSV and SVC interrupt handlers configuration, FPU register context saving management

5-watchdog/
├── config/     # Project-specific kernel configuration
│    └── FreeRTOSConfig.h      # Kernel customization, feature inclusion/exclusion, memory and hardware settings
│
├── main.c      # Tasks (Supervisor, Fast, CanTx, Sensor, Hog, Command), heartbeat timer, USART2 RX hook, command handlers and lookup table, initialization
├── app_config.h    # The header file: for UART2 configuration selection option UART_MODE_TX_POLL_RX_IRQ chosen, priorities, periods, buffer sizes, sensor mailbox length, fault and rate limits, command task entry struct, check-in bits, fault commands enum
├── sensor_reading.h    # SensorReading struct
├── startup_stm32f411ceux.s     # Vector table definition, stack allocation, and Reset_Handler assembly
├── stm32f411.ld                # Linker script mapping text, data, and bss sections to FLASH and SRAM
├── measure_lsi_frequency.py    # Python/pyserial script that times 20 consecutive watchdog resets over UART, averages the reset period, and calculates the chip's real LSI frequency from it
├── fault_test.py   # Python/pyserial fault-injection script that sends a `fault <n>` command over UART, timestamps every log line, and measures the time from the first missing check-in message to the watchdog reset
└── decode_frame.py    # Python/python-can decoder for human-readable CAN frame output, prints the time since the previous frame, and flags any sequence gap

reusable_drivers/
├── core/   # ARM Cortex-M4 and STM32F411 register definitions
│    ├── stm32f411.h     # Memory boundaries and register definitions for AHB/APB peripherals
│    └── core_cm4.h      # Register layout definitions for NVIC and SysTick architectures
│
├── osal/   # Operating System Abstraction Layer
│    ├── osal_time.h     # Time function headers
│    └── time_freertos.c      # FreeRTOS implementation of time functions
│
├── rtos/log
│    ├── log.c   # print mutex, static buffer, init function, print functions, `log_lock()`/`log_unlock()`
│    └── log.h   # Task ID enum for drop counters, timeout define, function headers
│
├── devices/led
│   ├── led.c       # Initialization and toggle functions implementation
│   └── led.h       # Struct layouts, configuration handles, and function headers
├── devices/bmp280
│    ├── bmp280.h        # Device handle, state machine enums, register map, and public API signatures
│    └── bmp280.c     # BMP280 peripheral driver: state machine functions, calculation and compensation functions
├── devices/mcp2515
│    ├── mcp2515.h        # SPI instructions, CAN register addresses, state enums, and public API signatures
│    └── mcp2515.c       # MCP2515 peripheral driver: transaction, ISR and util functions
│
├── periph/     # Portable peripheral drivers
│    ├── spi.c   # Register-level SPI peripheral driver: initialization and transfer functions
│    ├── spi.h   # SPI_Channel_t enum for future multi-channel expansion and function headers
│    ├── iwdg.c   # Independent Watchdog initialization, feed (kick), reset_cause functions
│    ├── iwdg.h   # Prescaler, command and status enums, function headers
│    ├── i2c.c      # Register-level I2C peripheral driver: EV/ER ISR logic, transaction state machine, and SWRST recovery
│    ├── i2c.h      # I2C control and state enums, handler struct declaration, extern variable declaration, and function headers
│    ├── uart.c      # USART2 register configuration and USART2_IRQHandler
│    └── uart.h      # USART2 bit definitions, control macros, and function declarations
└── utils
     ├── cmd_tokenizer.c   # Tokenizer implementation
     ├── cmd_tokenizer.h   # Status enum, line buffer define, function header
     ├── parse.c   # parse_u32 function implementation
     ├── parse.h   # parse_u32 function header
     ├── ring_buffer.c   # Ring buffer initialization and control functions
     └── ring_buffer.h   # Ring buffer control struct and function declarations
```

## Command set

| Command | Min args | Max args | Description |
| ------- | -------- | -------- | ----------- |
| help | 0 | 0 | Lists all available commands |
| fault | 1 | 1 | `fault <n> - selects the fault example` |
| rate | 1 | 1 | `rate <period_ms>` - changes the sensor's period |
| stats | 0 | 0 | Prints min/max task periods, RX/line/error counters|

Accepted ranges:
1. `rate` - min: 60 ms, max: 500 ms.

## Task table

| Task | Trigger | Priority | Takes | Prints |
| ---- | ------- | -------- | ---------- | --------- |
| SupervisorTask | period (570 ms) | 5 | print mutex (if any check-in is missing | missing check-in(s) |
| FastTask | period (10 ms) | 4 | - | - |
| SensorTask | period (set by rate) | 3 | print mutex (on failure), fault binary semaphore that no one is giving (on `fault <2>`) | on failure |
| CanTxTask | period (500 ms) | 2 | SPI mutex, print mutex | TX result |
| HogTask | notification (`fault <3>`) | 2 | - | - |
| CommandTask | ISR notification | 1 | print mutex | command result and errors |

The priorities are rate-monotonic for basic tasks:
- the shortest period - fast task (10 ms);
- the longest period - CAN task (500 ms);
- sensor task by default has a period of 100 ms, could be from 60 ms to 500 ms;
- the command task stays at the priority 1.
* SupervisorTask with the longest period 570 ms and the highest priority - an intentional exception to rate-monotonic order.

* The heartbeat timer has the period of 100 ms. 
* `configTIMER_TASK_PRIORITY` set to 1.

## Tasks real periods

At 16 MHz:

| Task | Nominal period |
| ---- | -------------- |
| Fast | 160 000 cycles |
| Sensor | 1 600 000 cycles |
| CAN | 8 000 000 cycles |

**Predictions:**
- Fast task: min - around 159 000, max - 161 000 (jitter + possible ISR preemption), no task can preempt it.
- Sensor task: min - 1 598 000, max - 1 602 000 cycles.
- CAN task: min - 7 998 000, max - 8 002 000 cycles.

The `stats` command prints:

```text
Fast period min: 159818                                                         
Fast period max: 160188                                                         
Fast overrun: 0                                                                 
CAN TX period min: 8000000                                                      
CAN TX period max: 8000000                                                      
CAN TX overrun: 0                                                               
Sensor period min: 1599965                                                      
Sensor period max: 1600055                                                      
Sensor overrun: 0
```

The second run after the min/max reset:

```text
Fast period min: 159818                                                         
Fast period max: 160188                                                         
Fast overrun: 0                                                                 
CAN TX period min: 8000000                                                      
CAN TX period max: 8000000                                                      
CAN TX overrun: 0                                                               
Sensor period min: 1599980                                                      
Sensor period max: 1600025                                                      
Sensor overrun: 0   
```
- Fast task (+-~185 cycles): at top priority, only ISRs can move it. The likely source is I2C ISRs from the sensor's 2 ms sub-loop that happen to land near a fast release.
- Sensor (+-20-55 cycles): almost nothing varies. The fast task always delays it by the same amount, and that cancels out.
- CAN (8 000 000 exactly): the fast and sensor releases happen at the same tick every time, so all the delays are constant and cancel completely.

* Cycle count can't show the HSI error. CYCCNT counts HSI cycles, so CAN measures exactly 8 000 000 cycles while the PC sees about 510 ms.

## Supervisor window

A `stats` call holds the print lock for about 33 ms that is under 55 ms `LOG_PRINTF_TAKE_TIMEOUT_MS`.

The window should be at least the longest possible gap between two check-ins from the same task. For the CAN task that gap is 500 ms plus the most that the check-in can be pushed back within one cycle.

The CAN TX check-in is at the end.

* Abort loop: up to 4 passes, and each pass can call `vTaskDelay(2 ms)`.
* SPI mutex: only the CAN task uses SPI, so its takes never wait.
* Log lines: the cycle can print one error line and later one "TX ok" line, about 7 ms each. While `stats` holds the log mutex, a line can wait up to about 33 ms for it. 

Abort loop: 4 * 2 * 2 = 16 ms worst case.
Log lines: 4.4 * 2 = 8.8 ms.

The shortest supervisor window that can never give a false "missing" verdict: 
500 ms + 33 ms + (16 ms + 8.8 ms) = 500 + 33 ms + 25 ms = 558 ms + 0.2 * 58 ms = 558 + 11.6 = 570 ms <- window, where 0.2 * 58 ms is the margin.

Notes: 
* counted one log line too many, which is fine to keep. In an abort cycle the task prints only the error line, because `abort_requested` suppresses the "TX ok" line. So one cycle prints at most one line, not two. Keeping 8.8 ms just makes the estimate safer.
* `SENSOR_MS_MAX = 500`: the sensor at 500 ms must also fit inside 570. Its extra time per cycle is the BMP280 conversion variation (about 2 ms), plus, on a failed read, one log line and up to 33 ms waiting for the log mutex. That's roughly 500 + 40, so it fits.
* Margin: applied the 20% only to the variable 58 ms, not to the 500 ms. That's defensible: the measurement showed that 500 ms is exact (8 000 000 cycles), so the only uncertainty is in the extra time.

## LSI

The inputs are a feed interval of 570 ms plus the supervisor's start-time jitter, and LSI between 17 and 47 kHz. The formula is timeout = (4 * 2^PR * (RL + 1)) / f_LSI.

The shortest timeout gives the highest LSI frequency because it is a divisor - 47 kHz.

`PR` = 4 (divider 64), `RL` = 512.

(4 * 2^4 * (512 + 1)) / (47 * 10^3) = 0.698553 s = 698 ms.

At the other end of the LSI range: (4 * 2^4 * (512 + 1)) / (17 * 10^3) = 1.9313 s.

| LSI | IWDG timeout |
| --- | ------------ |
| 47 kHz | 698 ms (shortest) |
| 32 kHz | 1026 ms (typical) |
| 17 kHz | 1931 ms (longest) |

Healthy system: the shortest timeout is 128 ms longer than the 570 ms feed interval. The margin only has to cover the supervisor starting late, so it's plenty.

* The worst-case fault reaction time: 1.9313 s + 570 ms = around 2.5 s.
- A task checks in at the start of a window, then dies.
- At the end of that window (up to 570 ms later) its bit is still set, so the supervisor feeds one last time.
- The IWDG counts down from that feed and resets up to 1931 ms later.

The supervisor notices the missing bit 570 ms after the last feed, but that adds nothing, because the countdown is already running.

A smaller `RL` wouldn't help much. The longest timeout is always 47/17 ≈ 2.8 times the shortest, and the shortest must stay above 570 ms.

- `measure_lsi_frequency.py` output:
```text
...
20 of 20
T = 1009.5 ms, f_LSI = 32522 Hz
```

The LSI runs at about 32.5 kHz, very close to the typical 32 kHz and well inside the 17-47 kHz range.
T also includes about 1-2 ms of boot and printing, but that's only around 0.2%, so it can be ignored.

## Fault command

| n | Handler | Target |
| - | ------- | ------ |
| 1 | notify fast, index 3, value 1 | spin forever, before its check-in |
| 2 | notify sensor, index 3, value 2 | take a binary semaphore that is never given, `portMAX_DELAY` |
| 3 | notify hog | hog task (priority 2, created at boot, blocked on its notification) spins forever |
| 4 | command task itself | `taskDISABLE_INTERRUPTS()` and spin |
| 5 | notify fast, index 3, value 5 | every 10th body lasts 12 ms (CYCCNT >= 192 000 from `current`), just before the check-in |

* The fault check goes right after the reset notification check, after the timestamp, so it can't disturb the period measurement.

## Fault command measurements

The supervisor's window of 570 ms is counted in HSI ticks, and the HSI is about 2% slow. The window is really about 581 ms, still well below the 698 ms minimum timeout.
The reset now comes about 427 ms after the message (1008 - 581).

*Prediction vs result:*

| Row | Prediction | Measured |
| --- | ---------- | -------- |
| 1 fast spins | I first predicted sensor, CAN, heartbeat missing; the fast task too (it spins before checking in) | fast, sensor, CAN, heartbeat missing at ~960 ms -> reset; 421 ms message -> reset; candump `101 [1] 24` |
| 2 sensor blocked | only sensor missing, CAN status 0x01 (I first wrote "100 % CPU"; a blocked task uses 0 %) | sensor missing; CAN resent seq 953 with status 0x01; reset 424 ms later |
| 3 hog at 2 | I first predicted no reset (command task has no check-in); corrected: the daemon at priority 1 is starved | heartbeat missing only, CAN kept running because time slicing shares the CPU with the hog (`configUSE_TIME_SLICING 1`); reset 422 ms later |
| 4 interrupts off | no message (the supervisor can't run), still a reset | reset 623 ms after the command (range 430-1010) |
| 5 12 ms body | 10 overruns/s, max ≈ 192 000, min ≈ 128 000 (I first used jitter-style values ~1200 / 194 000) | overruns 20 -> 146 over ~12.5 s (25 CAN frames) = 10/s; max 192 852, min 125 960; nothing missing, no reset |

All messages -> reset gaps fall within 6 ms of the 427 ms prediction.

## Architecture decisions

1. One supervisor feeds the watchdog.

The IWDG is fed only when all four participants (fast, sensor and CAN tasks, plus the heartbeat timer) have checked in. A watchdog only protects what its feed depends on.

2. Check-in at the end of each cycle.

A task checks in after its work is finished, not when it wakes up. This proves that it ran to completion.

3. Event group for the check-ins.

Setting a bit is atomic, so several tasks can share the group safely. `xEventGroupClearBits()` reads and clears in one call, so no check-in gets lost in between.

4. 570 ms supervisor window.

It covers the slowest participant (500 ms) plus the worst-case logging and CAN abort delays, with a margin. A healthy system is therefore never reported as faulty.

5. IWDG timeout sized for the full LSI range.

With prescaler 64 and reload 512, the timeout is 698 ms at 47 kHz, still longer than the window. The cost is a slower reaction at 17 kHz, up to about 2.5 s.

6. Supervisor at the highest priority (5).

It can still run and report the missing check-ins when a lower-priority task spins forever.

7. Timer daemon at the lowest application priority (1).

The heartbeat stops if any higher-priority task hogs the CPU, so it also detects CPU starvation.

8. Fault latch.

After the first missing check-in, the supervisor never feeds again, even if the task recovers. Every detected fault therefore ends in a clean reset.

9. IWDG started before the scheduler.

A hang during late init or scheduler start also causes a reset, instead of leaving the board frozen.
* No startup grace window: The first window is treated like any other. The CAN task checks in last, about 520 ms after the scheduler starts, which leaves about 50 ms of margin (estimated, not tested).

10. CAN task on its own 500 ms period.

It always sends on time and marks old data as stale instead of going silent. Receivers can tell a dead sensor from a dead ECU.

11. Overruns are counted.

One late cycle is a timing problem, not a dead task, so it shows up in `stats` without causing a reset.

## Breadboard circuit

See the FreeRTOS Command Processor README.

## How to run

See the FreeRTOS Command Processor README.

To see what is really on the CAN bus, use the `candump` command that prints every frame the CANable adapter receives.

With the CANable plugged in and connected to the bus:
```bash
sudo ip link set can0 up type can bitrate 500000
candump -t d can0
```
* `-t d`: shows the time since the previous frame, so the 500 ms period is easy to read. Use `-t a` for absolute timestamps.

The `candump` output:
```text
 (000.510064)  can0  100   [8]  09 F6 01 89 5D 49 88 00
 (000.510102)  can0  100   [8]  09 F5 01 89 5B 97 89 00
 (000.510240)  can0  100   [8]  09 F6 01 89 5C 70 8A 00
 (000.209061)  can0  101   [1]  04
 (000.510005)  can0  100   [8]  09 F6 01 89 61 D5 00 00
 (000.517165)  can0  100   [8]  09 F6 01 89 5D 49 01 00
 (000.509755)  can0  100   [8]  09 F6 01 89 59 BD 02 00
 (000.509901)  can0  100   [8]  09 F5 01 89 58 E5 03 00
```

Every reset button press gives one 0x101 frame with `04` and the first 0x100 frame follows with the counter back at 0. No frames are missing.


## Known Limitations

1. Slow fault detection.

All participants share one 570 ms window, so even a dead 10 ms task is noticed only at the end of it. From fault to reset takes up to about 1.6 s on this board, and about 2.5 s at the slowest LSI.

2. The reported task may not be the culprit.

If the fast task spins, it starves the lower-priority tasks too. Depending on the phase, the supervisor may then name only the CAN task, because the fast task had already checked in during that window.

3. Only the presence of a check-in is monitored.

The supervisor doesn't count check-ins, so a 10 ms task that runs only once per window still counts as healthy.

4. The command task isn't monitored.

It is event-driven and has no fixed period, so if it hangs without blocking the others, the watchdog doesn't react.

5. Peripheral failures don't cause a reset.

If the MCP2515 or BMP280 fails, its task keeps running and checking in. The failure is only reported, and there is no recovery until the next reset.

6. Blocking UART logging.

Log output busy-waits on the UART, so one CAN line takes about 4.4 ms and `stats` about 33 ms. The delay had to be included in the supervisor window.

7. Inaccurate system clock.

The system runs from the internal HSI, measured about 2% slow, so the 500 ms CAN period is really about 510 ms. An HSE crystal would fix it.

8. Fault details are lost on reset.

The missing check-in is only printed over UART. After the reboot, the CAN boot frame says that the watchdog fired, but not which task caused it.

9. No safe state before the reset.

The supervisor just stops feeding and waits, so the outputs are not put into a defined state first.

10. Fault commands are always compiled in.

Anyone with UART access can crash the system on purpose. A production build would have to remove them.
