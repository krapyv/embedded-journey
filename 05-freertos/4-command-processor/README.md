# FreeRTOS Command Processor

A USART2 RX interrupt wakes a command task through a notification when a line is entered in the terminal. The ISR notifies on the line terminator with `xTaskNotifyIndexedFromISR`. That task parses the line, runs the command and replies. No command is lost in normal operation, and every way a command can be lost is defined and counted. The tasks keep their timing:
* Sensor/CAN: no period lost during a 136-byte burst; 0 lines dropped.

## What changed

- Base system (sensor and CAN tasks, print mutex, OSAL): see the FreeRTOS Print Mutex README.
- New: the RX ISR and its notification, the command task, the LED task, the command set.
- Reused: the RX ring buffer, the tokenizer and lookup table, the print mutex for every reply.
- The StatusTask was removed relative to the previous projects.

RX ring buffer - 1024 bytes, 1023 are usable.
Line buffer - 63 usable characters + '\0'.
 
## Command set

| Command | Min args | Max args | Description |
| ------- | -------- | -------- | ----------- |
| help | 0 | 0 | Lists all available commands |
| led | 1 | 1 | `led <half_ms>` - changes the blink half-period |
| rate | 1 | 1 | `rate <period_ms>` - changes the sensor's period |
| stats | 0 | 0 | Prints RX/line/error counters|

Accepted ranges:
1. `led` - min: 50 ms, max: 60000 ms.
2. `rate` - min: 60 ms, max: 10000 ms.

Both `led` and `rate` new values reach their tasks via `xTaskNotifyIndexed`.

SensorTask that uses `rate` value doesn't block on the notification. It looks at the notification return value once a period - pdTRUE as notification arrived, pdFALSE - no notification. The next period takes effect at the next release. 

## Notification actions
Index 0 is reserved by FreeRTOS convention for stream and message buffers. so the notifications use index 1 to prevent future collisions.
Index 1 needs `configTASK_NOTIFICATION_ARRAY_ENTRIES >= 2` in the FreeRTOSConfig.h.

When two lines arrive before the task wakes: two notifications merge into one wake up, and both lines are still processed.

1. `cmd1\r` arrives. The hook sets the LINE bit (`eSetBits`). The task is ready but hasn't run yet.
2. `cmd2\r` arrives. The hook sets the LINE bit again. ORing a bit that's already set changes nothing. The notification value doesn't record that there were two events.
3. The task wakes once. `xTaskNotifyWait` returns LINE and clears it on exit.
4. The drain loop pops until the ring buffer is empty, so it finishes `cmd1`, keeps popping, and finishes `cmd2` as well.

If the line arrives during the drain: because the bit is cleared on exit from `xTaskNotifyWait` (before draining), a new line sets it again, and the next wait returns at once, so at worst there is one wake-up that finds an empty buffer.

## Lost commands counters

1. Ring buffer overflow (>= 1024 bytes unprocessed) - ring-buffer-full counter, bad lines.

Ring-buffer-full counts bytes dropped. It is incremented in the hook (ISR), once for every byte when the rx push function returns false.
Bad lines counter counts lines rejected. It is incremented in the task, once per OVERFLOW handling (and once per too-long line).

2. Commands typed while the buffer is still full - ring-buffer-full
3. A complete line just before the overflow, in the same wake-up (OVERFLOW-first flush) - counted only as part of the overflow
4. Line longer than 63 characters - bad lines counter
5. ORE (ISR is serviced more than one character time (86.8 µs) after RXNE) - overrun counter
6. FE (corrupted byte) - frame errors counter
7. Log lock timeout - `drop[]` in the log module

## Task table

| Task | Trigger | Priority | Takes | Prints |
| ---- | ------- | -------- | ---------- | --------- |
| SensorTask | period (set by rate) | 4 | print mutex (on failure) | on failure |
| CanTxTask | mailbox | 3 | SPI mutex, print mutex | TX result |
| vToggleLed | notification (led)/timeout | 2 | - | - |
| CommandTask | ISR notification | 1 | print mutex | command result and errors |

## Project Structure

