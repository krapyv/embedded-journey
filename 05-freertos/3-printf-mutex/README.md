# FreeRTOS Sensor Reader + CAN sensor
A FreeRTOS CAN sensor node: BMP280 readings are broadcast on CAN, and every event is logged over UART. The tasks talk to each other only through queues and semaphores. The only shared variables are single-writer and atomic-read drop counters.
SensorTask every 500 ms initiates a BMP280 measurement. When the reading completes, the measurement reading populates the Sensor mailbox (a queue with length 1) by `xQueueOverwrite`. CanTxTask uses `xQueueReceive` to extract the measurement from the mailbox. Then the measurement reading is packed into a CAN frame and loaded into TXB0. Depending on the result (sent over CAN, error etc) an event is posted to logQueue. Depending on the event.id (CAN_TX_OK, CAN_TX_ERROR, SENSOR_READ_FAIL etc) the LoggerTask formats it into a 128-byte buffer and sends it over UART.
On a button press, StatusTask posts a status event to logQueue with the number of messages waiting in logQueue and the drop counters.
It sits on top of the existing USART driver and newly created `osal_time.h` that declares `osal_get_ms()` and `osal_delay_ms()`. The FreeRTOS implementation `time_freertos.c` implements `osal_get_ms()` and `osal_delay_ms()` using `xTaskGetTickCount`/`vTaskDelay`.

## Task table

| Task | Trigger | Priority | Reads from | Writes to |
| ---- | ------- | -------- | ---------- | --------- |
| SensorTask | every 500 ms | 4 (the highest priority) | BMP280 | sensor mailbox|
| CanTxTask | mailbox | 3 | mailbox | MCP2515 TXB0, logQueue |
| LoggerTask | logQueue | 1 | logQueue | UART |
| StatusTask | button | 2 | counters | logQueue |

## Project Structure

