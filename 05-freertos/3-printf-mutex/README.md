# FreeRTOS Print Mutex
Extends the FreeRTOS CAN sensor node so that several tasks share the UART and the SPI bus, protected by mutexes.
Base system (tasks, CAN frame, queue, priorities): see the FreeRTOS Sensor Reader + CAN sensor README.

## What changed

- LoggerTask removed: every task prints directly through `log_printf()`, which is protected by a print mutex.
- `log_lock()` / `log_unlock()`: use with `log_printf_locked()` to print a multi-line block without other tasks' lines appearing in the middle.
- SPI mutex: CanTxTask and StatusTask now both access the MCP2515.
- Event group: CanTxTask sets `EVENT_GROUP_MCP_READY` or `EVENT_GROUP_MCP_FAILED` after configuration, and StatusTask waits on it with a timeout of 300 ms.
    * The bits must not be cleared on exit (`xClearOnExit = pdFALSE`), otherwise the first press would consume the state, and every later press would wrongly report "init hasn't finished".
    * 300 ms timeout wasn't derived, it only needs to be well above the worst-case MCP2515 configuration time (reset + the 2 ms OST + the register writes).
- StatusTask: 
    * adds TEC, REC and EFLG to the status block.
    * adds EXTI0 count, failed gives, SPI timeouts to the status block.
- Drop counters: each one counts log lines that task tried to print but never reached the UART. A line is dropped, and the task's own counter goes up by 1, in three places: `log_printf()` timed out, `log_lock()` timed out, `vsnprintf()` returned a negative value - a formatting error.

## Task table

| Task | Trigger | Priority | Takes | Prints |
| ---- | ------- | -------- | ---------- | --------- |
| SensorTask | 500 ms | 4 | print mutex (on failure) | on failure |
| CanTxTask | mailbox | 3 | SPI mutex, print mutex | TX result |
| StatusTask | button semaphore | 2 | SPI mutex, print mutex | TEC/REC/EFLG block |

## StatusTask's outcomes

On `EVENT_GROUP_MCP_READY`:
- take SPI mutex;
- read TEC, REC, EFLG;
- give SPI mutex;
- take print mutex via `log_lock()`;
- print three lines via `log_printf_locked()`:
    * exti0 counter, failed gives counter, spi timeout counter, tick
    * log drop CAN TX, log drop SENSOR, log drop STATUS
    * TEC, REC, EFLG
- give print mutex via `log_unlock()`.

On `EVENT_GROUP_MCP_FAILED`:
- print "MCP2515 not configured".

On timeout:
- print "MCP2515 init hasn't finished".

## Project Structure

```text
third_party/FreeRTOS-Kernel/
├── tasks.c     # Task creation, scheduling, and lifecycle management
├── list.c      # Circular, doubly linked list implementation
├── event_groups.c # Event bits for signaling between tasks
├── queue.c     # Inter-task communication and synchronization primitives implementation, FIFO queues
└── portable/GCC/ARM_CM4F/     # Hardware- and compiler-specific FreeRTOS port directory for ARM Cortex-M4F
    └── port.c      # Low-level hardware functions implementation: SysTick timer, PendSV and SVC interrupt handlers configuration, FPU register context saving management

3-printf-mutex/
├── config/     # Project-specific kernel configuration
│    └── FreeRTOSConfig.h      # Kernel customization, feature inclusion/exclusion, memory and hardware settings
│
├── main.c      # Application entry point: tasks static instances and sensor mailbox, tasks: vCanTxTask, vSensorTask, vStatusTask, button initialization, main initialization, event group, mutexes and semaphores initialization
├── app_config.h    # The header file: for UART2 configuration selection option UART_MODE_TX_ONLY chosen, priorities, periods, buffer sizes, sensor mailbox length, event group bits
├── sensor_reading.h    # SensorReading struct
├── log.c   # print mutex, static buffer, init function, print functions, `log_lock()`/`log_unlock()`
├── log.h   # Task ID enum for drop counters, timeout define, function headers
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
├── devices/bmp280 
│    ├── bmp280.h        # Device handle, state machine enums, register map, and public API signatures
│    └── bmp280.c     # BMP280 peripheral driver: state machine functions, calculation and compensation functions
├── devices/mcp2515
│    ├── mcp2515.h        # SPI instructions, CAN register addresses, state enums, and public API signatures
│    └── mcp2515.c       # MCP2515 peripheral driver: transaction, ISR and util functions
│
└── periph/     # Portable peripheral drivers
     ├── spi.c   # Register-level SPI peripheral driver: initialization and transfer functions
     ├── spi.h   # SPI_Channel_t enum for future multi-channel expansion and function headers
     ├── i2c.c      # Register-level I2C peripheral driver: EV/ER ISR logic, transaction state machine, and SWRST recovery
     ├── i2c.h      # I2C control and state enums, handler struct declaration, extern variable declaration, and function headers
     ├── uart.c      # USART2 register configuration and USART2_IRQHandler
     └── uart.h      # USART2 bit definitions, control macros, and function declarations
```