```text
third_party/FreeRTOS-Kernel/
├── tasks.c     # Task creation, scheduling, and lifecycle management
├── list.c      # Circular, doubly linked list implementation
├── queue.c     # Inter-task communication and synchronization primitives implementation, FIFO queues
└── portable/GCC/ARM_CM4F/     # Hardware- and compiler-specific FreeRTOS port directory for ARM Cortex-M4F
    └── port.c      # Low-level hardware functions implementation: SysTick timer, PendSV and SVC interrupt handlers configuration, FPU register context saving management

4-command-processor/
├── config/     # Project-specific kernel configuration
│    └── FreeRTOSConfig.h      # Kernel customization, feature inclusion/exclusion, memory and hardware settings
│
├── main.c      # Tasks (CanTx, Sensor, ToggleLed, Command), USART2 RX hook, command handlers and lookup table, initialization
├── app_config.h    # The header file: for UART2 configuration selection option UART_MODE_TX_POLL_RX_IRQ chosen, priorities, periods, buffer sizes, sensor mailbox length, led and rate limits, command task entry struct
├── sensor_reading.h    # SensorReading struct
├── log.c   # print mutex, static buffer, init function, print functions, `log_lock()`/`log_unlock()`
├── log.h   # Task ID enum for drop counters, timeout define, function headers
├── cmd_tokenizer.c # Tokenizer function implementation
├── cmd_tokenizer.h # Tokenizer Status enum and function header
├── utils.c # `parse_u32()` function implementation
├── utils.h # Function header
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
├── periph/     # Portable peripheral drivers
│    ├── spi.c   # Register-level SPI peripheral driver: initialization and transfer functions
│    ├── spi.h   # SPI_Channel_t enum for future multi-channel expansion and function headers
│    ├── i2c.c      # Register-level I2C peripheral driver: EV/ER ISR logic, transaction state machine, and SWRST recovery
│    ├── i2c.h      # I2C control and state enums, handler struct declaration, extern variable declaration, and function headers
│    ├── uart.c      # USART2 register configuration and USART2_IRQHandler
│    └── uart.h      # USART2 bit definitions, control macros, and function declarations
└── utils/ring_buffer    
     ├── ring_buffer.c   # Ring buffer initialization and control functions
     └── ring_buffer.h   # Ring buffer control struct and function declarations
```

## Architecture Decisions

1. Deferred interrupt processing.

The RXNE ISR only takes an SR snapshot, reads DR, handles ORE/FE, pushes the byte into the ring buffer and calls a hook. Everything else (assembling lines, parsing, replying) runs in the command task because the ISR must finish well within 86.8 µs; parsing and polled TX take milliseconds.

2. The driver handles hardware; the application decides what bytes mean.

The UART driver owns SR, DR, the error flags and the ring buffer, and calls an app-registered hook with `(stored, byte)`. The driver never knows the task handle. The hook is registered before `usart2_init()`.
The hook runs in ISR context, so it uses `FromISR` call and `portYIELD_FROM_ISR`.

3. Wake on the terminator, not on every byte.

About 177 wake-ups per second instead of 11,520 at full line speed. The bytes wait in the ring buffer.

4. Task notification instead of a semaphore or event group.

`eSetBits` sets LINE or OVERFLOW at index 1 (index 0 stays reserved for stream and message buffers). `xTaskNotifyWaitIndexed(0, bits, ...)` reads and clears the bits in one atomic step.

5. The notification is a wake-up signal; the ring buffer is the source of truth.

Merged notifications are safe because the task drains the buffer until it's empty. A partial line is kept between wake-ups and is never thrown away.

6. A 1024-byte lock-free SPSC ring buffer (1023 usable).

It holds a whole burst while polled TX replies fall behind the incoming bytes. Starvation by higher tasks needs about 88.9 ms, far more than they ever run.

7. Two separate overflow paths.

- Line too long (more than 63 characters): the task detects it and rejects the line at the terminator. A truncated line is never executed.
- Ring buffer full: the ISR keeps its own discard state and sends OVERFLOW at the terminator. The task flushes exactly the snapshot of the ring buffer's fill level: the number of bytes waiting (`usart2_rx_used_space()`), read once when the task starts handling OVERFLOW and before it pops anything, and handles OVERFLOW before LINE.

8. A table-driven command layer.

- The tokenizer works in place: no copies, a fixed token limit.
- The `const` command table lives in flash: name, typed handler pointer, minimum/maximum argument count, help text.
- One dispatcher prints every `ERR ...`. Handlers check values with `parse_u32` (`strtoul` with base 10 and both `endptr` checks) and return a status.

`endptr` checks:
1. No digits parsed (`endptr == str`).
2. Trailing characters (`*endptr != '\0'`).

Overflow is caught by comparing the returned result of strtoul: `(val < min) || (val > max)`.

- Token pointers are only valid until the handler returns.

9. Priorities follow deadlines.

