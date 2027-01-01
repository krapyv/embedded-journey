# FreeRTOS Task Monitor

A low-priority task reports the stack usage of every task over UART, plus a hook that catches overflows. The measurements were used to give each task a justified stack size.

## What changed

- Base system (fast, sensor, CAN, supervisor and command tasks, print mutex, OSAL, command processor): see the FreeRTOS Watchdog Supervisor README.
- New: monitor task (every 5 s takes a snapshot of all tasks, prints one line per task and marks WARN above 80% peak use).
- `configMAX_PRIORITIES` was raised 6->7, all tasks moved by one priority up (Supervisor 5->6, Fast 4->5 etc) to make room for the Monitor task at priority 1.
- Software timer priority 1->2.
- Fault command and fault task from the base project are removed.
- Each task has its own fitted stack sizes.
- Two fault injections behind a compile-time switch: 
* Overflows with a fully written array.
* Array with 400 elements: writes only 10 bytes, then returns.
- `configCHECK_FOR_STACK_OVERFLOW 2U`.
- With the fault build the `MONITOR_MAX_TASKS` sized for 9 tasks.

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

6-task-monitor/
├── config/     # Project-specific kernel configuration
│    └── FreeRTOSConfig.h      # Kernel customization, feature inclusion/exclusion, memory and hardware settings
│
├── main.c      # Tasks (Supervisor, Fast, CanTx, Sensor, Command, Monitor, Test Fault), heartbeat timer, USART2 RX hook, command handlers and lookup table, initialization
├── app_config.h    # The header file: for UART2 configuration selection option UART_MODE_TX_POLL_RX_IRQ chosen, priorities, periods, buffer sizes, sensor mailbox length, rate limit, command task entry struct, check-in bits, compile-time switch fault mode, individual task stack depths
├── sensor_reading.h    # SensorReading struct
├── startup_stm32f411ceux.s     # Vector table definition, stack allocation, and Reset_Handler assembly
├── stm32f411.ld                # Linker script mapping text, data, and bss sections to FLASH and SRAM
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
| rate | 1 | 1 | `rate <period_ms>` - changes the sensor's period |
| stats | 0 | 0 | Prints min/max task periods (CYCCNT), RX/line/error counters |

## Task table

| Task | Trigger | Priority | Takes | Prints |
| ---- | ------- | -------- | ---------- | --------- |
| SupervisorTask | period (570 ms) | 6 | print mutex (if any check-in is missing) | missing check-in(s) |
| FastTask | period (10 ms) | 5 | - | - |
| SensorTask | period (set by rate) | 4 | print mutex (on failure) | on failure |
| CanTxTask | period (500 ms) | 3 | SPI mutex, print mutex | TX result |
| CommandTask | ISR notification | 2 | print mutex | command result and errors |
| MonitorTask | period (5 s) | 1 | - | usage results per stack, on error|

* Monitor task should be the least important task, so it has priority 1.
* `configTIMER_TASK_PRIORITY` changed from 1 to 2 in order to let the MonitorTask use the priority 1 by itself.


## Stack basics

1. Total usable stack size in words

Using `uxTaskGetSystemState()` we get the fields `pxTopOfStack` - the task's last saved stack pointer, and `pxEndOfStack` - the highest valid aligned address of the allocated stack buffer.
The field comments in `task.h` describe growth-independent names; on Cortex-M `pxEndOfStack` is the highest address.

The total usable stack size = `pxEndOfStack` - `pxStackBase` + 1,

where `pxStackBase` points to the lowest memory address of the allocated stack buffer and +1 is included because `pxEndOfStack` points to the last valid aligned element inside the buffer rather than one past the end.

2. Saved context of a task

* Without FPU: 8 + 9 = 17 words (68 bytes)
* With FPU: 26 + 25 = 51 words (204 bytes)

Hardware pushes the first part, PendSV the second. Seen the 17 words in the GDB dump.

## Measurements 

`uxTaskGetSystemState()` returned 8, `sizeof(TaskStatus_t)` = 44 bytes. 

* Snapshot array: 8 tasks * 44 bytes = 352 bytes = 88 words

Count all tasks, including Idle, the timer task and the monitor.

* Measurements on -O0, no commands sent:

| Task | Size | Min free | Peak used |
| ---- | ---- | -------- | --------- |
| CAN TX | 255 | 78 | 177 (69%) |
| Sensor | 256 | 117 | 139 (54%) |
| Monitor | 256 | 189 | 67 (26%) - before printing was added, 137 (54%) - with printing |
| Fast | 256 | 209 | 47 (18%) |
| Command | 255 | 218 | 37 (15%) |
| Supervisor | 255 | 220 | 35 (14%) |
| Timer | 511 | 458 | 53 (10%) |
| Idle | 512 | 489 | 23 (4%) |

* Some sizes swapped between 255 and 256 because the build moved the arrays by 4 bytes (8-byte rounding).

After that the optimization level was changed to -O2.

* Cost of the scan, and -O0 vs -O2:
CYCCNT was read just before and after `uxTaskGetSystemState()`:

| Build | Cycles | Time at 16 MHz |
| ----- | ------ | -------------- |
| -O0 | 260 775 | 16.3 ms |
| -O2 | 170 899 | 10.68 ms |

* Measurements (-O2 report):

| Task | Peak -O0 | Peak -O2 |
| ---- | -------- | -------- |
| Sensor | 139 | 45 |
| CAN TX | 177 | 139 |
| Monitor | 137 | 131 |
| Command | 37 | 44 |
| Fast | 47 | 34 |
| Timer | 53 | 33 |
| Supervisor | 35 | 32 |
| Idle | 23 | 20 |

Command went up without any commands, probably because -O2 merges small functions into a bigger one that needs more stack at once.

* Triggering the worst cases:

Sensor, Command and Supervisor call `log_printf` mostly when something goes wrong, and those paths hadn't run. Sized from normal-run reports, a task would overflow exactly when it tries to report a problem. For the Supervisor that means losing the very message you need. Command also prints in normal use (`help`, `stats`).

So there is one run with two temporary changes: 
- no `IWDG_init()`, with a power cycle, so the IWDG never starts. Otherwise the board restarts ~1 s after a missed check-in, before the 5 s report can show the new peak.
- CAN TX's check-in commented out, so the Supervisor's error path runs. CAN TX was chosen because its own peak comes from `log_printf`, not from the check-in.

| Task | Trigger |
| ---- | ------- |
| Supervisor | by itself at the first check (570 ms) |
| Command | `help`, `stats`, `rate 200`, `rate abc`, unknown command, 5+ words, a line over 64 characters |
| Sensor | pull SDA or SCL while running (not the power wire) |
| CAN TX | disconnect the bus, so the abort path runs |
| Fast, Timer, Idle | normal running |

After that it ran a few more minutes, because a peak can still grow when an interrupt lands at the deepest point.

*Prediction vs result:* Predicted ~110-140 words for the error-path tasks. 

| Task | Normal peak | Worst case |
| ---- | ----------- | ---------- |
| Sensor | 45 | 127 |
| Supervisor | 32 | 115 |
| Command | 44 | 123 |
| Monitor | 131 | 140 |
| CAN TX | 139 | 139 |

* Peak * 1.25, minimum 64: Monitor 175, CAN TX 174, Sensor 159, Command 154, Supervisor 144, Fast / Timer / Idle 64.

 Peak * 1.25 lands each task at exactly 80%, the WARN limit. The 8-byte rounding can take one more word: Supervisor at 144 may have only 143 usable, and 115/143 = 80.4% -> WARN.

One step higher:

| Task | Peak | Size | Peak % |
| ---- | ---- | ---- | ------ |
| Monitor | 140 | 192 | 73% |
| CAN TX | 139 | 192 | 72% |
| Sensor | 127 | 176 | 72% |
| Command | 123 | 176 | 70% |
| Supervisor | 115 | 160 | 72% |
| Fast, Timer, Idle | <= 34 | 64 | ≈ 50% or less |

| # | Before | After |
| - | ------ | ----- |
| Stacks in total | 2560 words | 1088 words |
| `.bss` | 14 040 B | 8152 B |
| Highest worst-case use | 69% | 72% |
| `uxTaskGetSystemState()` | 10.7 ms | 0.6 ms (9734 cycles) |

* `.bss` dropped by exactly the predicted 1472 words * 4 = 5888 bytes (14 040 - 5888 = 8152), 42% of `.bss`.
* `text` and `data` didn't change.
* The trigger run was repeated with the new sizes, and the hook was never called.
* 10.7 ms->0.6 ms: after resizing, there are 5888 fewer free bytes to walk. Additionally, the -O0/-O2 cycle counts were measured the old way, so the same interference caveat applies to them.

* What the scan measurement really measured:

The end timestamp is taken after `uxTaskGetSystemState()` resumes the scheduler. If a more urgent task became ready during the scan, it runs before CYCCNT is read. In old -O2 log, the CAN TX line always came just before the table; in the new log it comes after the first table line. That ~80-character line (`CAN TX ok, seq = 94, temp = 2456, press = 25735721, counter = 18, status = 0x00`) takes ~7 ms at 115 200 baud. 

The old scan was very probably 2-4 ms, and the rest was CAN TX printing. So the "scan > Fast period" conclusion was wrong. A time measured in a task also includes every task that interrupts it.

## Fault-test predictions vs results

* Test 1 (full overflow):
Prediction: The function has already returned when the task switch happened, so the stack pointer is back inside the stack. The 16 lowest bytes check will catch this overflow.
Results: the hook fired, `xTask` and the name both show the fault task, and the guard is damaged only at its upper end.