## Architecture Decisions

1. Polling TX instead of the buffered driver.

Polling made the mutex hold time a quantity we could calculate (102 * 86.8 µs) and measure (8.905 ms against 8.86 ms predicted). The cost is that every log call blocks its caller at UART speed. With a ring buffer underneath, the hold would drop to microseconds.

Polled TX means the print mutex is held for about 9 ms per line (27 ms for the status block). Durinh that time SensorTask (priority 4) can block on it, and StatusTask runs at priority 4 through inheritance. That's acceptable at a 500 ms period.

8.905 ms was measured by `DWT->CYCCNT` = 142,477 cycles, multiplied by 62.5 ns = 8.905 ms.

2. One logging module with a private mutex.

All UART output goes through `log.c`, and the mutex, buffer and drop counters are `static` there, so no other code can print around the lock.

3. Finite timeouts, sized from the worst legitimate hold.

 Every mutex take has a timeout derived from a calculation (55 ms log, 200 ms SPI), with a x2-3 margin. A timeout is a fault detector that should never fire in a healthy system, so it's generous rather than tight.

- Log:

CAN TX OK:
"CAN TX ok, seq = 10000000000, temp = 1000000000, press = 1000000000\n"

Worst case - 67-68 characters

Sensor failure :
"BMP280 read failed, err = 1000000000\n"

Worst case - 37 characters

101 + 68 + 37 = 206 * 10 * 8.68 microseconds = 17880.8 = 17.8808 ms => 2-3 times the worst case -> 18 * 3 = 54 ms + 1 tick for tick granularity -> 55 ms.

- SPI:

The SPI timeout (200 ms) was derived for an earlier design where SPI was held across a log call. It no longer is, so the real worst-case SPI wait is under 10 ms. 200 ms stays as a safe upper bound but isn't re-derived.
4. Drop and count instead of blocking or retrying.

A failed take drops the line and increments a counter for that task, plus records who held the mutex (with `xSemaphoreGetMutexHolder()`). The log itself can't report a logging failure, so the evidence is "record now, report later" through the counters and the status block.

5. `log_lock()`/`log_printf_locked()` for atomic blocks.

The status task can print several lines as one block, and `log_printf_locked()` asserts that the caller really holds the lock:
`configASSERT(xSemaphoreGetMutexHolder(...) == xTaskGetCurrentTaskHandle());`.

6. No task holds one mutex while taking another.

Each task finishes with SPI (reads into locals, gives it back) before it logs. That breaks the hold and wait condition, so a cycle like status -> SPI -> CAN TX -> log -> status can't form.

7. A static buffer formatted under the lock.

One shared 128-byte buffer saves 256 bytes compared with one buffer per task, and formatting adds almost nothing to the hold time because when a polled print returns, up to 2 bytes are still in DR and the shift register (about 174 µs), and the next format runs during that time. The mutex then protects both the buffer and the UART.

8. Event-group bits as state (READY/FAILED) with an OR wait.

Init happens inside CAN TX after the scheduler starts, so the status task must wait for it, and the bit also tells it how init ended. The bits are never cleared on exit because they describe state, and the wait has a timeout so a stuck init can't hang the button.