- The command task is lowest: nothing is lost if it runs late, and it is the longest-running task.
- USART2 is at priority 5, inside the syscall range.
- CanTx is at priority 3 and Sensor is at priority 4. Sensor (4) finishes and blocks, then CanTx (3) runs; the frame leaves a few µs later, which no receiver notices.

10. Settings go to other tasks as overwrite mailboxes (`eSetValueWithOverwrite`).

- The led task uses its timeout wait as both delay and receiver, and doesn't toggle when a value arrives, so the phase doesn't invert.
- The sensor task checks its notification with a timeout of 0, so `xTaskDelayUntil` keeps its absolute schedule.
- Every limit is derived: 50-60000 ms for led, 60-10000 ms for rate. Both stay far from `portMAX_DELAY`.

50 ms min for `led` - below that, blinking is not visible for human eye, so a 1 ms half-period would cost 2000 context switches/s for nothing).

60 ms min for `rate`:
~1 ms start + 7 ms measurement + 1 ms push + 5 * (2 + 1) ms worst-case CAN TX abort/retry + ~5 ms UART log ≈ 29 ms -> x2 -> 60 ms. Deliberately pessimistic: the normal CAN path is one status read plus a 13-byte load at 2 MHz SPI, well under 1 ms. A period near a frame's own bus time would make every cycle find TXREQ set and abort.

Outside these ranges, the parser returns false and CommandTask prints error.

11. The log module is a FreeRTOS service, not a driver.

- A mutex with locked multi-line blocks.
- Inherited 55 ms timeout, about a 4-time margin (`stats`, 140 characters = approx. 12.2 ms, priority inheritance stops middle-priority tasks from stretching the wait).
- Asserts catch misuse before the scheduler starts and from ISRs.

12. Init and thread-safety rules.

- Nothing that uses kernel time runs before the scheduler, so `mcp2515_configure` runs in the CAN task.
- The hook registration happens before the scheduler starts (runtime condition, not an assert).
- Every counter has a single writer; the ISR-written ones are `static volatile uint32_t`. There is not reset command, so no second writer ever clears a counter.

## Breadboard circuit

Two breadboards: 
- the first one contains the Blackpill, BMP280 and an LED (A).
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

The red LED placed behind the BMP280. It is connected to the PA1.
- STM32F411 Pin PA1: Connected to a row sharing one terminal of a 220 Ohms Resistor.
- Resistor (Terminal 2): Connected to the Anode (longer leg) of the LED.
- LED Cathode (shorter leg): Connected to a common ground rail (by a black wire) tied directly to the GND pin of the Blackpill.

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

See the FreeRTOS Print Mutex README.

The firmware doesn't echo input. Turn on local echo in minicom (Ctrl-A, then E) to see what you type.

Minicom output example:
```text
CAN TX ok, seq = 59, temp = 2496, press = 26021351                              
> help
help  lists all available commands                                              
led  <half_ms> - changes the blink half-period                                  
rate  <period_ms> - changes the sensor's period                                 
stats  - prints RX/line/error counters                                          
CAN TX ok, seq = 60, temp = 2498, press = 26022698
> stats
RX bytes: 136                                                                   
Lines handled: 21                                                               
Overrun count: 0                                                                
Frame-error count: 0                                                            
Ring-buffer-full count: 0                                                       
Bad-line count: 0            
```

## Known Limitations

1. The system clock is the HSI, about 2% slow on this board (500 ms measures 510 ms against the PC clock). Every period is off by that much. A fix would be HSE + PLL.

2. No checksum. A plain-text protocol can't detect a demaged line. The overrun or frame-error counter increments, but the damaged line still executes if it parses: `led 2000` -> `led 200` is a valid command. Fix: CRC on each line or a framed protocol.

3. Bad lines can undercount. During one overflow, several lost lines can appear as a single bad line. Ring-buffer-full counts every dropped byte exactly.

4. A new `rate` takes effect at the next period boundary, up to one old period later (at most 10 s).

5. Polled TX keeps the command task busy for the whole reply, about 86.8 µs per character. The command task is the lowest priority, so being busy only delays itself. The real effect is that it holds the print mutex for the whole reply, so any task that logs waits up to about 12 ms during `stats`.

6. `stats` reads its counters one line at a time, so the six values aren't one atomic snapshot; a counter can change between two lines.

7. Bytes received before the scheduler starts are stored, but no notification is sent. That line is processed only after the next Enter.

8. The limitations of the the FreeRTOS Print Mutex README still apply.