* Test 2 (10 bytes written, then return):
Prediction: The lowest 16 bytes of the stack would contain 0xa5 since the all elements of the `buf` are not initialized except for the elements 0 to 9 that are in the guard. The lowest 16 bytes of the stack would be unchanged.
The monitor will not print `WARN` for `FAULT_TASK`.
Results: `buf[0..9]` sit at the lowest addresses, below the stack base, inside the guard. The rest of `buf` is never written, so the 16 bytes the hook checks at the stack base stay `0xA5` and the hook doesn't fire and the hook doesn't fire..
Only the `.su` file shows the problem: `vTestFaultTask` 16 + `test_fault_func` 600 = 616 bytes, and the stack has only 512.
`test_fault_func` has exactly 600, because this function calls nothing and doesn't need to save its return address.
So the high water mark shows what was written, `.su` shows what was reserved.

## Architecture Decisions

1. The monitor has the lowest priority (1), just above Idle.

It is only a diagnostic tool, so it must never delay real work. The other tasks each moved up by one.

2. The Supervisor doesn't check the monitor. 

A late report is not a safety problem, so it shouldn't cause a watchdog reset.

3. The snapshot array is static, not on the monitor's stack.

88 words would take a third of a 256-word stack. Only one task uses the array, so there is no race condition.

4. Stack sizes come from the kernel, not from a table of `#define`s.

`configRECORD_STACK_HIGH_ADDRESS` gives the real size of every task, including Idle and the timer task. A manual table would go wrong as soon as the sizes would change.

5. The array size is passed to `uxTaskGetSystemState()`, not the number of tasks. If a task is added later, the function safely returns 0 instead of writing past the array.

6. The hook only saves data and stops.

It runs inside PendSV, where nothing can block, so `log_printf` is not allowed. Memory is already corrupted, so the program must not continue.

7. It saved both the task handle and a copy of the name.

The name can be damaged by the overflow, but the handle still identifies the task in GDB.

8. Guard buffer and victim stack are in one struct.

The guard buffer is declared before the victim stack in the struct, at the lower address. Stacks grow down, so an overflow writes below the stack buffer's lowest address.
C guarantees the order of struct members, so the overflow always lands in memory you control and can inspect.

9. A separate test task, only in the fault build.

The real tasks stay unchanged, and the normal build contains no test code. Its priority of 6 means that no other task is more urgent (the test task shares the priority 6 with the Supervisor task), so the function can return before a task switch.

10. Each task has its own stack size, based on its measured worst case.

That includes the error paths: the Supervisor needs 32 words normally, but 115 when it reports a problem.

11. Everything was measured with one optimization level (`-O2`).

Stack use changes with the compiler settings, so the sizes are only valid for that build.

## Breadboard circuit

See the FreeRTOS Command Processor README.

## How to run

See the FreeRTOS Command Processor README.

Before resizing:
```text
CAN TX ok, seq = 94, temp = 2456, press = 25735721, counter = 18, status = 0x00
MONITOR_TASK | allocated: 256, min free: 125, peak used: 131 (51%)
IDLE | allocated: 511, min free: 491, peak used: 20 (3%)
CAN_TX_TASK | allocated: 255, min free: 116, peak used: 139 (54%)
SENSOR_TASK | allocated: 256, min free: 211, peak used: 45 (17%)
FAST_TASK | allocated: 256, min free: 222, peak used: 34 (13%)
Tmr Svc | allocated: 511, min free: 478, peak used: 33 (6%)
SUPERVISOR_TASK | allocated: 255, min free: 223, peak used: 32 (12%)
COMMAND_TASK | allocated: 255, min free: 211, peak used: 44 (17%)
CAN TX ok, seq = 99, temp = 2457, press = 25734774, counter = 19, status = 0x00 
CAN TX ok, seq = 104, temp = 2457, press = 25734774, counter = 20, status = 0x00
```

## Known Limitations

1. Overflows are detected only after the damage.

The kernel checks at a task switch, so other memory may already be corrupted. Only hardware such as an MPU guard region could stop the bad write itself.

2. A large, partly used local array is not detected.

Test 2 proved it: memory was corrupted while the hook, the checked bytes and the monitor all looked fine. Only the `.su` file shows it.

3. The main stack (MSP) is not monitored.

All interrupts and the hook itself use it, but both the monitor and the kernel check only look at task stacks.

4. Without a debugger, the overflow information is lost.

The hook stops in a loop, the watchdog resets the board, and the startup code clears the globals. After the restart there is only "Watchdog reset".

5. The high water mark only covers code that really ran.

The known error paths are triggered, but untested ones could need more. The margin reduces this risk but does not remove it.

6. The sizes are only valid for this build.

Another optimization level or compiler version means measuring again.

7. Using `float` in a task needs a new measurement.

It adds up to 34 words to the saved context. Fast (peak 34) would then need about 68 words, but has only 64.

8. Timer callbacks must not call `log_printf`. 

It needs over 100 words, and the timer task has only 64.

9. The snapshot suspends the scheduler.

It's short now (about 0.6 ms), but it grows with the number of tasks and the free stack.

10. The monitor reports only every 5 s.

If the board resets within that time, as after the missed check-in, the last values are never printed.

11. `MONITOR_MAX_TASKS` must be updated by hand.

If there is a new task but the `MONITOR_MAX_TASKS` is not updated, the monitor prints an error instead of the table.