9. Synchronization only where the order doesn't already guarantee it.

Nothing initialized in `main()` before the scheduler needs a bit, and CAN TX already waits on the sensor queue.
- Logger: `log_init()` runs in `main()` before `vTaskStartScheduler()`, so the line order guarantees it.
- BMP280: nobody depends on it. CAN TX's `xQueueReceive(..., portMAX_DELAY)` already waits for the first reading; the queue is the synchronization.
- MCP2515: `mcp2515_configure()` runs inside CAN TX, without the SPI mutex, while the status task is already running. A press during boot could read EFLG/TEC/REC mid-configuration. That's a real race.

10. SPI locked per logical operation, never across a delay. 

Each CS-framed transaction, or a unit like load + RTS, is locked as a whole, and the mutex is given back before every `vTaskDelay`. Holding a lock while sleeping would block the other SPI user for no reason.

## Breadboard circuit

Two breadboards: 
- the first one contains the Blackpill, BMP280 and a tactile button (A).
- the second one has the TXS0108E (B).

Both breadboards have both 3.3V and 5V power rails. The breadboard B with the level shifter TXS0108E has the right power rail as 3.3 V and the left power rail as 5V (orange jumper wires).
Both ground rails of the breadboard B are also connected to the ground rails of the breadboard A (brown jumper wires).

The TXS0108E level shifter is sitting on the breadboard B straddling the separation channel. The MCP2515 module sits off-board (male pins, not breadboard-mounted) as well as the CANable USB to CAN debugger-analyzer. 

**Breadboard A:**
Rail split: right rails = 3.3V, left rails = 5V (comes from 5V pin).

BMP280 sits directly behind Black Pill. Its pins face 3.3V power rail.

- VCC is connected to the power rail (red jumper wire).
- GND is connected to the Ground rail (black jumper wire).
- CSB is connected to the power rail  (orange jumper wire). If the CSB is connected to the VDDIO (VCC), the I2C interface is active. Otherwise, if the CSB is connected to the GND (0V), the SPI interface is active. 
- SDO is connected to the GND rail (brown wire). The driver uses by default address 1110110 (0x76). 
* The driver uses by default SDA1 and SCL1:
- SDA of the BMP280 is connected to the PB7 of the Blackpill (green wire).
- SCL of the BMP280 is connected to the PB6 of the Blackpill (yellow wire).

* I2C is open-drain. The lines need pull-ups to VCC to define the idle high state. Without pull-ups configured either externally or internally, the lines float and the bus never reaches a defined idle state.
- In the breadboard circuit there were used 4.7k Ohms pull-up resistors on both SDA and SCL connected to power rails (rise time 217ns from 1000ns available).

The button placed behind the BMP280. It straddles the separation channel. 
-  The PA0 wire (purple wire) is connected to a row of the terminal 1 (faces the power rail of 3.3V).
- The GND wire (black wire) is connected to a row of the terminal 3 (diagonal from terminal 1, faces the power rail of 5V).

The PA0-terminal 1 row also has a RC filter for debouncing:
- A 10k Ohms resistor connected to the 3.3V power rail.
- 1 μF electrolytic capacitor with the longer leg in the row PA0-terminal 1 alongside the resistor and the shorter one (with the stripe) in the unused row.
- The shorter (with the stripe) leg of the capacitor shares the row with a GND wire (black wire).

RC debounce: τ ≥ 5 ms. The RC filter works if the capacitor can't recharge to the input-high threshold during a bounce gap. The contact bounces for some time after a press or release. If τ is comparable to or longer than the bounce period, the voltage stays far from the threshold until the bouncing has stopped, so you get one edge. 
Small tactile switches typically bounce for roughly 1-5 ms, so I chose the higher end as the minimum value. 

A press reads 0, since the 10 kOhm resistor is a pull-up.

* The UART to USB adapter:
- GND is connected to ground rail (black wire).
- TXD is connected to PA3 of the Blackpill (RX2) by a blue wire.
- RXD is connected to PA2 of the Blackpill (TX2) by a yellow wire.

