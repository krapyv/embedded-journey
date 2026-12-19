# Notification vs semaphore benchmark

A separate minimal build to measure cycle counts of switching between task and task or ISR and task by using notification and semaphore.

## Details

Four measurements, N = 1000 each.

- Timing window: start = CYCCNT just before the give or notify; end = the first instruction after the take or wait returns.
- Receiver priority: the receiver (priority 3) is higher than the sender (priority 2).
- ISR source: EXTI4, priority 6 inside the syscall range. The interrupt is pended directly in the NVIC, no EXTI event exists, the ISR has no EXTI pending bit to clear.
- Measurement rules: record min, max and average. Subtract the cost of reading CYCCNT. Keep all results in an array and print them after the run.
- Compiler level: -O2 with `configASSERT`.
- Like-for-like: binary semaphore Give/Take vs `xTaskNotifyGiveIndexed`/`ulTaskNotifyTakeIndexed` (and `vTaskNotifyGiveIndexedFromISR`), both at index 1, `configTASK_NOTIFICATION_ARRAY_ENTRIES 2`.

## Task table

| Task | Priority |
| ---- | -------- |
| ReceiverTask | 3 |
| SenderTask | 2 |

## Predictions

| Case | Predicted (cycles) |
| ------ | ------- |
| Task -> task, semaphore | 500 |
| Task -> task, notification | 380 |
| ISR -> task, semaphore | 700 |
| ISR -> task, notification | 550 |

Calculations: With C = context switch (shared) and S = semaphore signalling: saving = 0.45 * S / (C + S) < 45 %.

## Results

Measurements: N = 1000 per case. Measurement cost = 1 cycle (subtracted). Every case had min = max = average (`{477 <repeats 1000 times>}` etc.).

| Case | Predicted | Measured | µs at 16 MHz | Jitter |
| ---- | --------- | -------- | ------------ | ------ |
| Task -> task, semaphore | 500 | 477 | 29.8 | 0|
| Task -> task, notification | 380 | 400 | 25.0 | 0 |
| ISR -> task, semaphore | 700 | 445 | 27.8 | 0 |
| ISR -> task, notification | 550, revised to 368 | 398 | 24.9 | 0 |

| Path | Notification saving |
| ---- | ------------------- |
| Task -> task | 77 cycles = 16.1% |
| ISR -> task | 47 cycles = 10.6% |

Conditions: `-O2`; `configASSERT` on, so every number includes assert overhead; 16 MHz HSI with 0 flash wait states; tick-aligned samples; no task touches the FPU.

## Window comparison

| Step | Task -> task | ISR -> task |
| ---- | ------------ | ----------- |
| Signal | give/notify, inside a critical section | FromISR give/notify |
| Request the switch | PendSV set pending | `portYIELD_FROM_ISR` -> PendSV set pending |
| Getting into PendSV | from thread mode: full stacking of 8 words onto the task's stack | tail-chain from the ISR: no unstack-and-restack between two handlers |
| PendSV body | save R4-R11 -> `vTaskSwitchContext` -> restore | same |
| Return to the receiver | unstack 8 words | same |

The ISR's exception entry happened before t0, and its transition into PendSV is actually cheaper than the task path's. The difference may be small, and ISR -> task could even come out equal to or below task -> task.

## Prediction vs result

- Task -> task; 4.6 % and 5.3 % off.
- ISR -> task semaphore missed by 33 % (700 vs 445), but the tail-chaining analysis written before flashing predicted that ISR -> task could come out at or below task -> task, and it did (445 < 477). The give is also lighter: `xSemaphoreGiveFromISR` doesn't yield inside the API and only masks with BASEPRI, with no nested critical section.
- Revised ISR notification prediction: the first revision computed 400 - 77 = 323, subtracting from a number that already contained the saving. The intended base was the ISR semaphore: 445 - 77 = 368. Measured 398: the notification saves less in the ISR path, consistent with the FromISR semaphore already being a lighter path.

## Conclusions

- The ISR path was expected to be slower because of exception overhead. It was 7% faster, because the expensive part of the exception happens before the stopwatch starts, and tail-chaining makes the switch into PendSV cheaper than from a task within the measured window.
- Zero-jitter: deterministic flash timing (0 wait states), no other interrupts in the window, tick-aligned starts (each sample starts right after a tick, so no SysTick interrupt falls inside the window), and the same kernel path every time.
- Inverting the formula: 0.45 * S = 77 -> S = approx. 171 cycles, C = approx. 306 cycles. So more than half the window is the shared context switch, which is why the published 45% becomes 16% end to end.
- The ISR path is faster than the task path for both mechanisms within the measured window.

## How to build and run

In `app_config.h` choose the `BENCH_CASE` define option:

```c
#define TASK_TASK_SEMAPHORE 1U
#define TASK_TASK_NOTIFICATION 2U
#define ISR_TASK_SEMAPHORE 3U
#define ISR_TASK_NOTIFICATION 4U

#define BENCH_CASE ISR_TASK_NOTIFICATION
```

Then execute the toolchain commands:
```bash
make clean && make all
```

Open minicom first; the results are printed once the 1000 samples finish after `c` in GDB.
```
# Check what name the UART-to-USB adapter has
ls /dev/ttyUSB* /dev/ttyACM* /dev/serial/by-id/* 2>/dev/null

# Open an UART serial communication session using minicom
minicom -D /dev/ttyUSB0 -b 115200
```

Minicom shows `max`, `min` and `average` when the run completes.

Open the new terminal window in the project directory:
```bash
# Start OpenOCD (Open On-Chip Debugger, ST-LINK bridge for GDB)
openocd -f interface/stlink.cfg -f target/stm32f4x.cfg
```

In new terminal window in the same project directory:
```bash
# Start the GNU Debugger (GDB) with the ELF
arm-none-eabi-gdb program.elf 

# Inside the GDB prompt:
# Connect to OpenOCD:
target remote :3333

# Load the code - this physically flashes the program.elf binary onto the STM32F4 chip's memory:
load

# Reset and stop the chip - this freezes the microcontroller right at its starting point
monitor reset halt

# Allow the program to run
c

# After the minicom prints the max, min and average print the array
# press Ctrl-C to halt
print result_array
```