```text
third_party/FreeRTOS-Kernel/
├── tasks.c     # Task creation, scheduling, and lifecycle management
├── list.c      # Circular, doubly linked list implementation
├── queue.c     # Inter-task communication and synchronization primitives implementation, FIFO queues
└── portable/GCC/ARM_CM4F/     # Hardware- and compiler-specific FreeRTOS port directory for ARM Cortex-M4F
    └── port.c      # Low-level hardware functions implementation: SysTick timer, PendSV and SVC interrupt handlers configuration, FPU register context saving management

2-sensor-reader-can-sender/
├── config/     # Project-specific kernel configuration
│    └── FreeRTOSConfig.h      # Kernel customization, feature inclusion/exclusion, memory and hardware settings
│
├── main.c      # Application entry point: tasks static instances and queues, tasks: vLoggerTask, vCanTxTask, vSensorTask, vStatusTask, button initialization, main initialization, PRIORITY_INVERSION_TEST (compile-time #if)
├── app_config.h    # The header file: for UART2 configuration selection option UART_MODE_TX_ISR chosen, priorities, periods, buffer sizes, queue lengths
├── sensor_reading.h    # SensorReading struct
├── log_event.h    # LogEvent struct, Event_ID enum
├── startup_stm32f411ceux.s     # Vector table definition, stack allocation, and Reset_Handler assembly
├── stm32f411.ld                # Linker script mapping text, data, and bss sections to FLASH and SRAM
├── decode_frame.py    # Python/python-can decoder for human-readable CAN frame output, prints the time since the previous frame, and flags any sequence gap
│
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

1. Semaphores:

The PA0 button ISR gives a binary semaphore to StatusTask. The `EXTI0_IRQHandler` calls `xSemaphoreGiveFromISR`. Since the PA0 button has the NVIC priority of 5U, the NVIC priority rule (numerically >= `configMAX_SYSCALL_INTERRUPT_PRIORITY`) is satisfied.

`configMAX_SYSCALL_INTERRUPT_PRIORITY 4 << (8 - configPRIO_BITS)`, where `configPRIO_BITS 4U`.
`configMAX_SYSCALL_INTERRUPT_PRIORITY` = 4 << 4 = 0x40, `EXTI0` = 5 >= 4.

* Binary semaphore: ISR only gives, StatusTask only takes:
If StatusTask gave the semaphore back, its next take would succeed immediately, so it would never block, and LoggerTask (priority 1) would starve.

EXTI0 is the only ISR that calls the FreeRTOS API, since MCP2515 interrupts are disabled.
USART TX ISR does not call any FreeRTOS API.

2. LogQueue struct size:

A queue item has one fixed size. Every item is as big as the event that needs the most arguments, even an event that uses only one.

Each event needs some numbers to describe what happened. The event ID says what happened, the arguments carry the details.

| Event | Format line | Arguments needed |
| ----- | ----------- | ---------------- |
| `EVT_CAN_TX_OK` | "CAN TX ok, seq = %lu, temp = %ld, press = %lu\r\n" | 3 |
| `EVT_CAN_TX_ERROR` | "CAN TX error, EFLG = 0x%02lX, seq = %lu\r\n" | 2 |
| `EVT_CAN_CONFIG_FAIL` | "CAN TX config fail, seq = %lu\r\n" | 1 |
| `EVT_CAN_TX_DEAD` | "CAN TX dead, seq = %lu\r\n" | 1 |
| `EVT_SENSOR_READ_FAIL` | "BMP280 read failed, err = %lu\r\n" | 1 |
| `EVT_BUTTON_STATUS` | "logQ wait = %lu, sensorTask drops = %lu, CanTxTask drops = %lu, UART TX drops = %lu\r\n" | 4 |
| `EVT_PI_RESULT` | "PI wait = %lu, lock type = %lu\r\n" | 2 |

EventID - uint8_t
arg0..3 - uint32_t
Timestamp (tick) - uint32_t

LogQueue sizeof = uint8_t + 5 * uint32_t = 1 + 5 * 4 = 1 + 20 = 21 bytes + 3 bytes of tail padding = 24 bytes.

Tail padding because uint8_t is the last member of the struct.

Text formatted only in LoggerTask.

3. LogQueue length 6:

LoggerTask normally keeps up easily (about 2 events/s arrive, and it can print far more: 11 520 B/s / ~50 B per line = 230 lines/s against 2 events/s), so the queue only has to absorb short bursts, like a CAN event plus a few button presses arriving while the lowest-priority logger is briefly preempted. Six slots (144 bytes = 24 bytes * 6) cover those bursts cheaply, anything beyond is dropped and counted by design, and the 512-byte UART buffer was then sized to hold six typical formatted lines, about four worst-case lines.

4. One owner per peripheral:

SensorTask -> I2C/BMP280, CanTxTask -> SPI/MCP2515, LoggerTask -> USART2.
No two tasks ever touch the same peripheral, so no locks are needed.

5. Fully static allocation:

`configSUPPORT_DYNAMIC_ALLOCATION 0`. No runtime heap, all RAM use is known at link time, and accidental dynamic calls don't compile.

6. Priorities:

* Sensor 4, CanTx 3, Status 2, Logger 1:
Ordered by deadline: sampling and the CAN frame have real deadlines, the status line is soft, and the log has no deadline.

* Producer above consumer (Sensor > CanTx):
Minimal sampling jitter; CanTx's CPU work is tens of µs, so the frame still leaves microseconds later.

7. SensorQueue as mailbox (length 1, `xQueueOverwrite`):

A reading is state: only the freshest matters, and losses show up as seq gaps at the receiver.

8. Log overflow: drop newest, timeout 0, per-producer drop counters.

The oldest line is usually the root cause; producers are never delayed by the logger; every loss is counted.

9. OSAL time layer (`osal_get_ms`, `osal_delay_ms`), implementation chosen by the Makefile.

Drivers don't depend on the OS; one source for bare-metal and FreeRTOS.

10. `osal_delay_ms` rounds up and adds 1 tick.

`vTaskDelay(n)` guarantees only n-1 ticks, and `pdMS_TO_TICKS` truncates.

11. RC debounce:

10 kOhms 1 % + 1 µF (τ =  10 ms), external pull-up. One edge per press. Designed for the worst-case corner (about 8-12 ms).

Measured: 
- 10 presses: 25 EXTI interrupts without RC, 10 with.

PA0 input's Schmitt-trigger hysteresis is what turns the slow RC edge into a single clean edge.

12. CAN frame: 

One TX buffer, temperature and pressure as one consistent snapshot, and a 1-byte alive counter as in real ECUs.

The single-frame sensor layout (ID 0x100, DLC 8):
- bytes 0-1  temperature int16, 0.01 degC, MSB first
- bytes 2-5  pressure uint32, Q24.8 Pa, MSB first
- byte  6    sequence counter uint8 (wraps 255 -> 0)
- byte  7    reserved (expected 0)

13. MCP2515 interrupts disabled:

TX-only with polling; the RX task deferred for the later projects.

14. CAN check-before-load, no TX interrupts:

There are 5 possible attempts of TXREQ reading. If the TXREQ is set, there is an abortion attempt by clearing TXREQ, and then blocking for 2 ms before the new `read_status` request. If after the 5th time the TXREQ is not cleared, the SPI link is dead or something else happened. The `CAN_TX_DEAD` is unrecoverable without powering the board off and back on.

15. SensorTask `xTaskDelayUntil` with a 500 ms period; resync on overrun:

Fixed release times; for sampling, missed periods are skipped, not replayed.

16. Seq assigned by SensorTask, only on successful readings:

It's assigned where the data is created, so downstream losses become visible gaps; a failed reading produces no frame (the receiver's timeout catches it).

17. Priority inversion test:

- L (low): takes a lock, busy-works for 50 ms, gives it back.
- H (high): wakes slightly after L has taken the lock, takes it, and measures how long it waited (tick before vs after the take).
- M (medium): wakes while H is blocked and busy-loops for 200 ms without touching the lock.

* Tasks:
| Task | Priority | Role |
| ---- | -------- | ---- |
| LoggerTask | 1 | prints the results |
| L | 2 | takes the lock, works ~50 ms, gives it back |
| M | 3 | wakes while H is blocked, works ~200 ms, never touches the lock |
| H | 4 | takes the lock, measures how long it waited, logs it |

L's busy-work ends after 50 ms of elapsed ticks, including time preempted.

18. SensorTask advances the BMP280 state machine itself, blocking between steps:

The I2C transfers complete in the EV/ER ISRs. SensorTask only advances the state machine: it calls `I2C_Process()` and `BMP280_Process()` in an inner loop with a 2 ms `xTaskDelayUntil` between steps, until the result is READY or FAILED. While it blocks, lower-priority tasks run, so a forced-mode measurement (about 6-8 ms) costs a few short wakeups at priority 4 instead of several milliseconds of busy CPU. The same loop runs once at startup for the chip ID and calibration reads. If init fails, every period posts `EVT_SENSOR_READ_FAIL` and no frame is sent.

2 ms is short compared with the measurement time, so the reading is late by at most one sub-period (about 2 ms), and it costs only 3-4 wakeups per reading.


## Test results

1. Binary semaphore:

| t (ms) | Running | Why |
| ------ | ------- | --- |
| 0 | L | takes the lock. starts its loop |
| 10 | H -> blocks -> L | the lock is held; no owner known, so no inheritance |
| 20 | M | M (3) > L (2), and M doesn't need the lock |
| 220 | L | M blocks; L's elapsed time is long past 50 -> exits the loop at once, gives |
| 220 | H | gets the lock -> wait = 220 - 10 = 210 |

H, the most important task, waited for M, a task that doesn't even use the resource. That's the unbounded part.

2. Mutex:

| t (ms) | Running | Why |
| ------ | ------- | --- |
| 0 | L | takes the mutex |
| 10 | H blocks -> L inherits priority 4 | the kernel knows L owns the mutex |
| 20 | still L | M (3) < L (now 4), so M stays Ready |
| 50 | L gives -> drops back to 2 -> H runs | wait = 50 - 10 = 40 |
| after H | M | runs its 200 ms afterwards |

FreeRTOS mutexes use Priority Inheritance protocol.
When H blocks on a mutex held by L, L temporarily inherits H's priority, so M can no longer preempt it. L drops back to its priority when it gives the mutex.
This limits H's wait to the length of L's critical section. It does not prevent deadlock.

3. Conclusion:

With binary semaphore, H (the most important task) waited 210 ms for M, a task that has no business with the lock. With mutex, it waited 40 ms, the remaining length of the task's critical section, which used the resource.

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

Clone the repository, navigate to the project directory, and execute the toolchain commands:

```bash
# Clean previous build artifacts and compile the firmware binary
make clean
make all