IMPORTANT: the UART-to-USB adapter's VCC pin SHOULD be left unconnected. The Blackpill itself has the USB powering, so with the UART also having a connection to the 3.3V with the STM32, there are two power supplies with different or unregulated voltages fighting to drive the same rail. The STM32F411's 3.3V rail is being driven by its onboard regulator (fed from USB 5V -> 3.3V), and the UART adapter's VCC pin is also trying to source 3.3V onto that same rail, there are two low-impedance voltage sources both trying to set the same node - the one with a slightly higher effective voltage will attempt to push current backward into the other's regulator output. Some regulators can be damaged over time or immediately, depending on current and design margin.

**Breadboard B:**
Rail split: right rails = 3.3V, left rails = 5V. TXS0108E straddles the separation row — VA (3.3V) side faces right rails, VB (5V) side faces left rails.

TXS0108E side A faces 3.3V power rail, side B - 5V power rail.

MCP2515 VCC is connected to the 5V power rail (red wire).
MCP2515 GND is connected to the common ground rail (GND) (black wire).
MCP2515 SCK is connected to the TXS0108E B1 pin (yellow wire).
MCP2515 SI (MOSI) is connected to the TXS0108E B2 pin (green wire).

MCP2515 SO (MISO) is connected directly to STM32 PA6, bypassing the level shifter. STM32 input pins are 5V-tolerant on this line, and MISO is driven by the MCP2515 - the 3.3V STM32 receiver correctly interprets the 5V logic high.
The wire color - blue.

MCP2515 CS is connected to the TXS0108E B3 pin (white wire).
MCP2515 INT is connected to the TXS0108E B4 pin (gray wire).

STM32 PA5 (SCK) is connected to the TXS0108E A1 (yellow wire).
STM32 PA7 (MOSI) is connected to the TXS0108E A2 (green wire).
STM32 PA4 (CS) is connected to the TXS0108E A3 (white wire).
STM32 PB15 (INT) is connected to the TXS0108E A4 (gray wire). Wired, unused in this project.

TXS0108E VA (3.3V side) connected to the 3.3V power rail (red wire).
TXS0108E VB (5V side) connected to the 5V power rail (red wire).
TXS0108E GND is connected to the common ground rail (GND) (black wire).
TXS0108E OE pin is connected to 3.3V power rail (orange wire).

CAN terminates at both ends: MCP2515 shorted J1 and the CANable termination switch.
The CANable GND is connected to the common ground rail (GND) (black wire).
The CANable CAN_H and CAN_L are connected to the MCP2515 CAN_H and CAN_L respectively. The CAN_H wire is yellow, the CAN_L wire is green.

## How to run

Same as the FreeRTOS Sensor Reader + CAN sensor README.

## Known Limitations

1. Logging blocks the caller at UART speed.

With polling TX, every `log_printf()` costs the caller up to ~9 ms, plus up to 55 ms of waiting for the mutex. The consequence: a slow log call shifts CAN TX's timing enough to abort a frame. A gatekeeper task or a buffered TX would decouple the caller from the UART.

2. Not usable from ISRs.

A mutex can't be taken in an ISR, so a future CAN RX ISR would need deferred processing.

3. Long lines are truncated.

The shared buffer is 128 bytes, so anything longer is cut, including its '\n'. Nothing reports the truncation.

4. Drop counters merge two causes.

A timeout (contention or deadlock) and a negative `vsnprintf` result (a bug) increment the same counter. There's also only one shared `log_printf_holder`, so it only shows the most recent timeout of any caller.

5. The SPI timeout is outdated.

The 200 ms value came from the design where CAN TX logged while holding SPI. After the fix, the real hold is up to 10 ms (estimated), so detection is much slower than it needed.

6. Tick granularity.

All timeouts are whole ticks (1 ms). A short timeout's real length depends on where in the current tick the wait started.

7. The deadlock rule is a convention, not enforced.

"Never take a second lock while holding one" holds because the current code follows it. Nothing in the code stops a future change from breaking it.

8. Priority inheritance only bounds inversion.

A high-priority logger still waits for a full line from a low-priority holder (~9 ms measured).Inheritance stops middle-priority tasks from stretching that, but it can't shorten the hold itself.