# Flash the binary to the microcontroller using ST-LINK
make flash

# Check if the CANable is seen by Linux
ip link show type can

# Configure and activate a CAN interface with the name can0 
sudo ip link set can0 up type can bitrate 500000

# use a written Python/python-can decoder to print the frames in human-readable way, print the time since the previous frame, and flag any sequence gap
python3 decode_frame.py can0

# or

# grant the file "executable" permissions
chmod +x decode_frame.py
./decode_frame.py can0
```

Expected output of decode_frame.py:
```bash
seq=242   24.22 degC   1020.27 hPa  dt= 510.7 ms
seq=243   24.22 degC   1020.21 hPa  dt= 510.8 ms
seq=244   24.22 degC   1020.21 hPa  dt= 510.9 ms
seq=245   24.22 degC   1020.25 hPa  dt= 510.5 ms
seq=246   24.21 degC   1020.18 hPa  dt= 510.4 ms
seq=247   24.22 degC   1020.21 hPa  dt= 510.3 ms
seq=248   24.21 degC   1020.20 hPa  dt= 510.6 ms
seq=249   24.21 degC   1020.20 hPa  dt= 510.5 ms
seq=250   24.22 degC   1020.24 hPa  dt= 510.5 ms
seq=251   24.20 degC   1020.17 hPa  dt= 510.5 ms
seq=252   24.22 degC   1020.18 hPa  dt= 510.5 ms
seq=253   24.21 degC   1020.23 hPa  dt= 510.5 ms
seq=254   24.22 degC   1020.18 hPa  dt= 510.5 ms
seq=255   24.22 degC   1020.21 hPa  dt= 510.4 ms
seq=  0   24.20 degC   1020.19 hPa  dt= 510.5 ms
seq=  1   24.20 degC   1020.22 hPa  dt= 510.6 ms
seq=  2   24.22 degC   1020.18 hPa  dt= 510.5 ms
seq=  3   24.22 degC   1020.18 hPa  dt= 510.6 ms
```

In new terminal window or tab:
```bash
# Check what name the UART-to-USB adapter has
ls /dev/ttyUSB* /dev/ttyACM* /dev/serial/by-id/* 2>/dev/null

# Open an UART serial communication session using minicom
minicom -D /dev/ttyUSB0 -b 115200
```

Expected output of minicom:
```bash
CAN TX ok, seq = 0, temp = 2436, press = 26330712                               
CAN TX ok, seq = 1, temp = 2437, press = 26330933                               
CAN TX ok, seq = 2, temp = 2438, press = 26332066                               
CAN TX ok, seq = 3, temp = 2438, press = 26332288                              
CAN TX ok, seq = 4, temp = 2438, press = 26330908                              
CAN TX ok, seq = 5, temp = 2436, press = 26333471                              
CAN TX ok, seq = 6, temp = 2436, press = 26331171                              
CAN TX ok, seq = 7, temp = 2436, press = 26333471                              
logQ wait = 0, sensorTask drops = 0, CanTxTask drops = 0, UART TX drops = 0     
CAN TX ok, seq = 8, temp = 2436, press = 26330712                              
CAN TX ok, seq = 9, temp = 2437, press = 26331155                              
CAN TX ok, seq = 10, temp = 2437, press = 26329775                              
CAN TX ok, seq = 11, temp = 2438, press = 26330908                              
CAN TX ok, seq = 12, temp = 2438, press = 26330908                              
CAN TX ok, seq = 13, temp = 2438, press = 26332288                              
CAN TX ok, seq = 14, temp = 2438, press = 26330687                              
CAN TX ok, seq = 15, temp = 2439, press = 26332510                              
CAN TX ok, seq = 16, temp = 2438, press = 26332288
```

## Known Limitations

1. No CAN receive path:
The node only transmits; CAN RX is not implemented. The MCP2515 RX interrupt and the ERRIF fix (clear it unconditionally) are planned for later.

2. No watchdog:
A task that hangs, or a peripheral wait without a timeout isn't detected or recovered. In this project there has already been the missing `spi_init`: the whole system went silent. The task watchdog is a futura future enhancement.

3. No end-to-end protection in the frame:
There is a seq counter but no CRC. Byte 7 is reserved for a CRC-8 that isn't implemented yet.

4. TX result known one period late:
Check-before-load detects a failed frame only when the next reading arrives (500 ms later). There's no TX complete interrupt.

5. Stack sizes are guessed:
Every task gets 1 KB. Real usage hasn't been measured, and overflow detection only checks at context switches.

6. System clock is the HSI RC oscillator:
Measured about 2 % slow (510 ms on the PC for each "500 ms"), so all MCU timing is only as accurate as an RC oscillator. HSE + PLL is a possible fix.

7. Only TXB0 is used:
One frame in flight at a time; the MCP2515's other two TX buffers and its TX priorities aren't used.
