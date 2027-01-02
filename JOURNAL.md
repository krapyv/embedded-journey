# My Embedded Journey Log


> ⚠️ **Note to Readers/Recruiters:** This file is a raw, daily engineering notebook.
> I spend a strict maximum of 15-20 minutes each evening logging my raw notes, problems, and fixes. 
> The vocabulary here is informal and unpolished to maximize time spent writing actual production code.


## Overview
- Start date: April 23, 2026
- Goal: 24-month automotive embedded engineer
- Daily schedule: 4-4.5 hours (4:30 AM start)

## Completed Milestones

## Daily Log

# 202x-xx-xx

**Morning:**

**Evening:**

**Problems encountered:**
- (None today) etc

**Root cause at the register level:**
-

----------------------------------------------

# 2027-01-02

**Morning:**
- Fully derived the Week 35 project: LIN master and slave on one board.
- Learned where the CAN bit stuffing ends (after 15 CRC bits) and why EOF is out of the bit stuffing rule.

**Evening:**

**Problems encountered:**
- (None today) etc

**Root cause at the register level:**
-

# 2027-01-01

**Morning:**
- Finished the Task Monitor README.md.
- Revised out loud the CAN bit stuffing and CAN frame layout.
- Learnt about high water mark functions, array and stacks alignments, the FromISR() rule with ISRs, `__attribute__((noinline))`, full descending stacks etc.

**Afternoon:**
- Wrote a Linkedin post about the Test 2 in the Monitor Task. The Week 34 is done.
- Started learning what it is LIN communication protocol.

**Evening:**
- Finished learning about the LIN bus: frame, break, sleep, schedule table, errors etc. The practical task is next.

**Problems encountered:**
- (None today) etc

**Root cause at the register level:**
-

# 2026-12-31

**Morning:**
- Completed the JOURNAL logs for 28.12, 29.12 and 30.12.

**Evening:**
- Wrote the Task Monitor's README.md. The proofread and fixing is next.

**Problems encountered:**
- (None today) etc

**Root cause at the register level:**
-

# 2026-12-30

**Morning:**
- Implemented the Part D: right-size the stacks and measured it. The Week 34 project is done.
- Reminded myself the CAN frame layout and bit stuffing.

**Evening:**
- Started compliting the JOURNAL logs for 27.12 and 28.12.

**FreeRTOS Task Monitor - Part D: triggering the worst cases:**
*Problems encountered:* Sized from the normal -O2 report, Sensor (45 words) and Supervisor (32) looked tiny.

*Root cause:* Sensor, Command and Supervisor call `log_printf` mostly when something goes wrong, and those paths hadn't run. Sized from today's report, a task would overflow exactly when it tries to report a problem. For the Supervisor that means losing the very message you need. Command also prints in normal use (`help`, `stats`).

*Design decision:* One run with two temporary changes:
- no `IWDG_init()`, with a power cycle, so the IWDG never starts. Otherwise the board restards ~1 s after a missed check-in, before the 5 s report can show the new peak.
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

**FreeRTOS Task Monitor - Part D: new stack sizes:**
*Calculations (my first pass, peak * 1.25, minimum 64):* Monitor 175, CAN TX 174, Sensor 159, Command 154, Supervisor 144, Fast / Timer / Idle 64.

*Problems encountered:* Peak * 1.25 lands each task at exactly 80%, the WARN limit. The 8-byte rounding can take one more word: Supervisor at 144 may have only 143 usable, and 115/143 = 80.4% -> WARN.

*Fix:* One step higher:

| Task | Peak | Size | Peak % |
| ---- | ---- | ---- | ------ |
| Monitor | 140 | 192 | 73% |
| CAN TX | 139 | 192 | 72% |
| Sensor | 127 | 176 | 72% |
| Command | 123 | 176 | 70% |
| Supervisor | 115 | 160 | 72% |
| Fast, Timer, Idle | <= 34 | 64 | ≈ 50% or less |


* Each task has its own `..._TASK_STACK_DEPTH` constant, used both for its array and in `xTaskCreateStatic()`.
* `configMINIMAL_STACK_SIZE 64U`, and `configTIMER_TASK_STACK_DEPTH` stays `configMINIMAL_STACK_SIZE`, so Idle and Timer share the same 64 words legth on purpose. Both measured peaks are <= 34 words. The heartbeat callback only toggles PC13 and sets an event bit; timer callbacks must never call `log_printf`, which needs over 100 owords.
* This still leaves room for one more 8-word frame, like the monitor's.

*Measurements:*

| # | Before | After |
| - | ------ | ----- |
| Stacks in total | 2560 words | 1088 words |
| `.bss` | 14 040 B | 8152 B |
| Highest worst-case use | 69% | 72% |
| `uxTaskGetSystemState()` | 10.7 ms | 0.6 ms (9734 cycles) |

* `.bss` dropped by exactly the predicted 1472 words * 4 = 5888 bytes (14 040 - 5888 = 8152), 42% of `.bss`.
* `text` and `data` didn't change.
* The trigger run was repeated with the new sizes, and the hook was never called.

**FreeRTOS Task Monitor - Part D: what the scan measurement really measured:**
*Problems encountered:* 0.6 ms was about three times better than the ~2 ms predicted from the free bytes, and the -O2 figure of 10.7 ms had been read as "the scan is longer than Fast's 10 ms period".

*Root cause:* The end timestamp is taken after `uxTaskGetSystemState()` resumes the scheduler. If a more urgent task became ready during the scan, it runs before CYCCNT is read. In old -O2 log, the CAN TX line always came just before the table; in the new log it comes after the first table line. That ~80-character line takes ~7 ms at 115 200 baud.

# 2026-12-29

**Morning:**
- Finished Part B: an overflow hook.
- Implemented the Test 1: overflows with a fully written array. Tested it.

**Evening:**
- Implemented the Test 2: writes only 10 bytes abd then return. Tested it. The Part C: two fault injections is done.
- Finished the CAN arbitration and dominant/recessive bits reminder.

**FreeRTOS Task Monitor - Part B: overflow hook design:**
*Design decision:* The hook may only write to my own globals.
* It runs inside PendSV during a context switch.
* `log_printf` takes a mutex. Waiting means "block me and switch to another task", and that switch is done by PendSV, which can't preempt itself.
* Blocking calls are for task context only

*Problems encountered:*
- I wrote that the scheduler is suspended in the hook. It isn't: PendSV is in the middle of a switch, with BASEPRI raised.
- I said the `pcTaskName` pointer may point to unrelated memory.

*Root cause:* The kernel computes the pointer from the TCB address, so it always points to the name field. It's the characters there that can be overwritten:

```text
[ TCB: ... | name | ~40 B other fields ][ stack ]
                        <----- overflow
```

An overflow deeper than ~40 bytes reaches the name, and then a copy is garbage too. A copy only protects against damage that happens later.

*Fix:* Also save `xTask`. In GDB, `info symbol <addr>` names the TCB buffer without needing the name.

**FreeRTOS Task Monitor - Part B: overflow hook bugs:**
*Problems encountered:*
1. The first hook copied the name with `snprintf(vAppSOH_TaskName, sizeof(...), "%s", pcTaskName)`.
2. The second version added a manual copy loop, but left the `snprintf` after it, and ended with `vAppSOH_TaskName[task_loop_i] = '\0'` with the loop running to `< configMAX_TASK_NAME_LEN`.

*Root cause:*
1. The size limits only writing. `%s` keeps reading until it finds a `'\0'`, which it exactly the byte an overflow may have destroyed. `snprintf` is also heavy, runs on the unchecked MSP, and padding a `volatile` array to a `char *` parameter drops the qualifier.
2. The leftover `snprintf` overwrote the safe copy. A `for` loop that runs to the end leaves counter equal to the limit: with length 4, "ABCD" without `'\0'` ends with i = 4, one past the array. It only triggers when the name is damaged, which is exactly the case the hook exists for.

*Fix:* The final hook:
1. `taskDISABLE_INTERRUPTS()`.
2. Save `xTask` into `volatile TaskHandle_t vAppSOH_TaskHandle`.
3. Copy characters while `i < configMAX_TASK_NAME_LEN - 1` and stop at `'\0'`.
4. Write `'\0'` at index 0.
5. `for (;;)`.

With length 4: "AB\0" ends at i = 2, "ABCD" at i = 3, both inside the array. The globals are `volatile`. The normal build never calls the hook.

*Measurements:* In a long run the monitor's own peak went 131 -> 132 -> 140 with unchanged code. The last step of 8 words is one hardware exception frame without FPU: an interrupt hit at the deepest point for the first time. The high water mark can still grow after a long time, which is why a margin is needed.

**FreeRTOS Task Monitor - Part C: fault build setup:**
*Design decision:*
- `PROJECT_EXECUTION_MODE == PROJECT_EXECUTION_FAULT`, with `PROJECT_EXECUTION_FAULT_1` or `_2`, selects the test. That build has 9 tasks, so `MONITOR_MAX_TASKS` grows by one.
- Constants: `STACK_FAULT_TASK_DEPTH 128U` (its own constant; `STACK_TASK_DEPTH` stays as it is), `FAULT_TASK_GUARD_DEPTH 400U`, `FAULT_TASK_BUF_DEPTH 600U`, fills 0x11 (`buf`) and 0x5A (guard).
- The struct: `volatile uint8_t guard[400]` folowed by `StackType_t victimStack[128]`. 400 is a multiple of 4, so there's no padding.
- Its own `StaticTask_t`, kept outside the struct so nothign comes between the guard and the stack.
- The test task runs at priority 6, like the Supervisor, so nothing can preempt it mid-function. If it were switched out while SP was still below the limit, check 1 would catch test 2 and spoil the "nothing detected" result. It sleeps almost all the time, so it costs nothing.
- No `log_printf` in the test task: printing needs over 100 words, so it could overflow 128 words by itself and trigger the wrong overflow.
- Loop: `xTaskDelayUntil(10 s)`, then `test_fault_func()`. One delay is enough: on the next pass the task blocks, PendSV switches it out and the kernel checks, right after the overflow. In test 2 the 10 bytes are simply rewritten every 10 ms.

*Problems encountered:*
1. I wanted `volatile` on both the guard and the victim stack.
2. I first created the task with a separate `xTestFaultStack` and tried to assign it to `fault_injection_struct.victimStack`.

*Root cause:*
1. `volatile` helps only for memory my own C doe accesses. The guard it written in C and never read, so -O2 could drop the writes. The stack is used only through SP, and `xTaskCreateStatic()` takes a plain `StackType_t *`, so `volatile` there would only give a qualifier warning.
2. An array member can't be assigned.

*Fix:*
1. `volatile` only on the guard member, and on `buf`.
2. Pass `fault_injection_struct.victimStack` straight to `xTaskCreateStatic()`; the kernel fills it with 0xA5. The struct is `static` at file level: inside `main()` it would live on the MSP, which interrupt reuse after the scheduler starts. The guard is filled in `main()` before the scheduler, with `uint32_t` loop counters (a `uint8_t` would wrap at 255 and never reach 400).

*Verification (before the 10 s ran out):* `print/x fault_injection_struct.guard = {0x5a <repeats 400 times>}`, and `&victimStack[0] - &guard[0]` = 400 bytes.

**FreeRTOS Task Monitor - Part C test 1: fully written buf[600]:**
*Prediction vs result:*
- Predicted: the function has already returned at the switch, so the saved SP is back inside the stack. The first method-2 check (SP) sees nothing, and the 16-lowest-bytes check catches it.
- Result: the hook breakpoint hit with `xTask=0x20003ad0 <xTestFaultTaskBuffer>` and `pcTaskName="FAULT_TASK"`.`info sysmbol xTask` gave `xTestFaultTaskBuffer in section .bss`.

*Measurements:*
- The guard had 0x5A at 0-287 and 0x11 at 288-399, 112 bytes.
- `victimStack[0..100]` = 0x11111111, followed by the saved context:

| Words | Content |
| ----- | ------- |
| 0x200005CC ... 0xA5A5A5A5 (8) | R4-R11, saved by PendSV |
| 0xFFFFFFFD (1) | EXC_RETURN |
| 0x0 ... 0x61000000 | R0-R3, R12, LR, PC, xPSR (hardware frame) |

The context starts at `victimStack[101`, well above the limit, which confirms that only the 16-byte check fired. 0x4E20 = 20 000 is most likely `xLastWakeTime`: the check came when the task started its second 10 s delay.

*Calculations:* 112 bytes outside the stack -> 600 - 112 = 488 inside -> 512 - 488 = 24 bytes already used before the call (a guess of 40 on paper). The stack shows only 101 words (404 B) of 0x11, because after the return `xTaskDelayUntil()` and the 17-word context reused the upper part: 404 + 21 * 4 = 488.

*Problems encountered:*
- I wrote that `buf` "grew over the top of the stack". It crossed the bottom, the lowest address.
- I was confused about why the 24 used bytes sit at the high end.

*Root cause:* Two directions. The stack places each new block high -> low: SP 512 -> 488 -> -112. Inside a block, array elements go low -> high: `buf[0]` at -112 (furthest past the limit), `buf[599]` at 487, just under the 24 used bytes. So `buf[590..599]` would never touch the guard (offsets 478-487), while `buf[0..9]` damages only the guard.

*Fix:* Removed the leftover `xTestFaultStack`, and added `__attribute__((noinline))` to `test_fault_func`. If -O2 merged it into the task, `buf` would sit on the stack all the time,no only during the call.

**FreeRTOS Task Monitor - Part C test 2: sparse buf[600], only buf[0..9] written:**
*Prediction vs result:*

| # | Predicted | Measured |
| - | --------- | -------- |
| Guard 0x11 | 288-297 | 288-297 (`guard[280]@26`) |
| Lowest 16 stack bytes | 0xA5 (never written) | `{0xa5a5a5a5 x4}`|
| Hook | not called | not called (run ~25 s, two reports after the overflow) |
| Monitor | no WARN | `FAULT_TASK | allocated: 127, min free: 101, peak used: 26 (20%)`|

Memory was corrupted, and nothing at runtime noticed.

*Tooling:* `-fstack-usage` in CFLAGS. The `.su` lines: `test_fault_func 600 static`, `vTestFaultTask 16 static`. 16 + 600 = 616 > 512; it's the ony tool that shows the problem. The function reports exactly 600, not more, because it calls nothing and doesn't save a return address. It also explains the 24 bytes: 16 are the task's own frame, and 8 at the very top are never used because of the 8-byte rounding (127, not 128).

# 2026-12-28

**Morning:**
- Almost finished the Part A: set updated priorities, implemented the monitor task, wrote a UART report.

**Evening:**
- Finished the Part A: WARN path test, measurement of the scan with DWT, changing from -O0 to -O2.
- Explained to myself the CAN arbitration and dominant/recessive bits.

**FreeRTOS Task Monitor - Paper design Q2: the snapshot array:**
*Calculations:* `TaskStatus_t` = 36 bytes + 2 extra pointers from `configRECORD_STACK_HIGH_ADDRESS` = 44 bytes. I first counted only my 5 tasks (220 bytes). The kernel reports all of them: 5 + monitor + Idle + `Tmr Svc` = 8 -> 352 bytes = 88 words.

*Design decision:* The array goes in static memory. With a 256-word monitor stack:

| Name | Array on the stack | Array static |
| ---- | ------------------ | ------------ |
| Array | 88 words | 0 |
| Saved context (worst case, FPU) | 51 words | 51 words |
| Left for formatting, UART and margin | 117 words | 205 words |

* A big local is the classic overflow cause, and here it would sit in the task that hunts overflows.
* A local saves no RAM: a task's stack is reserved all the time anyway.
* A static array shows up in `.bss`, so the linker reports when RAM is full. A stack that is too small only fails at runtime.
* Only the monitor uses it, so the single shared copy is no race.

**FreeRTOS Task Monitor - Paper design Q3: monitor priority (and mixing up the two priority systems):**
*Problems encountered:* To make room for the monitor at priority 1, I raised `configMAX_PRIORITIES` 6 -> 7 and also changed `configMAX_SYSCALL_INTERRUPT_PRIORITY` from `(6 << (8 - configPRIO_BITS))` to `(7 << ...)`. I thought a new task priority needed a matching interrupt priority.

*Root cause:* These are two different systems:

| Macro | Controls | More urgent |
| ----- | -------- | ----------- |
| `configMAX_PRIORITIES` | task priorities (scheduler, software) | higher number |
| `configMAX_SYSCALL_INTERRUPT_PRIORITY` | NVIC/BASEPRI (hardware) | lower number |

In a critical section the kernel writes that value to BASEPRI. 6 -> BASEPRI 0x60 blocks priorities 6 - 15. 7 -> 0x70 no longer blocks 6. My `USART_IRQ_PRIORITY 6` calls `...FromISR()`, so it must be >= the limit: 6 >= 6 is OK, 6 >= 7 breaks the rule. The USART ISR could then interrupt the kernel halfway through a list change and corrupt the list.

*Fix:* The interrupt limit stays at 6. Only the task side changed:

| Prio | Task |
| ---- | ---- |
| 6 | Supervisor |
| 5 | Fast |
| 4 | Sensor |
| 3 | CAN TX |
| 2 | Command, timer daemon (`configTIMER_TASK_PRIORITY 2U` |
| 1 | Monitor |
| 0 | Idle |

**FreeRTOS Task Monitor - Paper design Q4: putting a guard I own below the victim stack:**
*Design decision:* Two separate static arrays have no guaranteed order. A struct places its members in the order they are declared, the first at the lower address:

```text
low address                             high address
[ guard 400 B, 0x5A ][ victim stack 128 words = 512 B ]
            <----- overflow goes this way
```
- The guard is filled with 0x5A, not 0xA5, so it differs from the kernel's fill.
- The victim is a separate test task, compiled only in the fault build. The 5 reak tasks stay unchanged.

*Problems encountered:* I mixed up the guards and `buf` and thought they were the same 400-byte array.

*Root cause:* They are different arrays:

| # | Guard | `buf` |
| - | ----- | ----- |
| What | global array, a struct member | local array in the test function |
| Lives | directly below the stack | on the victim stack |
| Job | catches the damage | causes the overflow (it is the bug) |

*Calculations (512-byte stack, 40 bytes assumed in use, offsets from the stack limit):*
- `buf[400]` starts at 472 - 400 = 72: it still fits, so there's nothing to test.
- `buf[600]` starts at 472 - 600 = -128. `buf[0..9]` land 128 bytes inside the guard, while the 16 checked bytes (0-15) stay 0xA5.
- The smallest size that works is 482 (472 to reach the limit + 10). The test uses 600 because the 40 bytes are the guess.
- Guard size: 128 bytes for `buf` + up to 208 bytes for an interrupt plus a task switch saving registers below it = 336, so 400 is enough.

*Prediction vs result (paper check, empty stack, `buf` = 0x11):*
- My first answer put the 0x11 bytes at guard indexes 328-338 (11 elements). Correct: `buf[0]` at -88 -> 400 - 88 = 312 to 321. With 40 bytes in use: 272 - 281.
- I wrote that the lowest 16 stack bytes hold "the basic buf element, 0x5A or 0xA5". They hold 0xA5. Declaring a local only moves SP and writes nothing, so untouched elements keep whatever was there before, here the kernel's fill.

**FreeRTOS Task Monitor - Part A: copying the project and moving the priorities:**
*Validation:*
- Copied the Week 33 project and deleted only the IWDG fault injection (the `fault` command and the hog task). The IWDG and the Supervisor stay, because the 10-minute soak must pass without a watchdog reset too.
- After a power cycle the reset cause was Power-on, and the CAN log continued with no gaps.
- After the priority shift, `seq` kept growing by 5 and the counter by 1 (25 -> 65 in the log), with no resets.

*Tooling:* `configUSE_TRACE_FACILITY 1` (without it `uxTaskGetSystemState()` doesn't exist) and `configRECORD_STACK_HIGH_ADDRESS 1`, then `make clean`. Both change the TCB size, and stale `.o` files would use the old layout.

**FreeRTOS Task Monitor - Part A: first snapshot in GDB:**
*Design decision:* Pass the array size (`MONITOR_MAX_TASKS`) to `uxTaskGetSystemState()`, not a bare 8 and not `uxTaskGetNumberOfTasks()`. The parameter means "how many elements fit". With 9 tasks and an 8-element array:

| You pass | Kernel check | Result |
| -------- | ------------ | ------ |
| array size, 8 | 8 >= 9? no | returns 0, memory safe |
| `uxTaskGetNumberOfTasks()`, 9 | 9 >= 9? yes | writes 9 elements into 8, 44 bytes past the end |

The manual's example uses `uxTaskGetNumberOfTasks()` only because it allocates the array with `pvPortMalloc()` of that same size. The return value is the limit of the print loop. `uxTaskGetNumberOfTasks()` is only for debugging a 0.

*Problems encountered:*
1. `static volatile uxReturnSize = 0;` had no type.
2. `xWasDelayed` was set but never used.
3. My size check in GDB, `0x20002760 - 0x20002368 + 1 = 1017 bytes`.

*Root cause:*
1. Implicit `int`, which modern C forbids.
3. The raw address difference is in bytes, but the `+1` means one element (4 bytes). In C, pointer subtraction already divides by 4.

*Fix:* `static volatile UBaseType_t uxReturnSize`; removed `xWasDelayed`. CAN TX: 1016 / 4 + 1 = 255 world. Idle: 2044 / 4 + 1 = 512 words.

*Measurements (-O0, no commands sent):* It returned 8, `sizeof(TaskStatus_t)` = 44, and names, priorities and states were all right. The array order follows the kernel's lists, not the priorities.

| Task | Size | Min free | Peak used |
| ---- | ---- | -------- | --------- |
| CAN TX | 255 | 78 | 177 (69%) |
| Sensor | 256 | 117 | 139 (54%) |
| Monitor | 256 | 189 | 67 (26%)|
| Fast | 256 | 209 | 47 (18%) |
| Command | 255 | 218 | 37 (15%) |
| Supervisor | 255 | 220 | 35 (14%) |
| Timer | 511 | 458 | 53 (10%) |
| Idle | 512 | 489 | 23 (4%) |

**FreeRTOS Task Monitor - Part A: UART report:**
*Prediction vs result:* I predicted the monitor's peak would grow most, because it calls `log_printf` 8 times per report. It went 27% -> 55%. The first report still showed 27%, because the snapshot is taken before the report's prints.

*Problems encountered:* The first report printed `WARN | IDLE: 33554150%`, `WARN | MONITOR_TASK: 67108773%`, and so on for every task.

*Root cause:* `((pxEndOfStack - pxStackBase) / 4) + 1` divided by 4 a second time. Idle got 128 instead of 512: 128 - 489 = -361 wraps to 4 294 966 935 in `uint32_t`, x 100 wraps again, /128 gives exactly 33 554 150 %.

*Fix:*
- Removed the `/4`.
- `uxReturnSize <= 0` became `== 0`, since an unsigned value is never negative.
- Corrected the comment after `+1`.
- `MONITOR_WARN_PERCENTAGE` and `MONITOR_DELAY_MS` are `#define`s now.
- Integer math only: a float would add FPU registers to the saved context.
- The mutex is taken per line, not for the whole table.
- Each line now shows allocated, min free and peak used in words, because a percentage alone can't give a new size.

*Verification:* For one run with the limit at 50, exactly Monitor (53%), CAN TX (69%) and Sensor (54%) printed WARN. Then back to 80. `Tmr svc` is the timer daemon.

**FreeRTOS Task Monitor - Part A: cost of the scan, and -O0 vs -O2:**
*Measurements:* I read CYCCNT just before and after `uxTaskGetSystemState()`:

| Build | Cycles | Time at 16 MHz |
| ----- | ------ | -------------- |
| -O0 | 260 775 | 16.3 ms |
| -O2 | 170 899 | 10.68 ms |

*Problems encountered:* At -O2, GDB showed the timestamps as `<optimized out>`.

*Root cause:* Nobody used the values, so the compiler didn't keep them in memory.

*Fix:* `volatile uint32_t` start, end, and difference. The same will be needed for `buf` in the fault tests.

*Design decision:* I compared the scan with limits. Fast's period is 10 ms (too short), the Supervisor's window is 570 ms and the IWDG timeout ~1.01 s (both fine). I left the fix to Part D: smaller stacks mean fewer free bytes to scan.

*Measurements (-O2 report):*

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

# 2026-12-27

**Morning:**
- Explained out loud the IWDG project, noted the gaps and what I could do better.
- Did the Job survey and analyzed the job postings. The Application start deadline is April 1st, should start after the CAN hub project.
- Learnt the theory of Stack management, stack usage measuring and stack overflow detection.

**Afternoon:**
- Started designing the Task monitor project for the Week 34.

**Evening:**
- Finished the paper design. The Part A coding begins.
- Starting implementing the Part A: copied the project, removed the fault IWDG and hog.
- Remind myself the CAN arbitration and dominant/recessive.

**FreeRTOS Task Monitor - Scope:**
*Design decision:* The project builds on the Week 33 watchdog project, so the monitor watches real tasks.
- Part A: a low-priority monitor that reports every task's stack use over UART every 5 s and mark WARM at 80 % peak use (the 25 % margin rule, 1 / 1.25).
- Part B: a `configCHECK_FOR_STACK_OVERFLOW = 2` hook.
- Part C: two overflow injections behind a compile-time switch.
- Part D: every stack resized from measured worst cases.
- Out of scope: MPU guard regions, MSP monitoring and automatic recovery. Runtime stats were optional and skipped.

**FreeRTOS Task Monitor - Paper design Q1: where the monitor gets each task's stack size:**
*Problems encountered:* `TaskStatus_t` has the minimum free stack (`usStackHighWaterMark`)but no allocated size. My first idea was the `#define` I pass to `xTaskCreateStatic()` (`STACK_TASK_DEPTH 256`).

*Root cause:* A hand-kept task -> size table goes wrong as soon as someone changes a depth. It also doesn't cover Idle and the timer task, which the kernel creates.

*Design decision:* `configRECORD_STACK_HIGH_ADDRESS = 1` adds `pxEndOfStack` to the TCB and to `TaskStatus_t`. Size = `pxEndOfStack - pxStackBase + 1`.

* `pxStackBase` is the lowest address of the buffer.
* `pxEndOfStack` is the last valid element, so the `+1` is needed.
* `uxTaskGetSystemState()` already fills both fields, so no `vTaskGetInfo()` call per task is needed.


# 2026-12-26

**Morning:**
- Wrote the README.md for the Watchdog Week 33 project.

**Afternoon / Evening:**
- Started and finished learning the theory about periodic tasks (releases, periods, starts), supervisor window, heartbeat and heartbeat timer, heartbeat period, notification with two pending events on the same index. The Week 33 is done.

**Problems encountered:**
- (None today) etc

**Root cause at the register level:**
-

# 2026-12-25

**Morning:**
- Finished implementing the Step 4: fault command.
- Tested and measured all 6 fault scenarios. The Week 33's project is done.

**Afternoon:**
- Completed the JOURNAL logs for 20.12, 21.12, 22.12 and partly for 23.12. 
- Completed the JOURNAL logs for 23.12, 24.12 and 25.12.

**Evening:**

**FreeRTOS Watchdog Supervisor - Row 0: healthy 10-minut run:**
*Verification:* One reset line at boot, no "CHECK-IN missing", all overrun counters 0, PC13 toggling every 100 ms, CAN counter continuous through 255 -> 0. Stressed with repeated stats (the longest normal dealy in the window math), `rate 500` (the slowest allowed sensor period) and long GDB halts (the freeze works in the full system). The "Software reset" line came from GDB/flashing.

*Measurements:*

| Name | Step 1 | With supervisor |
| ---- | ------ | --------------- |
| Fast jitter | +-185 cycles | +-1400 |
| Sensor jitter | +-20-55 | +-1172 |
| Sensor max at `rate 500` | - | 8 001 172 |

The supervisor body (~1200 cycles ≈ 75 µs) now runs first whenever it's due together with them. `seq` stepped +1 at `rate 500` and +1/+2 at 400, matching 500/500 and 500/400.

*Final soak (after all fault tests, final code):* 1176 CAN frames in one unbroken run (~10 min), counter +1 every frame through four wraps, `seq` +5 every frame, status always fresh, no missing check-ins, no resets. About 1000 feed decisions with no false alarm.

**FreeRTOS Watchdog Supervisor - CAN boot frame and the HSI clock error:**
*Design decision:* One frame, ID 0x101, DLC 1, sent once from TXB1 after a successful `mcp2515_configure()`. TXB1 is never reused, so none of the TXB0 pending/abort logic is needed. Data byte 0 = `(uint8_t)(reset_snapshot >> 24)`: all reset flags sig in bits 25-31, so no new enum is needed. A watchdog reset shows as `24` (IWDGRSTF + PINRSTF), the button as `04`.

*Problems encountered:* The boot frame was also sent when configuration had failed.

*Fix:* Moved into the success branch.

*Verification:* Every reset-button press gave `101 [1] 04`, then the first 0x100 frame with the counter back at 00.

*Measurements:* `candump -t -d` showed ≈ 510.0-510.4 ms between frames, while `stats` showed exactly 8 000 000 cycles. 500 / 510.1 * 16 MHz ≈ 15.68 MHz: the HSI runs ~2% slow. SysTick and CYCCNT share that clock, so only the PC's clock can show it. Effect: the 570 ms window is really ~581 ms (still under the 698 ms minimum), so the predicted message -> reset gap becomes 1008 - 581 ≈ 427 ms. The second gap after boot is always ~517 ms: the first cycle has nothing pending and nothing to log, and from then on the "CAN TX ok" line delays the frame by a constant ~7 ms, which cancels.

**FreeRTOS Watchdog Supervisor - Step 3: the `fault <n>` command:**
*Design decision:*

| n | Handler | Target |
| - | ------- | ------ |
| 1 | notify fast, index 3, value 1 | spin forever, before its check-in |
| 2 | notify sensor, index 3, value 2 | take a binary semaphore that is never given, `portMAX_DELAY` |
| 3 | notify hog | hog task (priority 2, created at boot, blocked on its notification) spins forever |
| 4 | command task itself | `taskDISABLE_INTERRUPTS()` and spin |
| 5 | notify fast, index 3, value 5 | every 10th body lasts 12 ms (CYCCNT >= 192 000 from `current`), just before the check-in |

* The fault check goes right after the reset notification check, after the timestamp, so it can't disturb the period measurement.
* The semaphore must be binary (created empty): a mutex is created available, so the first take would succeed and nothing would hang. Comment: never given on purpose. `INCLUDE_vTaskSuspend 1`, so `portMAX_DELAY` really is forever.

*Problems encountered:*
1. `cycle_counter` never went back to 0.
2. The row-4 handler disabled interrupts and returned.
3. The sensor task waited on `FAST_FAULT_INDEX`.

*Root cause:*
1. Once >= 10, every body would last 12 ms, so the 10 ms task never blocks and starvs everything below priority 4: a reset, the opposite of row 5's goal.
2. The next `xTaskNotifyWaitIndexed` critical section exits with BASEPRI = 0 and re-enables interrupts, so the fault would vanish.
3. Worked only because both indices are 3.

*Fix:* Reset the counter to 0 after the long body; add a `for(;;)` right after `taskDISABLE_INTERRUPTS()`; use `SENSOR_FAULT_INDEX`.

**FreeRTOS Watchdog Supervisor - Fault matrix rows 1-5:**
*Prediction vs result:*

| Row | Prediction | Measured |
| --- | ---------- | -------- |
| 1 fast spins | I first predicted sensor, CAN, heartbeat missing; the fast task too (it spins before checking in) | fast, sensor, CAN, heartbeat missing at ~960 ms -> reset; 421 ms message -> reset; candump `101 [1] 24`|
| 2 sensor blocked | only sensor missing, CAN status 0x01 (I first wrote "100 % CPU"; a blocked task uses 0 %) | sensor missing; CAN resent seq 953 with status 0x01; reset 424 ms later |
| 3 hog at 2 | I first predicted no reset (command task has no check-in); corrected: the daemon at priority 1 is starved | heartbeat missin only, CAN kept running; reset 422 ms later |
| 4 interrupts off | no message (the supervisor can't run), still a reset | reset 623 ms after the command (range 430-1010) |
| 5 12 ms body | 10 overruns/s, max ≈ 192 000, min ≈ 128 000 (I first used jitter-style values ~1200 / 194 000) | overruns 20 -> 146 over ~12.5 (25 CAN frames) = 10/s; max 192 852, min 125 960; nothing missing, no reset |

All messages -> reset gaps fall within 6 ms of the 427 ms prediction.

**FreeRTOS Watchdog Supervisor - Row 6: feeding from a timer callback (counter-example):**
*Problems encountered:* The brief's row (repeat fault 1) no longer works. With the daemon at priority 1, a spinning fast task also starves the callback, so the board would reset anyway.

*Fix:* Use fault 2. The blocked sensor task leaves the CPU free, so the callback keeps running. `IWDG_kick()` was moved from the supervisor into the heartbeat callback temporarily.

*Prediction vs result:* Predicted "Sensor task CHECK-IN missing", then no reset. Measured: the message at 688 ms, then CAN resending seq 204 with status 0x01 forever, and "No watchdog reset within 5 s".

| Name | Feed in supervisor (row 2) | Feed in timer callback (row 6) |
| ---- | -------------------------- | ------------------------------ |
| Missing message | Yes | Yes |
| Watchdog reset | after 1383 ms | never |
| CAN data | Stale, then fresh after reboot | seq 204 stale forever |

# 2026-12-24

**Morning:**
- Derived the Question 6: how does a UART command make another task hang.
- Finished the IWDG driver - updated the existing IWDG driver, tested it, measured the LSI.
- Halfway through the implementation of the check-ins, event group and supervisor.

**Afternoon:**
- Implemented the Step 3: the check-ins, event group, supervisor, CAN boot frame, 10 m normal run etc. 

**Evening:**
- Almost finished implementing the Step 4: fault command.
- Wrote a Linkedin post about two clock measurements - LSI and HSI error.

**FreeRTOS Watchdog Supervisor - Step 3: IWDG driver:**
*Design decision:* I finished the existing August priver instead of rewriting it, then moved it onto `stm32f411.h`. Added `IWDG_RegDef_t` (0x40003000: KR, PR, RLR, SR) and `DBGMCU_RegDef_t` (0xE0042000: IDCODE, CR, APB1_FZ, APB2_FZ). The base pointer was removed from the handle (only one IWDG exists, and a forgotten pointer would write to a random address), so `IWDG_kick(void)` takes nothing. `IWDG_init(pr, rlr)` returns a status.

*Problems encountered:*
1. I didn't understand `*(wdg->IWDG_BASE_REG + 0)`.
2. The timeout loop returned silently on failure.
3. `error: 'IWDG' undeclared`.

*Root cause:*
1. Pointer arithmetic counts in elements: `+1` = 4 bytes = PR at 0x04. `+0` does nothing.
2. With a dead LSI the IWDG doesn't count either, so a loop without a timeout would hang forever. I had wrongly claimed the running IWDG would reset the board. The timeout stas, but a silent return leaves the system unprotected without anyone knowing.
3. `#include "core/stm32f411.h"` in quotes found the driver's own submodule copy of the header (without IWDG) before any `-I` path.

*Fix:*
- `IWDG_ERROR` on timeout and on `rlr & ~0xFFF` (RLR is 12 bits).
- `configASSERT(IWDG_init(...) == IWDG_OK)` in `main()`. My first version asserted on the raw result, but `IWDG_OK` = 0, so it failed exactly on success: a boot loop of "Watchdog reset".
- Removed the core submodule from the IWDG repo (`git submodule deinit -f core`, `git rm core`), switched to `#include "stm32f411.h"` from `DRIVERS/core`, and added a README note.
- KR is written with `=` (write-only, reads 0). No clock enable is needed: the IWDG runs from LSI.
- `DBGMCU->APB1_FZ |= DBG_IWDG_STOP` (bit 12) is the first line of `IWDG_init()`, so it can't be forgotten or misordered. `|=` because the register holds other freeze bits.
- `(void)` parameter lists, `0xFFFU`/`0x03U`.

*Design decision (debugger):* The IWDG freezes while GDB halts the core. Fault tests are unaffected: spinning or interrupt-disabled code is still running, so the IWDG keeps counting.

**FreeRTOS Watchdog Supervisor - Step 3: reset cause:**
*Design decision:*
- `IWDG_reset_cause()` copies `RCC->CSR`, sets RMVF (bit 24, `|=` because CSR holds LSION), and returns the snapshot. Without clearing, flags pile up and every later boot would say IWDG.
- `main()` decodes with `else if`, most specific first: IWDGRSTF (29) -> SFTRSTF (28) -> PORRSTF (27) -> PINRSTF (26). PINRSTF is set by every internal reset because NRST is pulled low.
- The snapshot is a file-scope `static uint32_t`, written once before the scheduler, read later by the CAN task. No mutex or `volatile` needed.

*Problems encountered:* `reset_most_specific_flag` had no default.

*Fix:* Start as `const char *` "Unknown reset".

*Verification (driver test, IWDG started, never fed):* Power-on reported on replug (the first lines were garbled by supply bounce), the reset button reported as pin reset, then "Watchdog reset" roughly every second. No reset while halted in GDB.

*Measurements (LSI):* A Python script timestamped 20 consecutive "Watchdog reset" lines: T = 1009.5 ms -> f_LSI = 32 832 / T = 32 522 Hz, inside 17-47 kHz. Boot and print time (~1-2 ms) are negligible. PR/RL stay sized for the full range, because LSI varies with temperature and chip.

**FreeRTOS Watchdog Supervisor - Step 3: check-ins, heartbeat timer and supervisor:**
*Design decision:*
- Check-ins: an event group with 4 bits (FAST, SENSOR, CAN, HEARTBEAT). `xEventGroupSetBits` is atomic in the kernel, while a plain `flags |= bit` from four writers can lose a check-in.
* Fast and CAN check in on the last line of the loop. CAN also checks in when config failed or the link is dead, because the task itself is alive.
* Sensor checks in just before its main `xTaskDelayUntil`.
* Heartbeat checks in from its callback after the PC13 toggle.

- Read-and-clear in one call: `xEventGroupClearBits()` returns the bits before clearing. `GetBits` then `ClearBits` could erase a check-in that arrives in between.
- Heartbeat: no task of its own. The daemon runs the callback, and an extra task would only prove the extra task is alive. Created with `xTimerCreateStatic` (100 ms, auto-reload) and `xTimerStart(h, 0)` before the scheduler (the command waits in the timer queue). `timer.c` and `event_groups.c` added to SRC, `configUSE_TIMERS 1`.
- Supervisor (priority 5, every 570 ms with `xTaskDelayUntil`): all 4 bits set -> feed. Otherwise print each missing name once and never feed again, even if the bit comes back.

*Problems encountered:*
1. The UART callback was still commented out from the driver test.
2. `vSupervisorTask(void)` instead of `(void *pvParameters)`.
3. A literal `0xFU` instead of `CHECK_IN_ORed` in the clear.
4. `configMAX_SYSCALL_INTERRUPT_PRIORITY 6 << (8 - configPRI_BITS)` without brackets.

*Root cause:*
3. A fifth participant would never be cleared, so it would look alive forever.
4. Can expad wrongly inside a larger expression.

*Fix:* All corrected. `USART_IRQ_PRIORITY` moves to 6 to stay >= the syscall limit.

# 2026-12-23

**Morning:**
- Checked the breadboard circuit and measured the Step 1.
- Started deriving the Step 2: the shortest supervisor window, heartbeat and its task period, LSI, PR and RL, the minimum timeout, maximum fault-reaction time.

**Evening:**
- Derived the Question 3: when to start the IWDG, Question 4: the supervisor's priority, and Question 5: does starting the IWDG switch on LSI.

**FreeRTOS Watchdog Supervisor - Step 2: supervisor window:**
*Design decision:* Every participant checks in at the end of its cycle. That proves the task finished its work, not just that it woke up.

*Calculations:* Slowest entity CAN: 500 ms (measured jitter ≈ 0) + 33 ms (`stats` holding the log mutex) + abort path 4 passes * 2 * `vTaskDelay(2)` (<= 2 ticks each) = 16 ms + 2 log lines * 4.4 ms ≈ 9 ms (only one line actually prints in an abort cycle; kept for safety) = 558 ms. +20 % on the variable 58 ms only (the 500 ms was measured exact) = 570 ms window.

*Problems encountered:* `rate` allowed `SENSOR_MS_MAX` = 10 000 ms, which would make the sensor the slowest entity.

*Fix:* `SENSOR_MS_MAX` = 500 (500 + ~2ms conversion variation + one log line + <= 33 ms mutex wait ≈ 540, inside 570).

**FreeRTOS Watchdog Supervisor - Step 2: heartbeat timer and the daemor priority:**
*Problems encountered:* I proposed a 600 ms heartbeat, then 560 ms, and mixed it up with the CAN period.

*Root cause:* The heartbeat is just another participant. Its check-in proves only that the timer daemor runs. Its rule: period + worst daemon delay <= 570 ms. 600 ms would leave some windows without a heartbeat and reset a healthy system. 560 ms fits by 10 ms and gains nothing, because a callback costs microseconds.

*Problems encountered (priority):* `configTIMER_TASK_PRIORITY` was `configMAX_PRIORITIES - 1 = 4`, the top priority. Fault row 3 (a task above the daemon starves it) was untestable.

*Design decision:* Heartbeat 100 ms, auto-reload. Daemon at priority 1, under fast, sensor and CAN.

*Calculations:* Written bound 100 + 33 = 133 ms <= 570. The real delay is smaller (~5-10 ms):the callback never logs, so it never waits for the log mutex.

**FreeRTOS Watchdog Supervisor - Step 2: IWDG PR/RL and fault reaction time:**
*Calculations:* timeout = 4 * 2^PR * (RL + 1) / f_LSI, with PR = 4 (/64) with RL = 512:

| LSI | Timeout |
| --- | ------- |
| 47 kHz | 698 ms (shortest) |
| 32 kHz | 1026 ms |
| 17 kHz | 1931 ms (longest) |

* The highest LSI gives the shortest timeout. 698 - 570 = 128 ms of margin for the supervisor starting late.
* Worst-case fault reaction ≈ 570 + 1931 ≈ 2.5 s. A task checks in, dies, the supervisor feeds one last time at the end of that window, then the IWDG counts down. Accepted; the 47/17 ≈ 2.8 LSI spread is the main cause, so a smaller RL would not help much.
* t = 0 for the measurement is the last successfull feed, not the moment the supervisor decides to stop.

**FreeRTOS Watchdog Supervisor - Step 2: start time, supervisor priority, LSI, fault injection:**
*Design decision:*
- IWDG started in `main()` (option A). Everything until the supervisor's first run must fit in 128 ms. The CAN task's first check-in comes 500 ms after `mcp2515_configure()` (~15-18 ms), so configure may take up to 70 ms. Option B (start on the supervisor's first run) would never arm the IWDG if a higher task hangs before that. The cost of A: an early failure becomes a reset loop, which the reset cause makes visible.

- Supervisor at priority 5, `configMAX_PRIORITIES 6`. At 2 or 3, a spinning fast task (4) would stop it running: the board still resets, but with no message. A live supervisor doesn't prove the system is alive; a supervisor that feeds without looking at the bits would make the IWDG useless.
- LSI: starting the IWDG with 0xCCCC forces LSI on. No `LSION` needed.
- Fault commands: the command task can't run a fault itself without hanging. It notifies the target with `eSetValueWithOverwrite` on index 3 (the value says which fault, numbered from 1). Array size becomes 4. `fault 1` and `fault 5` share the fast task's index 3: the index is the mailbox, the value is the letter. Separate indices are only needed when two events can be pending and neither may be lost, which is why the `stats` reset keeps its own.

*Problems encountered (init order):* My first sequence was: 0xCCCC -> wait for PVU/RVU -> 0x5555 -> write PR/RLR -> 0xAAAA.

*Root cause:* PVU/RVU are set by my own writes to PR/RLR and take up to 5 LSI cycles to clear. Waiting before the writes passes instantly, and 0xAAAA right after the writes may reload the old 0xFFFF: with /64 that's ~8 s at 32 kHz instea of -1 s.

*Fix:* 0xCCCC -> 0x5555 -> PR, RLR -> wait until `SR & 0x3 == 0` -> 0xAAAA. The default timeout during the sequence (/4, 0xFFF ≈ 349 ms at 47 kHz) is far longer than the sequence ( < 1 ms).

# 2026-12-22

**Morning:**
- Finished implementation of the Step 1: periodic tasks. Predictions and flashing are next.

**Evening:**
- Wrote my predictions for the tasks' release times.

**FreeRTOS Watchdog Supervisor - Step 1: sensor task and measured periods:**
*Fix:* The sensor task got an overrun counter in its existing resync branch (resync = skip missed periods), a DWT period mesurement and a reset notification on index 2. The timestamp moved to directly after `xTaskDelayUntil`, before the resync branch and the notify check, so all three tasks measure the same instant.

*Prediction vs result:*
* Lower tasks are released on ticks that are also fast releases (100 and 500 are multiples of 10). The fast task always delays them by the same amount, and a constant delay appears in both timestamps of a period and cancels.

| Task | Predicted (cycles) | Measured (two stats windows) |
| ---- | ------------------ | ---------------------------- |
| Fast | 159 000 - 161 000 | 159 818 - 160 188 |
| Sensor | 1 598 000 - 1 602 000 | 1 599 965 - 1 600 055 |
| CAN | 7 998 000 - 8 002 000 | 8 000 000 - 8 000 002 |

All overrun counters 0. candump: seq +5 per frame, counter + 1, status 0x00.


# 2026-12-21

**Morning:**
- Continued designing the Step 1: rate-monotonic priorities, `DWT->CYCCNT` etc.

**Evening:**
- Continued designing the Step 1: fast task releases, delays, CAN TX Task.
- Started adjusting the CAN TX task to the periodic task.

**FreeRTOS Watchdog Supervisor - Step 1: rate monotonic priorities and the jitter prediction:**
*Problems encountered:* Fast (10 ms) was at priority 2, below CAN (3) and sensor (4). For the priority-2 prediction I added up the higher tasks' blocked time (the 2 ms ms I2C sup-loop, "2 ms of SPI") and assumed ISRs cost 1 ms.

*Root cause:* A task waits only while a higher-priority task is running. The sensor's 2 ms subloop is mostly blocked in `xTaskDelayUntil`, and a 13-byte SPI load is tens of µs. The real long stretch was the CAN task's `log_printf`, which busy-waits on UART TX. ISRs cost hundreds of cycles, not 16 000.

*Calculations:* Worst-case CAN log line `CAN TX ok, seq = ..., temp = ..., pres = ...` = 69 characters * 86.8 µs = approx. 6 ms = 96 000 cycles.A typical line (seq 300, temp 2315, press 101325) is 50 + `\r` = 51 characters = approx. 4.43 ms.

*Design decision:* Rate-monotonic order: fast 4, sensor 3, CAN 2, command 1.

*Prediction vs result (priority-2 analysis, never flashed at that order):*
- A late start by d makes one period T + d and the next T - d, so the bound is symmetric: 160 000 +- 96 000 cycles.
- Because 10 and 100 ms are harmonic and released by the same tick, the print starts a fixed k ms after a fast release, so the delay repeats every 100 ms instead of varying:

| k (ms) | Delay of a fast release |
| ------ | ----------------------- |
| 0 | ≈ L = 4.43 ms |
| 1-5 | 0 |
| 6-9 | k + L - 10 (0.43 / 1.43 / 2.43 / 3.43 ms) |

- k is set by `xLastMainWakeTime` mod 10 at boot, and the sensor's resync branch can change it at runtime. A measured max of ~160 300 at priority 2 wouldn't mean anything is broken; the phase may just miss the print.
- At priority 4 the prediction became +- 500 cycles (ISRs only).

**FreeRTOS Watchdog Supervisor - Step 1: making the CAN task periodic:**
*Problems encountered:* CAN TX blocked on `xQueueReceive(..., portMAX_DELAY)`, so its rate was whatever the sensor produced. If the sensor hung, two check-ins would go missing and the supervisor couldn't name the culprit. I first thought an empty mailbox meant the frame should be skipped, and later that `xQueueReceive(..., 500 ms)` would give a 500 ms period.

*Root cause:*
- A receive with a timeout returns as soon as data arrives, so it isn't periodic; the 500 ms only applies when the sensor is silent.
- A cyclic frame must leave every 500 ms no matter what. Receivers run timeout monitoring, and a missing frame says the whole ECU is dead, not just its sensor.

*Design decision:*
- `xTaskDelayUntil(500 ms)` sets the rhythm, and the mailbox is read with timeout 0, consuming (receive, not peek). Then "empty" means "nothing new since my last send", which gives staleness detection for free.
- On empty, still send, with the last valid value and a status flag (zeros would look like a real 0 degrees C reading).
- Byte 6 used to carry the sensor `seq` (+5 per frame now); it became the CAN task's own `uint8_t` alive counter (+1 per frame, wraps by itself). Byte 7 is the status. My first idea was to give byte 7 only to the flag, but then nothing in the frame changes while the sensor is stale,and lost frames or reboots would be invisible.

| Byte | Content |
| ---- | ------- |
| 0-1 | temperature int16|
| 2-5 | pressure uint32 |
| 6 | CAN alive counter, +1 every frame |
| 7 | status: 0x00 fresh, 0x01 stale, 0x02 no data yet |

ID 0x100, period 500 ms. 0x02 can never come back once the first reading has arrived. It covers a BMP280 init failure, a sensor hang before its first reading, and the first frame at t ≈ 0.

*Problems encountered (implementation):*
1. `pxPreviousDelayWakeTime` was never initialized.
2. `prev_reading = current_reading` ran after every load.
3. The log printed the counter one ahead, `prev_reading` garbage on a 0x02 frame, and `%lu` for a `uint8_t`.
4. `alive_counter - 1` went wrong at the wrap.
5. `%#x` printed 0 without a `0x` prefix.

*Root cause:*
1. Days-away first wake, or back-to-back sends until it caught up.
2. On a no-data cycle that copied uninitialized stack bytes and set `is_prev_reading`, so the next frame was 0x01 with random temp/press.
4. Promoted to int: 0 - 1 = -1 -> prints 4294967295 every 256th frame.

*Fix:* Wake time set after `mcp2515_configure()`. `prev_reading` updated only a fresh reading and zero-initialized. Log `(uint8_t)(alive_counter - 1)` with `0x%02X`. Period measurement and overrun counter added, as in the fast task.

**FreeRTOS Watchdog Supervisor - Step 1: reset notifications instead of shared flags:**
*Problems encountered:*
1. The first `stats` guard was inverted: it printed periods only when there were no samples, and the overrun line was inside the guard.
2. The reset used two `bool` flags, set by the command task and cleared by the tasks.
3. `xTaskNotifyIndexed(vFastTask, ...)` passed the task function.

*Root cause:*
2. Two writers on one variable, and the flags weren't `volatile`.
3. A flash code address used as a TCB pointer: a fault or corrupted kernel state. The CAN handle was a `main()` local that `stats` couldn't see.

*Fix:*
- Each task gets an `eNoAction` notification, read with `xTaskNotifyWaitIndexed(idx, 0, 0, NULL, 0)` right after its timestamp. The kernel sets and clears it atomically, so there's no shared variable and no `volatile` question. It doesn't wake the task early, so the raster is untouched.
- File-scope handles, set before the scheduler starts. If `stats` runs before a task reaches its loop, the notification stays pending; nothing is lost.
- `configTASK_NOTIFICATION_ARRAY_ENTRIES 3`: index 0 is left for stream/message buffers and the non-indexed API, index 1 is the sensor's rate, index 2 is the sensor's reset.

*Calculations:* `stats` holds the log mutex for ~12-15 lines * ~25 characters * 87 µs ≈ 26-33 ms. `LOG_PRINTF_TAKE_TIMEOUT_MS` is 55 ms, so CAN lines wait but aren't dropped. That's up to ~33 ms of CAN check-in delay for the window.

# 2026-12-20

**Morning:**
- Learned the theory about Software timers, periodic tasks and timer accuracy.
- Wrote a Linkedin post about the benchmark test.
- Started deriving this Week's project - the Watchdog timer.

**Afternoon:**
- Learned (and reminded myself) about the Watchdogs.
- Started implementing Step 1 of the Watchdog timer - periodic tasks, no watchdog yet.

**Evening:**
- Continued implementing and deriving the Step 1.

**FreeRTOS Watchdog Supervisor - Step 1: measuring the fast task's period correctly:**
*Problems encountered:* The first version of `vFastTask` took `start = CYCCNT` before `xTaskDelayUntil` and `end` after it. `uint32_t counter` had no initializer, `min/max` were locals that `stats` couldn't see, and the task suspended itself after 1000 cycles.

*Root cause:*
- `end - start` measured the time spent blocked, roughly T minus the body and the preemption. It moves the opposite way to what matters: a longer body or more preemption makes it shorter, and on an overrun the call doesn't block, so the sample is ~0.
- The uninitialized counter could trigger the 1000 check on the first pass or much later.
- Once suspended, the task is gone, and in Step 3 it has to check in every cycle.

*Fix:* One timestamp per cycle, taken right after `xTaskDelayUntil` returns (release + latency). Period = `current - previous`. The first cycle is skipped because `previous` holds nothing valid yet. `min/max/overrun` counter at file scope. The suspend is removed and the first-sample counter is replaced by a `bool is_first sample`.

**FreeRTOS Watchdog Supervisor - Step 1: resetting the measurement window:**
*Problems encountered:* Deleting the suspend turns min/max into "every period since boot", so a single overrun from 20 minutes ago stays in max forever. I first misread "window" and then thought that min and max are always from different moments anyway.

*Root cause:* A window is the set of samples min and max describe. Running extremes are normally from different samples, so that part isn't a risk. A genuinely torn pair exists only at a reset: two separate stores, so `stats` can read between them.

*Design decision:*
- The `stats` command requests a reset after printing, so each `stats` shows the window since the previous one.
- The task itself does the reset, keeping the single-writer rule.
- `stats` prints "no samples yet" when `(min == UINT32_MAX) || (max == 0)`. My first version had `&&`, which would miss exactly the two torn cases I'd listed (`UINT32_MAX` + old max, and old min + 0).
- One torn case no test can catch: old min + new max from the first sample. Both are real numbers. That's harmless for a debug print.
- No first-sample skip after a reset: previous is the timestamp of a real release, so the next period is a genuine sample. The skip is only needed at a boot.

*Problems encountered (interleaving):* My first lost-update interleaving put the command task's reset while the fast task was blocked. That doesn't lose anything; it's just the first sample of the new window.

# 2026-12-19

**Morning:**
- Finished writing the README.md for the Command processor task (Week 32).
- Wrote the README.md for the Benchmark test project.

**Evening:**
- Learned the theory: `ring_buffer_free_space`, string literals, local variables as static, `char **`, what is a forward declaration, how to populate a table, const in Flash etc. The Week 32 is finished.

**Problems encountered:**
- (None today) etc

**Root cause at the register level:**
-

# 2026-12-18

**Morning:**
- Completed the JOURNAL logs for 15.12 and 16.12.
- Started writing the Week 32 README.md.

**Evening:**
- Continued writing the Week 32 README.md.

**Problems encountered:**
- (None today) etc

**Root cause at the register level:**
-

# 2026-12-17

**Morning:**
- Completed the JOURNAL logs for 09.12-12.12.

**Evening:**
- Completed the JOURNAL logs for 13.12 and 14.12.
- Writing the JOURNAL logs for 15.12.

**Problems encountered:**
- (None today) etc

**Root cause at the register level:**
-

# 2026-12-16

**Morning:**
- Finished the Part B: the benchmark test.
- Measured all four mechanisms.

**Evening:**
- Read with understanding the benchmark test's results.
- Made the Breadboard Circuit section for the README.md.

**FreeRTOS Notification Benchmark - Part B: getting a valid measurement**
*Problems encountered:*
1. `#if BENCH_CASE == ...:` with colons (one left over after the first fix).
2. `result_idx` never incremented, and nothing stopped the run.
3. `findAverage` kept the `> max` condition copied from `findMax`.
4. Signed int min/max/sum.
5. Globals shadowed by locals.
6. The receiver's stop was `for (;;) {}`.
7. `result_idx` wasn't volatile.
8. In the ISR cases, the receiver didn't block at all.
9. The measurement cost was measured once.

*Root cause:*
3. It worked only because the file-scope `max` was 0.
6. The highest-priority task never blocking is real starvation.
7. At `-O2`, the sender may keep it in a register across `vTaskDelay` and never see 1000.
8. Its take/wait `#if`s covered only cases 1 and 2. It would fill 1000 entries in microseconds with garbage.
9. One sample can be unlucky.

*Fix:*
* Remove the colons.
* The receiver increments the index and stops storing at 1000; the sender stops after printing.
* Average over every sample; `uint32_t` throughout; shadowing globals deleted.
* The receiver stops with `vTaskSuspend(NULL)`. `vTaskDelay(portMAX_DELAY)` is not forever: it sleeps 0xFFFFFFFF ticks, because only waits treat `portMAX_DELAY` specially.
* `volatile result_idx`.
* Receiver `#if`s keyed on the mechanism (semaphore: cases 1 + 3; notification: 2 + 4).
* Measurement cost = minimum of 1000 back-to-back CYCCNT read pairs.

**FreeRTOS Notification Benchmark - Part B: results:**
*Measurements:* N = 1000 per case. Measurement cost = 1 cycles (subtracted). Every case had min = max = average (`{ 477 <repeats 1000 times>}` etc).

| Case | Predicted | Measured | µs at 16 MHz | Jitter |
| ---- | --------- | -------- | ------------ | ------ |
| Task -> task, semaphore | 500 | 477 | 29.8 | 0 |
| Task -> task, notification | 380 | 400 | 25.0 | 0 |
| ISR -> task, semaphore | 700 | 445 | 27.8 | 0 |
| ISR -> task, notification | 550 (revised 368) | 398 | 24.9 | 0 |

| Path | Notification saving |
| ---- | ------------------- |
| Task -> task | 77 cycles = 16.1 % |
| ISR -> task | 47 cycles = 10.6 % |

*Conditions:* `-O2`, `configASSERT` on, 16 MHz HSI with 0 flash wait states, tick-aligned samples.

*Prediction vs result:*

* Task -> task: 4.6 % and 5 % off.
* ISR -> task semaphore missed by 33 % (700 vs 445), but the tail-chaining analysis written before flashing predicted that ISR -> task could come out at or below task -> task, and it did (445 < 477). The give is also lighter: `xSemaphoreGiveFromISR` doesn't yield inside the API and only masks with BASEPRI, with no nested critical section. "Consistent with", not split exactly. 
* Revised ISR notification prediction: I computed 400 - 77 = 323, subtracting from a number that already contained the saving. The intended base was the ISR semaphore: 445 - 77 = 368. The question didn't name the base. Measured 398: the notification saves less in the ISR path, consistent with the FromISR semaphore already being a lighter path. 

# 2026-12-15

**Morning:**
- Incorporated the CAN, sensor and LED tasks to the project in Step 5a.
- Finished the Step 5b: LED task.

**Afternoon:**
- Finished the Step 5c: rate for Sensor task.
- Finished the Step 5d: stats.
- Finished the Step 5e: the ISR overflow and 5f: the burst test. Part A is done.

**Evening:**
- Started implementing the Part B: the benchmark test.

**FreeRTOS Command Processor - Part A step 5a: bringing in the Week 31 tasks:**
*Problems encountered:*
1. No CAN frames.
2. CAN TX stuck in `xQueueReceive` with a queue handle of 0x0.
3. The LED didn't blink.

*Root cause:*
1. The CANable wasn't plugged into USB.
2. `sensorQueue` was never created in `main()`. It was halted in `configASSERT(pxQueue)`, the only thing that stopped its reading garbage.
3. `vToggleLed` still cast `pvParameters` to its LED handle, but this project passes NULL. Reading through NULL doesn't fault on the STM32: address 0 is aliased to flash, so the task read "register pointers" from the vector table and wrote to random addresses.

*Fix:* Plug in the CANable, create the queue, and use the file-scope LED handle. `mcp2515_configure` runs at the start of CAN TX (today's HardFault lesson).

*Verification:* `help`, BMP280 readings, CAN frames in `decode_frame.py` and the LED all work together. dt = approx. 509.5 - 510.2 ms is the HSI running ~2% slow (Week 30 finding).

**FreeRTOS Command Processor - Part A step 5b: `led <half_ms>` (notification as delay and receiver):**
*Design decision:*
* One `xTaskNotifyWaitIndexed(BLINK_NOTIFY_INDEX, ..., timeout = half-period)` is both the delay and the receiver. `pdFALSE` (timeout) -> toggle; `pdTRUE` -> store the new value and don't toggle. Toggling on `pdTRUE` would invert the phase on every command and flicker on rapid commands.
* `xBlinkHandle` lives at file scope, written once in `main()` before the scheduler, read only by the `led` handler after it starts; no lock needed.
* `led 400` means 400 ms per half, which keeps the arithmetic in integers.
* Limits: 50 ms (below that, blinking isn't visible, so a 1 ms half-period would cost 2000 context switches for nothing) to 60 000 ms.

*Problems encountered:*
1. I said a 1 ms half-period "starves" the command task.
2. I said `portMAX_DELAY` means 49.7 days.
3. The wait timeout passed milliseconds directly.
4. `last_action == "off"` (`char *` compare).
5. A flag whose meaning was inverted.
6. `oxffffff` as clear-on-exit bits.

*Root cause:*
1. The blink task still blocks; starvation needs a task that never blocks. The real cost is latency and a few percent of CPU.
2. With `INCLUDE_vTaskSuspend 1`, `portMAX_DELAY` in a wait means forever (the suspended list); 0xFFFFFFFE would be 49.7 days. The 60 000 limit guarantees the timeout can never become `portMAX_DELAY`; that's the safety reason.
3. Waits take ticks. It only worked because `configTICK_RATE_HZ` = 1000.
4. That compares addresses (`-Waddress`: unspecified behaviour).
5. Flipping after acting left the LED off for two half-periods at start.
6. That's 24 bits, not 32.

*Fix:* Convert to ticks once when a new value arrives. A `bool is_led_on`, flipped first and the pin driven from it. Clear `0xFFFFFFFF`. `parse_i32(str, min, max, &out)`: `strtoul` base 10 (base 0 would read `010` as octal 8), `endptr == str` rejects empty input, `*endptr != '\0'` rejects `20x`, and the range check also rejects `-5` and overflow, so no `errno` check (commented). `(void)xTaskNotifyIndexed(...)` because overflow always passes. Help text without the duplicated name.

*Verification:* `led abc`, `led 5`, `led 70000` -> `ERR args`; `led 111`, `led 500`, `led 50000` change the speed; no phase inversion.

**FreeRTOS Command Processor - Part A step 5c: `rate <ms>` without breaking the schedule:**
*Design decision:* The sensor task keeps `xTaskDelayUntil`. Once per period it checks its notification with timeout 0 (non-blocking). A new value changes `xMainPeriod` (no longer `const`), and `xTaskDelayUntil` adds it to the last planned wake time. If the notification woke the task instead, every early wake-up would restart a relative delay and shift the phase permanently. The cost: a new rate takes effect at the next period boundary (up to one old period of delay).

*Calculations (limits):*
* Lower: ~1 ms start + 7 ms measurement + 1 ms push + 5 * (2 + 1) ms worst-case CAN TX abort/retry + ~5 ms UART log = approx. 29 ms -> x2 -> 60 ms. Deliberately pessimistic: the normal CAN path is one status read plus a 13-byte load at 2 MHz SPI, well under 1 ms. A period near a frame's own bus time would make every cycle find TXREQ set and abort.

* Upper: 10 000 ms, a bench limit. Neither my Python decoder nor CAN TX (`portMAX_DELAY` receive) has a timeout. In a car the cycle time is agreed in the communication matrix / DBC, and receivers time out, substitute a default value and log a DTC (AUTOSAR E2E alive-counter/timeout idea).

*Verification:*
* `rate 100` -> dt 102.0 ms (101.8 - 102.2).
* Switch at seq 62 -> 63: the first interval after the command is already 1019.8 ms, with no in-between value (no phase jump). It then holds at 1019.3 - 1019.9 over 17 frames (no drift).
* The HSI's ~2 % is proportional to the period: a clock property.
* `rate abc` and `rate 10` fail in `parse_u32`; a bare rate fails the table count check. All print `ERR args` from one place.

**FreeRTOS Command Processor - Part A step 5d: stats:**
*Design decision:*

| Counter | Writer | Meaning |
| ------- | ------ | ------- |
| RX bytes | hook (ISR) | every byte received since boot |
| ring-buffer-full | hook (ISR) | bytes dropped because there was no space |
| ORE, FE | UART driver (ISR) | bytes lost or corrupted |
| lines handled, bad lines | command task | see the step 3 definition |

There are cumulative counters, not snapshots of the buffer. The ISR counters are `static volatile uint32_t`:
* `static`: no other file can write them.
* `volatile`: the task really re-reads them.
* 32-bit: one LDR, can't tear (a `uint64_t` could).
* `++` is safe because the ISR is the sole writer. A future "reset stats" command would add a second writer and need a critical section.

*Verification:* `help, help, led 231, stats` = 5 + 5 + 8 + 6 = 24 bytes, 4 lines; then `+ help, stats` = 35 bytes, 6 lines. Both blocks printed in one place; all error counters 0. `lines handled` includes the `stats` line itself, because it's counted before the handler runs.

**FreeRTOS Command Processor - Part A step 5e: ISR overflow path:**
*Problems encountered:*
1. The hook's `current_discarded` flag was a local variable.
2. I proposed handling `LINE` before `OVERFLOW`.

*Root cause:*
1. It was re-created as `false` on every byte, so at the terminator the hook sent `LINE` instead of `OVERFLOW`. My ownership reasoning was right: only the hook reads and writes it, and USART2 can't interrupt itself, so no `volatile`. It just has to persist.
2. Rare case, both bits set: `[ help\r | garbage ... (full) ]`.
* LINE first: run `help`, then pops into the garbage until empty, leaves the too-long state set, then the OVERFLOW snapshot throws away the start of the next command.
* OVERFLOW first: snapshot everything (help + garbage), flush, one `ERR too long`. `help` is lost in a defined way, and the next command is untouched.

*Fix:* `static bool` inside the hook. OVERFLOW handled first: `n = usart2_rx_used_space()`, pop exactly `n`, `ERR too long`, bad line +1, reset the line state. The known limit goes in the README: it needs the task ~1023 (88.9 ms) behind while a good line waits, which doesn't happen in normal use.

*Verification (test build with `UART_RX_RING_BUFFER_SIZE` 32):* Pasted a 58-character line + `\r\n`, then `stats`.

| Check | Value |
| ----- | ----- |
| RX bytes | 60 + 6 = 66 |
| Stored before full (32 slots, 1 reserved) | 31 |
| Dropped (end of line + `\r` | 28 |
| Bad lines | 1 |
| Lines handled | 1 (only stats) |

The task flushed its 31 bytes before the `\n` arrived 86.8 µs later, so the `\n` became an empty line and was ignored. One `ERR too long`, and `help` worked afterwards. Size set back to 1024 before 5f.

**FreeRTOS Command Processor - Part A step 5f: burst test:**
*Verification:*

After a reset:

`{ for i in $(seq 1 10); do printf 'help\r'; printf 'led 200\r'; done; printf 'stats\r'; } > /dev/ttyUSB0`

* 10 complete `help` blocks (~150 characters = approx. 13 ms of polled TX each, while the next commands keep arriving), none split by a CAN line.
* `stats`: RX bytes 136 (= 50 + 80 + 6), lines handled 21, ORE/FE/ring-buffer-full/bad-lines all 0.
* LED at 200 ms.

The whole chain (ISR -> ring buffer -> notification -> drain loop -> tokenizer -> table -> handler -> locked output) lost nothing, proved by the counters, not by how the screen looks.

**FreeRTOS Notification Benchmark - Part B: predictions and method:**
*Prediction vs result (written before flashing):*

| Case | Predicted (cycles) |
| ---- | ------------------ |
| Task -> task, semaphore | 500 |
| Task -> task, notification | 380 |
| ISR -> task, semaphore | 700 |
| ISR -> task, notification | 550 |

*Calculations:* With C = context switch (shared) and S = semaphore signalling: saving = 0.35 * S / (C + S) < 35 % whenever C > 0. My first reasoning, "(Y - 35) %", mixed percentage points with percentages, which pointed at a value too close to 35.

*Design decision:*
* `-O2` with `configASSERT` (closer to my real app; FreeRTOS's figure was without). Asserts hit the longer queue path more, which may move proportions slightly toward the notification.
* Like-for-like: binary semaphore Give/Take vs `xTaskNotifyGiveIndexed` / `ulTaskNotifyTakeIndexed` (and `vTaskNotifyGiveIndexedFromISR`), both at index 1, `configTASK_NOTIFICATION_ARRAY_ENTRIES 2`.
* Minimal build: a receiver (priority 3) blocks; a sender (priority 2) writes `t0 = CYCCNT`, gives, then `vTaskDelay(1)`. The receiver's first instruction reads `t1`. Results go into a `static uint32_t result_array[1000]` (4000 B in `.bss`; a 1 KB task stack can't hold it) and are printed only after the run.
* ISR source: unused EXTI4 (IRQ 10), priority 6, pended in software through ISPR. There's no EXTI event, so there's no EXTI pending bit to clear.
* One case per build via `BENCH_CASE 1-4`.
* Before flashing: "ISR is slower because of exception entry/exit" is questionable.

*Problems encountered:* To keep floating point out of the benchmark, I removed `-mfpu=fpv4-sp-d16` and switched to `-mfloat-abi=soft` -> `#error This port can only be used when ... hardware floating point`.

*Root cause:* The `ARM_CM4F` port saves FPU registers in PendSV, so it requires hard float. The ARM_CM3 port would measure a different context-switch path from the real application. Lazy stacking (EXC_RETURN bit 4) means a task that never executes an FPU instruction keeps the 8-word frame anyway, so integer-only tasks are enough.

*Fix:* Restored the flags; no floats or `%f` in the benchmark tasks.

# 2026-12-14

**Morning:**
- Finished the Step 4: parse, and run one command.

**Evening:**

**FreeRTOS Command Processor - Part A step 4: command table and dispatcher:**
*Design decision:*

* `typedef CMD_Status_t (*cmd_handler_t)(uint8_t argc, char *argv[]);` modeled on `main(argc, argv)`. The handler gets `found - 1` and `&tokens[1]`, with no copy. Unlike argv, there's no NULL terminator, so handlers rely only on the count.
* `CMD_Entry_t {const char *name; cmd_handler_t handler; uint8_t min_args, max args; const char *help; }` in a `static const` table, which lives in `.rodata` (flash). A new command costs no RAM.
* Table size = `sizeof(cmd_table) / sizeof(cmd_table[0])`, computed in the defining file. Passed to a function, the array decays to a pointer and `sizeof` gives 4.
* The parser checks the argument count (from the table); handlers check values and return a status. The dispatcher prints every `ERR ...` from one place.

*Problems encountered:*
1. My first struct had `char *handler`, `uint32_t min/max`, and `char *` strings.
2. The dispatcher used `return` instead of `break` on a match.
3. `help` called `log_printf` inside `log_lock`.
4. `help_handler` had no `return`.
5. A line of only spaces.
6. `cmd_err_output` passed its argument as the format string.

*Root cause:*
1. Function pointers on Cortex-M carry the Thumb bit; through a `char *` and back, a jump with bit 0 clear -> UsageFault INVSTATE. String literals are in flash, so writing through `char *` -> BusFault (MISRA 7.4; `const char *`).
2. `return` left the whole function, so found commands were never executed. GDB showed `tail` advanced to 5 and the breakpoint in `help_handler` never hit.
3. A non-recursive mutex: each line would block 55 ms, time out and be dropped. Found by stepping in GDB.
4. The caller read leftover R0 -> `ERR args` after a perfectly good `help` (seen on minicom).
5. 0 tokens -> `strcmp` on uninitialized `tokens[0]`. GDB showed garbage pointers into `rx_buffer` and the stack. It printed `ERR unknown` by luch, and `found - 1` would wrap to 255.
6. User input as a format string means `%s%s%s` reads pointers that were never passed.

*Fix:* `cmd_handler_t handler`, `uint8_t min_args/max_args`, `const char *`. `break`. `log_printf_locked` inside the lock. `return CMD_OK`: a lock timeout is already counted in `drop[]` and isn't a command error, so the empty `else` was deleted. A `found_tokens == 0` check before the lookup, treated as an empty line. `log_printf(id, "%s\n", output)`. `const CMD_Entry_t *entry = &cmd_table[i]` (no 16-byte struct copy per iteration), initialized to NULL, so `entry == NULL` means not found and the falg is gone. Handlers are `static`.

*Verification:* `help` prints its block in one piece; `foo` -> `ERR unknown`; `help x` -> `ERR args`; spaces only -> nothing.

# 2026-12-13

**Morning:**
- Continued implementing the Stage 2: finished the Step 2 - the terminator wakes the task.

**Afternoon:**
- Implemented the Step 3: get the line out. 

**Evening:**
- Implementing the Step 4: parse, and run one command.

**FreeRTOS Command Processor - Part A: notification index mismatch:**
*Problems encountered:* The hook fired (seen in GDB), but the task never woke.

*Root cause:* The ISR notified index 1; the task waited with plain `xTaskNotifyWait`, which is index 0. No error anywhere.

*Fix:* `xTaskNotifyWaitIndexed(CMD_NOTIFY_INDEX, ...)`, with the same macro on both sides (my first fix used a bare 1).


**FreeRTOS Command Processor - Part A: extracting the printf mutex into a reusable module:**
*Design decision:* Moved Week 31's `log.c` (including `log_lock`/`log_printf_locked`/`log_unlock`, which `help` and `stats` need for multi-line blocks) into its own RTOS folder, not among the drivers: it depends on `semphr.h`, and the drivers also build for bare metal. Week 31 was switched over to it in the same commit.

*Problems encountered:*
1. What if a print happens before the scheduler, or from an ISR?
2. The log IDs were Week 31's.
3. `log.h` used `BaseType_h` without including FreeRTOS.
4. `log_printf_locked` had no `format(printf, 2, 3)`.

*Root cause/Fix:*
1. A mutex take before the scheduler usually doesn't fault: the mutex is free, so there is no PendSV. Instead it records a bogus owner and leaves BASEPRI raised. Nothing crashes; it's just wrong. A mutex can't be used from an ISR at all (inheritance needs a task owner), and polled TX in an ISR would block for milliseconds.

| Function | Scheduler guard | ISR guard |
| ---- | ---- | ---- |
| `log_printf`, `log_lock` | Yes | Yes |
| `log_printf_locked` | - | Yes (inside an ISR, `xTaskGetCurrentTaskHandle()` returns the interrupted owner, so the owner check alone would pass) |
| `log_unlock` | - | Yes |
| `log_init` | - (must run before the scheduler) | - |

`configASSERT(xPortIsInsideInterrupt() == pdFALSE)`: an assert, because it's a design mistake, not a runtime condition. The ISR check goes first in `log_printf_locked`.

2.The application defines its `Log_ID` enum ending in `LOG_ID_COUNT` in `app_config.h`, plus a `LOG_APP_IDS_DEFINED` marker with an `#error` in `log.h`. No fallback enum: #ifndef can't test for an enum, and a missing list already fails loudly.

*Calculations (take timeout):* The longest locked block is `stats`: 6 lines, 140 characters x 86.8 µs = 12.15 ms. x3 margin plus preemption = approx. 40 ms -> 55 ms is justified. Inheritance bounds the preemption part: once e.g. the sensor task (3) waits on the mutex, the command task runs at 3, so only CAN TX (4) and ISRs can preempt it. On the waiting side, 55 ms against a 500 ms period is acceptable. The value is wrapped in `#ifndef` with the derivation in a comment.

**FreeRTOS Command Processor - Part A step 3: taking lines out of the ring buffer:**
*Problems encountered (first version):*
1. The `usart2_rx_pop` result was ignored, and `buffer_idx` was an unbounded `uint8_t`.
2. No `\0` before `%s`.
3. One line per wake-up.

*Root cause:*
1. On an empty buffer, `cmd_byte` keeps its old value, so the loop never sees a terminator and writes past the 64-byte buffer into `.bss`. The stack-overflow hook can't catch that. `uint8_t` also wraps at 256, not 64.
3. With `eSetBits`, two lines set the bit once.

*Problems encountered (rework):* I first said a failed pop means "discard the half line" and that a full line buffer means "break".

*Root cause:* An empty buffer only means the rest hasn't arrived yet. Discarding destroys a command while it's being types. Breaking on "full" leaves the rest of a long line (and its `\r`) in the buffer with no new notification coming, so `ERR too long` appears one command late. The idea that `used_space` could tell whether a complete line is waiting, was wrong: it counts bytes, not terminators.

*Fix:* `command_buffer`(static local), `buffer_idx` and `line_too_long` persist across wake-ups. Per popped byte, check in order:

a) pop failed -> break and keep the partial line.
b) terminator -> finish the line and keep looping.
c) discarding -> continue.
d) no room (`CMD_LINE_BUFFER - 1`, the last slot kept for '\0') -> set too-long, drop the byte, continue.

(b) must come before (c) so a terminator ends the discarding.

*Problems encountered (next):*
1. The too-long line still echoed its first 63 characters.
2. My `\r\n` test types the literal characters `\`, `r`, `\`, `n`.

*Root cause:*
1. The terminator branch didn't check `line_too_long`. A truncated command can turn into a different valid one (`led 2000000` -> `led 200`).
2. minicom sends what you type, so that wasn't a CR/LF test.

*Fix:* At the terminator: too long -> `ERR too long` (printed at the terminator, when the line has really ended); empty -> nothing; otherwise process. Real test: `print 'abc\r\n' > /dev/ttyUSB0`.

*Verification:* `hello` -> `hello` without `\r`; an empty Enter prints nothing; 70 characters -> only `ERR too long` and the next line works; `abc\r\n` -> exactly one echo. `bad_cmd_lines` is counted onces when too-long starts. `lines_handled` = every complete, non-empty, not-too-long line, valid or not (README definition).

**FreeRTOS Command Processor - Part A step 4: tokenizer:**
*Design decision:* Reused only the Week 23 tokenizer loop, as a stateless `cmd_tokenizer(char *line, char *tokens[], uint8_t capacity, uint8_t *found)` that works in place (writes `'\0'` over spaces) and returns OK or `TOKEN_OVERFLOW`. Removed: the strcmp if-chain, the RPN stack, `classify_token`. `CMD_MAX_TOKENS = 4` (the longest command needs 2).

*Problems encountered:*
1. `is_tokenization_overflow` had no initializer and was typed `uint8_t` but assigned `true`.
2. No prototype in the header.
3. Leftover resets of locals at the end.
4. Two macros for the same 64.
5. `uint8_t command_buffer` needed a `(char *)` cast.

*Root cause:*
1. Reading an uninitialized local is UB. A valid `help` could randomly come back as overflow depending on what the previous function left on the stack. At `-O0`, GCC often doesn't warn.
2. With the `.c` including its own header, a prototype/definition mismatch is a compile error ("conflicting types"); without it, it's silent UB on the board.

*Fix:* Everything initialized at declaration, the prototype in the header, `<stding.h>` included, one size macro, a `char` line buffer (the ring buffer stays `uint8_t`; the task converts each byte once).

*Verification (CGB):*
| Input | Result |
| ----- | ----- |
| `help` | 1 token |
| `led  200` (two spaces) | `led` + `200` at `+5`; both spaces became `'\0'`|
| `rate 50` | 2 tokens, first at `+1` |
| `a b c d e` | `CMD_TOKENIZER_TOKEN_OVERFLOW` |

# 2026-12-12

**Morning:**
- Containued implementing the Stage 2: one command, one reply.

**Evening:**
- Wrote a Linkedin post about that BASEPRI situation.

**FreeRTOS Command Processor - Part A: RX dead because of a HardFault before the scheduler:**
*Problems encountered:* RX didn't work at all. It compiled, but no byte was received.

*Measurements (GDB):*
* My first read, `print/t 0xE000E104`, printed the address in binary, not the register. The correct forms are `x/tw 0xE000E104` or `print/t *(uint32_t)0xE000E104`.
* ISER1 bit 6 (USART2, IRQ 38) = 1. CR1 = 0x202C (UE, RXNEIE, TE, RE). `$basepri = 0x50`.
* Breakpoints after each init: BASEPRI 0 after `usart2_init`, `I2C_Init` and `spi_init`.
* `bt`: `main -> mcp2515_configure -> mcp2515_reset -> osal_delay_ms(2) -> vTaskDelay(3) -> PendSV_Handler -> WWDG_IRQHandler`.
* `p/x $xPSR = 0x21000003` -> exception number 3 = HardFault (0x01 in bits 31:24 in the Thumb bit; 0x20 is the C flag).

*Root cause:* `mcp2515_configure()` ran in `main()` before `vTaskStartScheduler()`. Through OSAL it called vTaskDelay, which asks PendSV to switch away from a current task that doesn't exist yet (the pointer is still NULL). PendSV loaded a stack pointer from garbage -> HardFault. The CPU then spun in the default handler as priority -1, so USART2 could never run.
`"WWDG_IRQHandler"` is only the first name GDB found for the shared weak-alias default handler, not a real watchdog.

*Problems encountered (my wrong fix):* I wanted to lower USART2 below priority 5 because BASEPRI 0x50 masks it.

**FreeRTOS Command Processor - Part A: UART RX hook design:**
*Design decision:*
* Don't override the USART2 handler. Unlike the MCP2515 case, the driver does real generic work (SR snapshot, ORE/FE, the DR read that stops the storm), and an override would duplicate it.
* The driver keeps SR/DR and calls an app-registered hook: `typedef vold (*usart2_irq_callback_t)(bool stored, uint8_t byte)`. The driver never knows a task handle.
* The driver owns the ring buffer (option a), sized from `UART_RX_RING_BUFFER_SIZE`, and the task reads it through `usart2_rx_pop()`.
* Framing-error bytes don't reach the hook.

*Problems encountered:*
1. My first hook type had only `bool res`, with no way to recognize a terminator.
2. I didn't understand the flush race.
3. The `#if` guards didn't match: the register function was in the wider guard that includes `TX_ISR`, but the variable it writes wasn't, so `TX_ISR` projects wouldn't compile.

*Root cause (2):*
* Plan 1, "pop until empty": while a preempted, lower-priority task flushes, `h e` of the next `help` arrive and get flushed too, and the parser gets `lp` -> `ERR unknown`.
* Plan 2: count first, then pop exactly that many.

*Fix:*
* Added `ring_buffer_used_space() = (head - tail) & (max_size - 1)`, correct across the wrap for the same modulo reason as CYCCNT. Example: head 2, tail 1020 -> 6.
* `head` is `volatile uint32_t`, a signle aligned store, so it can't tear.
* Matched the guards: added `usart2_rx_used_space(void)`, `usart2_get_ore_count()`, `usart2_get_fe_count()`.
* `<stdbool.h>` included directly in `uart.h`.
* Hook registered before `usart2_init()`; otherwise a `\r` arriving between the NVIC enable and the registration is stored but never signalled.

*Open design nore:* the fallback default mode `TX_POLL_RX_IRQ` turns RXNEIE on in any project that forgets to set a mode; a TX-only default would fail safe.

**FreeRTOS Command Processor - Part A: the hook must not call the kernel before the scheduler:**
*Problems encountered:* A key pressed during boot reaches the hool between `usart2_init()` and `vTaskStartScheduler()`.

*Root cause:*
* `xTaskNotifyIndexedFromISR` with a NULL handle hits `configASSERT(xTaskNotify)`, or without asserts dereferences NULL.
* Even with a valid handle, `portYIELD_FROM_ISR` pends PendSV with no running task: the same HardFault as before.

*Design decision:* The hook returns early only for `taskSCHEDULER_NOT_STARTED`. My first idea, `== taskSCHEDULER_RUNNING`, would drop terminators during `SUSPENDED`, which the kernel enters briefly inside its own functions (`vTaskDelay`, queue/semaphore/mutex block paths). Notifications are explicitly allowed while the scheduler is suspended. With `== RUNNING`, a rare, random lost command. Needs `INCLUDE_xTaskGetSchedulerState 1` (`configUSE_TIMERS` stays 0).

*Problems encountered (implementation):*
1. I first wrote it as a `configASSERT`.
2. After turning it into a return, I kept the condition `!= NOT_STARTED`.

*Root cause:*
1. A key press during boot is a runtime condition, not a programmable error. Assert for programming errors, retun or count for runtime conditions.
2. An assert states what must be true to continue; a guards return states what makes you stop. With the condition unflipped, the hook returned on every byte once the scheduler ran. GDB showed `head` growing 2 -> 6 -> 15 with `tail = 0` and the CPU in idle.

*Fix:* `if (xTaskGetSchedulerState() == taskSCHEDULER_NOT_STARTED) return;`.

*Verification:* One "woken" per Enter, none while typing.

# 2026-12-11

**Morning:**
- Finished the Stage 1: the design for the project Week 32.
- Updated the MCP2515 driver and now fixing all affected projects.

**Evening:**
- Updated the mcp2515 driver callers.
- Started implementing the Stage 2: the happy path (one command, one reply).

**FreeRTOS Command Processor - Side track: EXTI15_10 driver callback contract:**
*Problems encountered:* In the MCP2515 driver, when a callback is registered, the handler never cleared EXTI_PR bit 15. It only worked because my one callback clears it itself, an unwritten contract.

*Root cause:* If the handler returns with PR still set, the NVIC re-enters it immediately (tail-chaining), thread mode never runs again, and neither do the scheduler or the tasks. The shared vector also serves lines 10-15, and a callback that doesn't check which line fired would apply line-15 logic to every line.

*Fix:*
* The driver reads PR once into `pr_reg` and clears only the bits it saw (write-1-to-clear: `EXTI->PR = bit`, never `|=`, which would also clear other lines' pending bits).
* It passes `pr_reg` to the callback: `void (*)(uint32_t pr_reg)`.
* `can_int_flag` moved out of the generic driver into the application's callback.

TODOs written: lines 10-13 aren't cleared yet; mask `pr_reg` to bits 10-15; move EXTI dispatch into its own module when a second device appears.

**FreeRTOS Command Processor - Side track: one shared driver pin broken three projects:**
*Problems encountered:* After tagging the driver `v1.0.0` (old callback) and `v2.0.0` (breaking: callback takes `pr_reg`), a build loop over all dependents projects gave three FAIL and 2 OK.

*Root cause:* `grep` confirmed Case B: one shared `my_reusable_drivers` checkout, so every driver refactor reaches every project. The failures came from two earlier refactors, not today's change:

* `undefined reference to osal_get_ms / osal_delay_ms`: the old Makefiles predate OSAL and compile no implementation.
* `undefined reference to BMP280_Init ...`: the BMP280 v2 API made the step functions private.

These projects had been broken since the OSAL change; nobody noticed because nobody built them. Also, my toolchain is GCC 13.2.1: a wrong callback signature is only a warning there (it becomes an error from GCC 14).

*Fix:*
* Old Makefiles get `time_baremetal.c` + `systick.c` + the OSAL include path (exactly one implementation, never both).
* Callback signatures updated.
* The dead `can_int_flag` definitions deleted in the 05 projects, in the same commit as the pin bump (deleting them earlier gives a commit that fails to link).
* `day-11-can` turned out to compile the shared driver and read the flag with no callback: the silent case. It got a callback, registered as the first line of `main()`, before the NVIC line is enabled.
* The callback first cleared PR again. Removed: the driver now owns PR, and a second clear can erase a new edge latched in between.

*Verification:* All five build, with no `incompatible-pointer` or `enum-conversion` warnings. Wrote `build_all.sh` (results OK / WARN / FAIL / MISSING, log in an ignored `build_logs/`, exit code 0 only if all OK): `All projects OK - safe to bump the driver pin`.

*Open:* not board-verified yet: 6-integration (BMP280 records go FRESH), 1-queue (CAN frames + TIM2 ticks), day-11 (a CANable frame sets the flag).

**FreeRTOS Command Processor - Side track: BMP280 never measured again (silent runtime bug):**
*Problems encountered:* After porting 6-integration to the BMP280 v2 API, it compiled, but the loop only called `BMP280_Process()`.

*Root cause:* Callibration ends in IDLE, the IDLE/READY cases do nothing, and the only way out is `BMP280_StartMeasurement()`, which nothing called. So the sensor would make zero measurements, and every record would say RETRYING forever. In the old `main.c`, the READY case restarted the cycle automatically. When the state machine moved into the driver, the restart became something the application must call, and no compiler can see that difference.

*Fix:*
* Act on returned `BMP280_ProcessState_t`: IDLE or READY -> `(void)BMP280_StartMeasurement()`; BUSY -> nothing; FAILED -> nothing (don't restart a dead sensor). IDLE is needed too, because the first READY never comes.
* The return value went into `BMP280_Status_t` variable: an enum-to-enum conversion (`-Wenum-conversion`, MISRA 10.3). Fixed the type.
* `configure_res != BMP280_OK` -> `halt_init()`, no `== BMP280_ERROR`.
* Deleted the redundant designated initializer and the `hbmp.state = INIT` write (`Configure` memsets the handle).

*Design decision:* Measured continuously. 6.4 ms max conversion against a record every 75 ms (5 * 15 ms TIM2), so each record is at most ~7 ms old.

**FreeRTOS Command Processor - Part A step 0/1: USART2 RX interrupt, TX polled:**
*Design decision:* RX is interrupt-driven (86.8 µs to read DR, polling can't promise that). TX stays polled behind the printf mutex. Added a named mode `UART_MODE_TX_POLL_RX_IRQ`: CR1 = UE | RXNEIE (bit 5) | TE (bit 3) | RE (bit 2), with TXEIE (7) and TCIE (6) off. I didn't enable RXNEIE by hand in the app, which was the cause of the bootloader byte-stealing bug.

*Problems encountered:*
1. Link error: `undefined reference to vApplicationStackOverflowHook`.
2. How must the ISR handle ORE?

*Root cause:*
1. `configCHECK_FOR_STACK_OVERFLOW` is non-zero in the copied config. The kernel only declares the hook; it's a link error, not a compile error, because `tasks.c` compiles against the declaration and only the linker finds that no definition exists. I defined it (disable interrupts, store the name, loop) instead of turning the check off.
2. USART2 has one vector for all events, and RXNEIE enables both RXNE and ORE.
* Read SR once into a local, count ORE, check RXNE, then read DR once.
* With ORE, the byte is the older valid byte; the one in the shift register is lost. So one byte is counted as lost, not two.
* That single DR read also completes the ORE clear sequence (SR read, then DR read).
* If the ISR counts ORE and returns without reading DR, ORE and RXNE both stay set and the ISR re-enters forever: an interrupt storm. Every task, SysTick and PendSV starve, and in GDB you'd see a fast-climbing ORE counter.
* Rule: every ISR path must clear the condition that caused the interrupt.

* Bytes with a framing error are dropped and counted (`fe_count`); a corrupted byte could otherwise look like `\r`.

*Verification:* Typed `abc` -> CGB: `raw_rx_storage = "abc"`, `{head = 3, tail = 0, max_size = 1024`, `ore_count = 0`.

# 2026-12-10

**Morning:**
- Continued deriving the Stage 1 of the project: priority table, deadlines of the tasks, implementation details etc.

**Evening:**

**FreeRTOS Command Processor - Stage 0: deriving the priority table:**
*Problems encountered:* I wrote a table, then doubted it and couldn't say how to derive priorities.

*Root cause:* 
One rule: the shorter the deadline, the higher the priority, where a deadline means "if this hasn't run by T, something is lost or broken".

* ISRs (NVIC: lower number = more urgent) and tasks (FreeRTOS: higher number = more urgent) are two separate scales. Every ISR preempts every task, so they are never compared with each other.
* For each task, write four columns: wht wakes it, deadline, what's lost if late, run time.
* Rand hard deadlines (late = data lost or receiver broken) above soft ones (late = only looks bad).
* A high-priority task must run briefly and then block.

*Design decision:*

| Task/ISR | Wakes on | Deadline | If late | Run time | Priority |
| ------- | ------- | -------- | --------- | --------- | --------- |
| command | line terminator | human, ~100 ms | nothing lost (bytes wait in the ring buffer | long: a 40-character reply = approx. 3.5 ms of polled TX | task 1 |
| blink | half-period timeout | soft | nothing lost | toggle, µs | task 2 |
| sensor | 500 ms schedule | firm, < 500 ms | stale reading | I2C + compensation, < 1 ms | task 3|
| CAN TX | sensor mailbox | the receiver's timeout | receiver marks the signal lost | SPI writes, tens of µs | task 4 |
| USART2 IRQ | every byte | 86.8 µs (before ORE) | byte lost | a few µs | NVIC 5 |

* CAN sits above sensor because it is the consumer: when the sensor posts, CAN preempts it at once and the frame goes out with no added delay.
* USART2 at NVIC 5 is numerically >= `configMAX_SYSCALL_INTERRUPT_PRIORITY` (5, written as 0x50), so it may call FromISR functions.
* My correction: CAN's run time is the SPI writes, not the 222-270 µs bus time (the MCP2515 sends by itself). USART2's run time is a few µs; 86.8 µs is its deadline column.
* The EXTI15_10 row was removed: in this build the MCP2515 interrupt has no job (CANINTE = 0, the NVIC line disabled).

At this load almost any order meets every deadline. The decision that really matters it putting the long-running command task at the bottom.

# 2026-12-09

**Morning:**
- Done with Week 31's theory. The Week is finished.
- Started learning the task notifications: how they replaces the binary semaphores for one-receiver tasks, the pending notifications that are remembered etc.

**Evening:**
- Finished the theory: task notifications, deferred interrupt processing, benchmark theory.
- Started deriving the Stage 0 of the practical project: design.

**FreeRTOS Command Processor - Stage 0: CYCCNT wrap and unsigned subtraction**
*Calculations:* At 16 MHz, 1 cycle = 62.5 ns. CYCCNY wraps after 2^32 cycles = 268.435456 s = approx. 4.47 min.

Worked example: start = 4,200,000,000, end = 3,000 -> end - start in uint32_t = -4,199,997,000 + 2^32 = 94,970,296 cycles = 5.94 s. Cross-check: 4,294,967,296 - 4,200,000,000 = 94,967,296 cycles until the wrap + 3,000 after it.

*Problems encountered:* I used 2^32 - 1 (the maximum value) as the period, and later added 4,294,967,295 to correct the negative result. Both times the answer was 1 cycle short. 

*Root cause:* The step from `0xFFFFFFFF` back to `0x00000000` is itself one tick, so the modulus is 2^32, not the maximum value.

**FreeRTOS Command Processor - Stage 0: notify on every byte or on the terminator:**
*Design decision:* The ISR notifies only on the line terminator. Bytes wait in the ring buffer until then.

*Problems encountered:*
1. I states "~100 µs per byte" as a cost.
2. I said minicom sends `\n` on Enter.

*Root cause:*
1. The byte period is set by the baud rate, 86.8 µs = 1389 cycles at 16 MHz. The ISR's work doesn't add to it; that period is the budget the ISR must fit inside, or ORE.
2. minicom sends `\r` (0x0D) by default. pyserial translates nothing, so `b"led200\r\n` sends both bytes.

*Calculations (context switches, continuous stream of 11,520 B/s):*
| Notify on | Wake-ups/s | Context switches/s |
| --------- | ---------- | ------------------ |
| every byte | 11,520 | ~23,040 |
| terminator, 64-char lines | ~177 | ~354 |

With per-byte notification the task wakes, finds no terminator, and blocks again on almost every byte.

**FreeRTOS Command Processor - Stage 0: a full ring buffer locks up the RX path:**

*Problems encountered:* What happens when someone pastes a line longer than the ring buffer?

*Root cause:* The ISR is the only code that writes the buffer, so it's the only cide that sees "full". Once the buffer is full, the `\r` can't be stored. The task is never woken, so the buffer is never emptied. Every later command is silently ignored until reset: no crash, no error.

*Design decision (rejected ideas):*
1. "Insert a `\r` as soon as the buffer fills" (my first fix): rejected. It cuts the long line in two, and the tail plus the real `\r` arrives as a second "line". If those bytes happen to form a valid command, the board runs something nobody types. It also breaks the Week 22 ownership rule: once the ISR has advanced `head` past a slot, that slot belongs to the consumer.
2. "Clear the overflow flag when the buffer has space again" (my second idea): rejected. The flag means "this line overflowed", and that ends at the terminator. Also, if the task flushes "until empty" while the ISR is already storing a new line, it swallows the start of the next command.
3. "Event group bit for overflow" (my third idea): rejected. `xEventGroupSetBitsFromISR` defers the work to the timer service task (an extra task switch, and it needs `configUSE_TIMERS 1`), and there is only one receiver.

*Fix (final design):*
* The ISR owns a private "discard until terminator" state and clears it at the terminator.
* At the terminator it notifies with `eSetBits`: a `LINE` bit or an `OVERFLOW` bit at index 1. The notification alone marks the end of the bad line; no `\r` needs to be stored.
* The task receives with `xTaskNotifyWaitIndexed(1, 0, LINE|OVERFLOW`, ...). The read and the clear-on-exit happen in the kernel critical section, so a bit set by the ISR between "read" and "clear" can't be lost.
* `ulBitsToClearOnEntry = 0`, otherwise bits sets before the task reached the wait are erased.
* Binary vs counting take no longer matters: two lines set the same bit once, so the task must loop until no complete line is left.

**FreeRTOS Commands Processor - Stage 0: ring buffer sizing:**
*Calculations:* A burst of 20 commands * ~30 characters = 600 bytes -> the next power of two is 1024 (1023 usable with the reserved-slot design). Starvation tile to fill: 1024 / 11,520 B/s = 88.9 ms.

# 2026-12-08

**Morning:**
- Finished what I haven't done the day before: to analyze the Stage 5 of the Week 31.
- Completed the JOURNAL logs for 02.12, 03.12, 05.12 and started for 06.12. 
- Finished the JOURNAL logs for the Week 31: wrote for 06.12 and 07.12.

**Afternoon:**
- Wrote the README.md for the Week 31 Print mutex project.

**Evening:**

**Problems encountered:**
- (None today) etc

**Root cause at the register level:**
-

# 2026-12-07

**Morning:**
- Wrote a Linkedin post about the deadlock, detect step and fix.
- Finished the Stage 5: event groups. The Week 31 is done.

**Evening:**

**FreeRTOS Printf Mutex - Stage 5: event-group design:**
*Problems encountered:* The planned 3 bits (logger ready, BMP280 calibrated, MCP2515 initialized) didn't survive the question "can any task run before this is finished?".

*Root cause:*
- Logger: `log_init()` runs in `main()` before `vTaskStartScheduler()`, so the line order guarantees it.
- BMP280: nobody depends on it. CAN TX's `xQueueReceive(..., portMAX_DELAY`) already waits for the first reading; the queue is the synchronization.
- MCP2515: `mcp2515_configure()` runs inside CAN TX, without the SPI mutex, while the status task is already running. A press during boot count read EFLG/TEC/REC mid-configuration. That's a real race.

*Design decision:*
- Event group, not a semaphore, even for one condition. A semaphore is consumed by the first take; a bit is state that stays set for every check and every waiter.
- Two bits: `EVENT_GROUP_MCP_READY`/`EVENT_GROUP_MCP_FAILED`. CAN TX sets exactly one after configure. One "finished" bit can't say how it finished, and on a failed configure the chip may be in Configuration mode with cleared contents. `TEC = 0, REC = 0, EFLG = 0x00` would look healthy and be meaningless.
- Status task: OR wait (`waitForAll = pdFALSE`), `EVENT_GROUP_MCP_WAIT_MS` = 300, branch on the returned bits: READY -> read registers; FAILED -> "MCP2515 not configured"; neither -> "init hasn't finished".
- No clear-on-exit: the first press would consume the state, and every later press would wrongly report "init hasn't finished". State bits are set once and never cleared by readers; clear-on-exit is for events.
- Created with `xEventGroupCreateStatic()`, and `event_groups.c` added to SRC.

**FreeRTOS Printf Mutex - Stage 5: implementation bug:**
*Problems encountered:* The status task took SPI before `xEventGroupWaitBits()`, and only the READY branch gave it back.

*Root cause:*
- The task blocked up to 300 ms while holding a mutex.
- On FAILED or timeout it left with SPI held forever, so every CAN TX SPI take would time out and `spi_timeout_counter` would climb endlessly. The init-not-finished test would have triggered exactly this.

*Fix:*
Wait on the bits first, with no mutex (the event group is its own synchronization). Take SPI only inside READY and give it before printing. FAILED and timeout never touch SPI, so nothing can leak.

**FreeRTOS Printf Mutex - Stage 5: verification of all three branches:**
*Verification:*
1. Normal: 11 presses, all printed the three register lines 0 drops, 0 SPI timeouts, 0 failed gives; seq 1 -> 32.
2. Init not finished (lever: `vTaskDelay(10000)` before `mcp2515_configure()`):
- Every press during the delay printed "MCP2515 init hasn't finished", `printed - taken = 300` on all 15 presses.
- The last one at tick 9910; the next press at 10084 read the registers.
- `spi timeout counter = 0`.
- One press printed registers at tick 10003, ~3 ms after the bit was set. The task was woken the moment CAN TX set READY, not when its timeout ran out; polling a flag can't do it.
3. Failed init (lever: `configure_res = MCP_CONFIGURE_ERROR`): every press printed "MCP2515 not configured, printed - taken = 0" (the bit was set since the boot). "CAN TX config fail" every 500 ms. GDB `spi_timeout_counter = 0`.

| Bits at the press | Wait | Result |
| ----------------- | ---- | ------ |
| none (init running) | 300 ticks (timeout) | "init hasn't finished" |
| set while waiting | until set (~3 ms) | registers |
| already set | 0 ticks | registers / "not configured" |

*Measurements:* Every 300, never 299: both readings come from the tick counter in the same tick, so 1 ms resolution hides any sub-tick spread.

*Problems encountered:* `exti0_counter` jumped 18 -> 40 and `failed gives` 0 -> 20 within ~80 ms: 22 edges from one press.

*Root cause:* The RC filter didn't hold for that press; a slow or partial press produced a noisy edge. It's a hardware observation, out of scope this week, and the counters caught it exactly
as designed. The first CAN line was seq 19, not 0: during the 10 s delay, `xQueueOverwrite` kept only the newest reading. Expected, not a loss.

# 2026-12-06

**Morning:**
- Almost finished the Stage 4: implemented the reproduce step, finishing the detect step.

**Afternoon:**
- Finished the Stage 4: detect step and the fix.

**Evening:**
- Found the topic and screenshots to the linkedin post.

**FreeRTOS Printf Mutex - Stage 4: designing the deadlock lab:**
*Problems encountered:* There's no natural log -> SPI order: the log mutex is private and only taken inside `log_printf()`.

*Design decision:*
- Add `log_log()` / `log_unlock()` for atomic multi-line blocks. That's how deadlocks really get it: a conveniance API quietly changes the lock order.
- Status task: log -> SPI (lock, read TEC/REC/EFLG, print). CAN TX: SPI -> log (logs "ok" while holding SPI).
- No recursive mutex (a design smell). Instead, a second function `log_printf_locked()` that neither takes nor gives, and asserts `xSemaphoreGetMutexHolder(handle) == xTaskGetCurrentTaskHandle()`. That needs the handle argument, otherwise "expected an expression".
- `log_lock()` returns a status. The caller must skip the block, and must no unlock, if it failed.
- Shared static helper `log_format_and_send(id, fmt, va_list)`. A helper can't take `...`; it takes a `va_list` like `vsnprintf`. `va_list` is opaque and target-specific; it is only passed, never inspected.
- The SPI mutex covers one CS-framed transaction plus its log call, never a `vTaskDelay`. `load_tx_buffer` + `rts` are locked as one logical unit.
- Deterministic interleaving: a `vTaskDelay` > 500 ms (CAN TX period) inside the status task's log block, before its SPI take. Thais is a deliberate "block while holding" lever, marked TODO.

**FreeRTOS Printf Mutex - Stage 4: bugs while wiring two mutexes:**
*Problems encountered:*
1. CAN TX took SPI every pass and never gave it.
2. `load_tx_buffer` + `rts` were unlocked.
3. The status task ignored `log_lock()`'s result.
4. `log_unlock()` sat inside the SPI-take if.
5. Side effect in `configASSERT(xSemaphoreGive(...))` again.
6. The 500 ms lever was equal to the CAN TX period, not longer.
7. `log_lock()` passed ms as ticks (no `pdMS_TO_TICKS`).
8. The status line was ~160-200 characters.
9. The abort path held SPI across `vTaskDelay(xAbortPeriod)`.
10. An inner `spi_give_result` shadowed the outer one.

*Root cause:*
1. The second pass self-deadlocks on a non-recursive mutex with `portMAX_DELAY`. It would have looked like "the deadlock" ~1 s after boot without any press.
3. On lock failuer, `log_printf_locked()` trips the holder assert and `log_unlock()` gives an unowned mutex.
4. If the SPI take timeout, the log mutex leaks system-wide: the early-exit bug spread across a module boundary.
7. It only worked because the tick is 1 ms.
8. Truncated to 127, so TEC/REC/EFLG and the `\n` were lost.

*Fix:* Give SPI on all three CAN TX paths. Lock and unlock only around a successful `log_lock()`. Store give results before asserting. Use a 600 ms lever. Use `pdMS_TO_TICKS` everywhere. Split the status block into three `log_printf_locked()` lines. On the abort path, give SPI before the delay and re-take it for the EFLG read.

**FreeRTOS Printf Mutex - Stage 4: reproducing the deadlock:**
*Design decision:* `portMAX_DELAY` directly in `log_printf()`'s take (no `pdMS_TO_TICKS` around it) and in the status task's SPI take. `log_lock()` stays at 55 ms: the status task's log take succeeds immediately and isn't part of the cycle.

*Verification:* UART went silent after one press. The sensor task (4) kept running, but it only logs on failure.

GDB holder addresses:

| Mutex | Holder address | Task |
| ---- | ---- | ---- |
| log | `0x200014c0` | `xStatusTaskBuffer` |
| SPI | `0x2000106c` | `xCanTxTaskBuffer` |

Wait-for graph: status -> SPI (held by CAN TX) -> log (held by status).

*Problems encountered:* The first priority reads gave some garbage `268435456`/`4294967295`.

*Root cause:* `(TCB_t *)xCanTxTaskBuffer` casts the struct's contents (the first word, `pxTopOfStack = 0x20001374 <xCanTxStack+692>`) to a pointer. The fix is `((TCB_t *)&xCanTxTaskBuffer)->uxPriority`.

*Prediction vs result:*
* Prediction: status inherits 3 from CAN TX waiting on the log mutex. CAN TX stays at 3, because its waiter is slower.
* Result: status base 2, current 3; CAN TX 3/3.

**FreeRTOS Printf Mutex - Stage 4: detecting and diagnosing it:**
*Calculations:* Longest legitimate SPI hold = CAN TX's 55 ms log wait + ~6 ms "ok" line = approx. 61 ms -> `SPI_TAKE_TIMEOUT_MS` = 200 (x2-3). Rule: an outer mutex held across another mutex's wait needs a longer timeout than that inner wait.

*Design decision:*
- The status task's SPI timeout prints the mutex name and holder name with `log_printf_locked()`; it still holds the log lock.
- CAN TX's log timeout can't print (the log is the failed resource). Pattern: record now, report later. `drop[CAN_TX]++` plus `log_printf_holder` (a `static const char *`) holding the name from `pcTaskGetName(xSemaphoreGetMutexHolder(...))`. It's a pointer, not a copy: one atomic word store, valid while the task exists.
- CAN TX's three SPI takes are finite too, counted in a separate `spi_timeout_counter` (not `drop[]`, which means "log line lost"). On timeout: count and leave the loop immediately. No retry, which would multiply the delay past 500 ms period. No `isLinkDead`, because a busy mutex isn't a dead link.

*Problems encountered:*
1. `xSemaphoreGetMutexHolder(...)->pcTaskGetName()` gave "incomplete type `struct tskTaskControlBlock`".
2. Retry logic with a new 3-attempt counter.
3. After the abort, a failed EFLG take skipped `abort_requested = true` -> the next pass logged a false "CAN TX ok" for an aborted frame.
4. A failed load + RTS take still set `frame_is_pending`/`prev_reading`->"CAN TX ok" for a frame never on the wire.
5. Leaving the loop didn't reset `abort_requested`.
6. Raw `200` (ticks) in three takes.
7. `%s` given a `TaskHandle_t`.

*Root cause:*
1. C has no methods, and `TaskHandle_t` is an opaque pointer whose struct is defined only in `tasks.c`. GDB can see inside; application code can't.

* pcTaskGetName(NULL) returns the calling task's name, so a holder that was already released would record CAN TX itself. A NULL check plus "none" is required.

*Fix:*
* `first_abort = !abort_requested` saved, then `abort_requested = true` right after `bit_modify` (the abort itself).
* `prev_reading`/`frame_is_pending` set only inside the successful load + RTS take.
* Reset the flag on every loop exit.
* `SPI_TAKE_TIMEOUT_MS` through `pdMS_TO_TICKS`.
* `spi_timeout_counter` on the status line.

*Verification (detect run, 600 ms level, 55/200 ms timeouts):*
* seq 13 missing -> `log drop CAN TX = 1`
* `'log.c'::log_printf_holder = "STATUS_TASK"`
* `spi timeout counter = 0`
* No "SPI take timeout" line (CAN TX's 55 ms fires first, as predicted)
* System kept running

A second run gave 2 drops (seq 12-13): the 600 ms hold spans one or two CAN TX periods. `tick = 732` in the first run was another 80-column cut (the second run showed 7083, which first 1 kHz).

**FreeRTOS Printf Mutex - Stage 4: the fix and its proof:**
*Design decision:* Neither task needs both mutexes at once.
* Status task: take SPI -> read EFLG/TEC/REC into locals -> give -> then `log_lock()` -> print -> `log_unlock()`.
* CAN TX: every log call comes after its SPI give.

This breaks the hold-and-wait Coffman condition. A global lock order would break circular wait instead. The rule is "never take a second lock while holding one", which has no order to remember.

*Problems encountered:*
1. The restructure had a stray `}`.
2. `log_unlock()` ran on paths that never locked.
3. The SPI-timeout branch called `log_printf_locked()` without the lock.
4. The 600 ms delay now sat before the SPI take, holding nothing.
5. My "drops stop rising" assumption was wrong.

*Root cause:*
4. A delay that holds no mutex stresses nothing.
5. A 600 ms log hold makes CAN TX's 55 ms take drop from plain contention, cycle or not. The drop counter can't tell a fixed deadlock from a long hold.

*Fix:*
* Unlock only inside a successful lock.
* Use plain `log_printf()` for the single timeout line.
* Level between `log_lock()` and the prints.
* Proof = the reproduce build (both waits infinite) no longer hanging.

*Verification:* Infinite-wait buld, 7 presses: no hang, 0 drops, no seq gaps. A press inside the 600 ms window was stored (two blocks at tick 11006/11627) and one was lost (`failed gives = 1`). After removing the level and restoring the timeouts: 6 presses (two ~400 ms apart), 0 drops, 0 SPI timeouts, 0 failed gives, seq 2 -> 45 continuous.

*Measurements (side finding):*
"CAN TX error" at seq 22, 27, 36 with EFLG = 0x00, each right after the status block.

1. CAN TX waited up to 600 ms for the log mutex.
2. Meanwhile the 1-slot queue got a new reading.
3. After loading + RTS, `xQueueReceive` returned at once.
4. TXREQ was checked µs after RTS, before a 222 µs frame could finish, so it aborted a real frame.

# 2026-12-05

**Morning:**
- Derived the Stage 2: `log_printf()`.
- Implemented the Stage 2. Testing is next.

**Afternoon:**
- Tested the Stage 2.

**Evening:**
- Finished the Stage 3: measure the worst case wait - CAN TX and low-priority inside the `log_printf()`.

**FreeRTOS Printf Mutex - Stage 2: design decisions for log_printf():**
*Design decision 1: format inside the lock, into one static buffer.*

|Type | A: static buffer under the lock | B: buffer on each caller's stack |
| --- | --- | --- |
| Hold time | format + send | send only |
| RAM | 128 B total | 128 B * 4 = 512 B |

Formatting is ~132 µs against up tp ~11 ms of polling send, about 1% more hold, and it saves 384 B. A wins, because TX is polling. With a ring-buffer TX the hold is a few µs, formatting dominates, and B would win. I wrote down the reason, not just the choice. `vsnprintf` still runs on the caller's stack either way (a few hundred bytes). so A does not save that.

*Design decision 2: timeout.*
- First attempt: 11.5 ms worst case -> 15 ms. That's right only for the highest logger.
- Correction: the status task (2) can also be passed by CAN TX (3) and sensor (4) waiters and their lines, plus non-logging CPU work. Worst-case digits: low 101 + CAN TX ~68-69 + sensor fail 37 = 206 characters -> 17.9 ms on the wire.
- Result: x3 margin (covers formatting and preemption) + 1 tick -> 55 ms, one value for every caller.

* A timeout here is a fault detector, not a performance knob. It should never fire in a healthy system, and too tight a value causes false drops. The real cost of one generous value is slow fault detection: the sensor task sits up to 55 ms before it learns something is wrong. That's acceptable against a 500 ms period, and the sentence goes in the design notes.

*Design decision 3: who gets the mutex at the give.* FreeRTOS has no direct handoff.
1. `xSemaphoreGive()` first drops the holder back to its base priority.
2. It moves the highest waiter to Ready.
3. The waiter preempts, because it's higher than the giver's base priority, and repeats its take.

The low task can't re-take in between. The window does exist when waiter and giver have the same priority. That's why the priority drop comes before the wake.

**FreeRTOS Printf Mutex - Stage 2: building the log module:**
*Design decision:* `log.c`/`log.h` contain:
- `log_init(vold)`, called in `main()` before task creation.
- `log_printf(uint8_t id, const char *fmt, ...)` with `__attribute__((format(printf, 2, 3)))`, with restores `-Wformat` checking.
- Static mutex, static 128-byte buffer and per-caller `drop[LOG_ID_COUNT]`, all private to the module.
- A getter for the drops.
- `void` return: no caller can do anything useful with a FAIL. This also avoids MISRA 17.7 `(void)` noise.
- A comment: never call from an ISR.

*Problems encountered:*
1. I asked whether `configASSERT(id)` is enough.
2. I didn't know `va_start`/`va_end`.
3. The first version had no `else` on the take.
4. `configASSERT(xSemaphoreGive(...))`, then `configASSERT(xSemaphoreGive(...) != pdFALSE)`.
5. `log.h` used `uint8_t` without `<stdint.h>`.
6. `void log_init()` instead of (void).
7. To test the timeout path, I proposed removing `log_init()`.

*Root cause / Fix:*
1. `configASSERT(id)` halts on valid ID 0 and passes 7. Use the count sentinel: `configASSERT(Id < LOG_ID_COUNT)`; `<=` would allow `drop[4]`. A negative argument converted to `uint8_t` wraps modulo 2^8 (-1 -> 255) and fails the check. That's conversion, well-defined; signed overflow is the UB one. `uint8_t` fixes the signedness in the signature, while an enum's underlying type is the compiler's choice.
2. `...` can't be forwared. Use `va_list` + `va_start(ap, fmt)` -> `vsnprintf` -> `va_end`. Placed on adjacent lines around the single call, no path can skip `va_end`.
3. A timeout was never counted, so a deadlock would show 0 drops. Fixed with a single-exit structure: if take OK -> format -> send -> one give; else -> count. No early return between take and give. A negative `vsnprintf` result also drops + counts, but still falls through to the give.
4. An assert argument must be safe to delete. With asserts compiled out, the give disappears and the mutex is never released. Store te result in a `BaseType_t`, then assert the variable.
5. A header must include what it uses.
6. Before C23, `()` means "unspecified arguments" (MISRA 8.2).
7. A NULL handle doesn't timeout: FreeRTOS's own assert in `xSemaphoreTake` halts, or with asserts off it faults on a NULL read. A real timeout test needs a valid mutex held longer than the timeout.

**FreeRTOS Printf Mutex - Stage 2: forced-timeout test (LOG_PRINTF_TAKE_TIMEOUT_MS = 1):**
*Prediction (corrected):* sensor 0 (it only logs on BMP280 failure). CAN TX and status drop ~9 of 10 attempts, succeeding only in the last ~1 ms of an 8.85 ms low line (= approx. 11 %). Low task 0.
* My first prediction was wrong: I expected the low task to drop while others hold the mutex. With polling TX the holder never blocks, so a lower-priority task never even gets the CPU to try.

*Measurements:*
* `drop = {0, 1523, 146, 0}`
* `xTickCount = 912493` -> 1825 CAN TX attempts -> 16.5 % success
* `exti0_counter = 153`, status successes 7 -> 4.6 %
* `failed_gives_counter = 0`
* The capture had no inserted lines, and the low task's line numbers ran without gaps from 1863 to 2655.

*Root cause (CAN TX vs status difference):* A 1-tick timeout isn't 1 ms; it ends at the next tick interrupt.
* Status presses land at random within a tick, so the average wait is ~0.5 ms -> 0.5/8.85 = approx. 5.6 % (measured 4.6 %).
* CAN TX's chain starts on a tick (the sensor task's `xTaskDelayUntil`), so it calls take just after a tick and gets nearly the full 1 ms -> approx. 11 %.
* The gap to the measured 16.5 % is unexplained; noted, not chased.

**FreeRTOS Printf Mutex - Stage 2: 10-minute clean run:**
*Problems encountered:*
1. The first run wasn't captured to a file.
2. My suggested `grep -cE '^[0-9]+-+[^-]'` would have counted every line as bad.

*Root cause:*
1. Without `minicom -C`, only the scrollback exists.
2. The driver's `\r` before `\n` counts as "not a dash".

*Fix:*
- `minicom -D /dev/ttyUSB0 -b 115200 -C stage2_clean.txt`. Check with `wc -l` that the file grows. Quit with Ctrl-A X so minicom flushes the file.
- Check: `tr -d '\r' < stage2_clean.txt | grep -cE '^[0-9]+-+[^-]'`.

*Verification:* `wc -l` = 72 460 lines (approx. 10.7 min at 8.85 ms/line), 0 inserted lines, `drop = {0, 0, 0, 0}`, status lines 1 = `exti0_counter` 1. One press is thin evidence; the earlier runs with dozens of presses back it up.

**FreeRTOS Printf Mutex - Stage 3: predicting and measuring the worst-case wait:**
*Calculations:*
- Low line at this point in the run = 5-digit counter + dashes + `\n` = 101 characters + driver `\r` = 102 * 86.8 µs = 8853.6 µs.
- DWT `CYCCNT` at 16 MHz: 1 cycle = 62.5 ns; divide by 16 for µs.

*Problems encountered (formatting measurement):*
1. `start` was read at the top of `log_printf()`, before the take, so a waiting caller's ~8.8 ms ended up in "formatting".
2. All tasks overwrote one variable with their latest sample.

*Fix:* The window covers only `va_start` -> `vsnprintf` -> `va_end`. It updates only for `LOG_LOW_ID` and keeps max/min. The ID filter alone makes it single-writer; the mutex is a second guarantee.

*Measurements:* formatting mix 2114 cycles = 132 µs (clean), max 7986 = 499 µs (includes preempting inside the window).

*Problems encountered (prediction):* I added formatting on top: 8853.6 + 132 + 7 = approx. 9.0 ms.

*Root couse:* That double-counts. At the give, 2 bytes (~174 µs) are still draining in the USART. The low task re-takes and formats the next line while the hardware drains. 132 µs < 174 µs, so formatting is hidden. My own Stage 1/2 data (113 lines/s = approx. 8.85 ms per line) already showed it.

*Design decision (prediction):* typical worst case = 8.86 ms (141 760 cycles). Bound when formatting is preempted: 8853.6 + (499 - 173.6) = 9.19 ms (~147 000 cycles).

*Fix (wait measurement):*
Split the take out of the if: read CYCCNT -> take into a `BaseType_t` -> read CYCCNT -> if. Record only for `LOG_CAN_TX_ID` and only on a successful take. Renamed the variables to `measured_mutex_wait_max/min`, so the GDB output can't be confused with the formatting numbers.

*Prediction vs result:* max 142 477 cycles = 8.905 ms, inside [8.86, 9.19]. min 3 317 cycles = 207 µs, not "a few hundred cycles": CAN TX almost never finds the mutex free. A plausible but unproven explanation: tick and UART share the HSI, so the arrival phase repeats.

# 2026-12-04

**Morning:**
- Tested the breadboard with the multimeter.
- Finished the Stage 1 and tested it.

**Evening:**

**Problems encountered:**
- (None today) etc

**Root cause at the register level:**
-

# 2026-12-03

**Morning:**
- Finished the Stage 0: the design is done.
- Started the Stage 1: show the race. Removed the logger parts from the project.

**Evening:**
- Continued implementing the Stage 1: fixing the buffers and UART.

**FreeRTOS Printf Mutex - Stage 0: Q3, mutex vs gatekeeper:**
*Problems encountered:*
1. I said the gatekeeper decouples the sender "since the peripheral is taken".
2. I said entries on a full queue are "dropped".

*Root cause:*
1. The sender never touches the UART at all. Its cost is copying into the queue, which doesn't depend on baud rate.
2. Nothing is dropped automatically; the outcome depends on the send timeout. Timeout 0 means the message is lost (unless counted). A non-zero timeout means the sender blocks until the gatekeeper drains a slot at UART speed, which re-couples it to the UART.

**FreeRTOS Printf Mutex - Project setup: from gatekeeper to direct printing:**
*Design decision:* New folder `05-freertos/3-printf-mutex/`, copied from Week 30. Week 30 stays intact as the gatekeeper reference for comparison.
* Removed: `vLoggerTask`, `logQueue`, `sendEntryToQueue()`, the priority-inversion mode.
* Kept: drivers, sensor / CAN TX / status tasks, `sensorQueue`, static allocation, the overflow hook.
* Logging uses polling TX, so the hold is calculable and the race is visible. 
* Format buffers are local to each task, not global. A global buffer would add a second race on the buffer itself and hide the clean UART race.

*Problems encountered (first conversion):*
1. Every branch formatted into `buffer` and nothing sent it. `(void)len;` was hiding the "set but not used" warning that pointed straigh at it.
2. The status line printed `arg0..arg2` but passed the UART counter as `arg3`, so it always showed 0. All of those counters belonged to the Week 30 gatekeeper anyway.
3. `LogEvent_t` + `task_ConfigureLog()` packed values into a struct only to unpack them on the next line.
4. Logger leftovers (`xLoggerStack`, queue storage) still took RAM, and a half-removed `#if (COMPILATION_MODE == NORMAL_MODE)` remained.
5. I was still calling the buffered `usart2_tx_write()` (512-byte ring + TX ISR). With 4 unprotected producers, that would show a head-index race and drops, not cut lines.
6. Format mismatches: `%02lX` with  a `uint8_t`, `%ld` with a `uint32_t` cast.

*Fix:*
* Format straight from the variables.
* The status line shows tick, `exti0_counter` and `failed_gives_counter`.
* The `#if` switch is removed everywhere.
* Switched to `usart2_write_string()`: waits on TXE before each byte. `\n` in the strings; the driver adds '\r', so there's no `\r\r\n`.
* Confirmed: `UART_MODE_TX_ONLY` sets only UE + TE, with no TXEIE and no NVIC enable, so there's exactly one kind of writer on DR.

**FreeRTOS Printf Mutex - Stage 1: showing the race:**
*Design decision:* A temporary priority-1 task (strictly lowest, so no time slicing) prints one ~101-character line (`<counter>----...`) in a forever loop with no delay. It's almost always mid-line, and recognizable filler makes insertions obvious. Marked TODO.

| Task | Priority |
| --- | --- |
| sensor | 4 |
| CAN TX | 3 |
| status | 2 |
| low | 1 |

*Problems encountered:*
1. Lines ended in fragments line `cou7`, `=2`, and some rows were a signle digit.
2. My answer "the tick alone switches tasks mid-line" was wrong.

*Root cause:*
1. The terminal cut every line at column 80, and whatever came after kept overwriting the last column. It's a display artifact, not a race. Fixed with minicom `-w`/Ctrl-A W.
2. If the 1 ms tick alone caused switches, every line would be cut every millisecond. With all priorities different, time slicing has nothing to rotate. A mid-line switch happens only when a higher-priority task becomes ready:
* CAN TX insertion: the tick handler wakes the sensor task (4) via `xTaskDelayUntil` -> it posts to `sensorQueue` -> CAN TX (3) unblocks -> it preempts low (1).
* Status insertion: EXTI0 -> `xSemaphoreGiveFromISR` -> `portYIELD_FROM_ISR` -> status (2).

*Measurements:* CAN TX cuts at lines 9498 -> 9552 -> 9606, i.e. ~55 lines per 500 ms = approx. 9 ms per line. Predicted: 101 * 86.6 µs = approx. 8.8 ms.

# 2026-12-02

**Morning:**
- Learned the theory for the Week 31: mutexes, event groups, shared resource protection, deadlock detection.

**Evening:**
- Started deriving the Stage 0: design (theory questions etc).

**FreeRTOS Printf Mutex - Stage 0: paper Q1, hold time and what bounds the wait:**
*Calculations:* 115200 baud, 8N1 -> 1 bit = 8.68 µs, 1 character = 10 bits = 86.8 µs. A 60-character line = 5.208 ms of mutex hold in polling TX.

*Problems encountered:* My conclusions after the correct math were wrong in three ways:
1. I called a 5.2 ms hold "extremely bad practice".
2. I said the priority-5 task is "starved".
3. I named the limiting mechanism as "queue + TX ISR".

*Root cause:*
1. A 5 ms hold is exactly what a mutex is for. It only blocks tasks that want the UART; every other task and every ISR keeps running. A 5 ms critical section would be bad, because it masks interrupts and freezes everything. Whether 5.2 ms is acceptable depends on the waiter's deadline, not on the number itself.
2. Starvation means a task never gets the CPU. This is a bounded blocking: bounded priority inversion.
3. I mixed two separate levers.
- How long the mutex is held. This is my "queue + TX ISR" idea, which shortens the hold to microseconds.
- Whether anything can stretch the hold. This is priority inheritance. The <= 5.2 ms bound only holds if no middle-priority task (sensor, CAN TX) can preempt the holder.

**FreeRTOS Printf Mutex - Stage 0: the ring-buffer variant:**
*Problems encountered:* I said the buffer indices are touched by "the three tasks, the TX ISR and I believe something else". I also called the TX interrupt the "CAN TX ISR".

*Root cause:* "Touches" mixes reading and writing.
- `head` is written by producers and read by the ISR.
- `tail` is written by the ISR and read by producers for the full-check.

Nothing else touches them.

*Design decision:*
- The mutex makes it SPSC. It turns three producers into one at any moment, so from the ISR's side it is my Week 20 SPSC buffer again, and the indices need no critical section. The mutex stays, but the hold shrinks from 5.2 ms to a few µs of copying.
- Ordering. Write the data bytes first, then publish `head`. The compiler may reorder non-volatile data stores after a volatile `head` store. A compiler barrier between the two is enough: single-core M4 with the ISR on the same core, so no DMB is needed. A fully volatile buffer also works, but it forces order on every byte.
- TXEIE in CR1. No extra "first entry" flag is needed: the ISR stops when `head == tail`, and the task sets TXEIE after every write. Only the task's read-modify-write can be split, because a task can't interrupt the ISR.
* If the ISR touches only TXEIE: the task's stale write-back sets TXEIE = 1 on an empty buffer. The result in one spurious interrupt that clears it again. Harmless.
* If the ISR also changes another CR1 bit (e.g. TCIE): the task's write-back restores the stale value and the ISR's change is lost.
* Rule: either the ISR only touches TXEIE, or the task's CR1 read-modify-write goes inside a short `taskENTER_CRITICAL()`.
- Full buffer. Drop and count, never block, otherwise a high-priority logger is coupled to UART speed again. Check space for the whole line before copying, so you never get half a line glued to the next. `dropped_lines` is written only by producers holding the mutex, so it's single-writer. 

**FreeRTOS Printf Mutex - Stage 0: Q2, logging from the CAN RX ISR:**
*Problems encountered:* I said correctly that an ISR can't use a mutex (no blocking, no owner, no inheritance) and that printf doesn't belong in an ISR, but i didn't say why. I proposed a binary semaphore for the handoff.

*Root cause:* Printing 5.2 ms inside the CAN RX ISR at 500 kbit/s lets frames keep arriving while the MCP2515 can't be drained. A binary semaphore carries only 0/1, so it can't carry the CAN ID or DLC, and two frames before one take merge into one line.

*Calculations:* 222 µs per 8-byte frame (111 bits, unstuffed). 5200 / 222 = 23.4, so 23 complete frames arrive. Use floor for "frames that arrived", ceil for "time needed". Unstuffed frames are the shortest, so 23 is the worst case.

# 2026-12-01

**Morning:**
- Finished the Week 30 README.md.
- Repeated and learned the theory about mutexes vs binary semaphores, priority inversion.
- Learned about the Mars Pathfinder (1997) and its fascinating priority inversion history.

**Evening:**

**Problems encountered:**
- (None today) etc

**Root cause at the register level:**
-

# 2026-11-30

**Morning:**
- Wrote the greater part of the Week 30 README.md.

**Evening:**
- Continued writing the Week 30 README.md.

**Problems encountered:**
- (None today) etc

**Root cause at the register level:**
-

# 2026-11-29

**Morning:**
- Completed the JOURNAL logs for 18.11, 19.11, 20.11, 21.11 and 22.11.
- Completed the JOURNAL logs for 23.11 and 24.11.

**Afternoon:**
- Completed the JOURNAL logs for 25.11, 26.11, 27.11 and 28.11.

**Evening:**

**Problems encountered:**
- (None today) etc

**Root cause at the register level:**
-

# 2026-11-28

**Morning:**
- Made the slow USART logger experiment. The Stage 5 is done.
- Finished the Stage 6, the priority inversion experiment. The Week 30 is done.

**Afternoon:**
- Wrote a Breadboard Circuit README section.
- Wrote a Linkedin post about the priority inversion in the Week 30.

**Evening:**
- Started compliting the JOURNAL logs: done for 17.11, halfway through 18.11.

**FreeRTOS Sensor Node - Stage 5: fault injection, slow CanTxTask:**
*Prediction vs result:*
* Prediction: +2 s after each frame. The mailbox keeps only the newest reading, so seq steps by 4, TX ok comes every 2 s, SensorTask keeps 500 ms, there is no drop counters, and no TX errors.
* Result: seq 0, 4, 8, ..., 76, TX ok every 2 s, all status counters 0.

**FreeRTOS Sensor Node - Stage 5: fault injection, slow LoggerTask:**
*Calculations:* The "bathtub". In: CanTxTask 2 events/s + 5 presses/s = 7/s. Out: 1/0.3s = approx. 3.3 lines/s (the +300 ms dominates; UART time is ~4-11 ms per line). Net +3.7/s, so the 6 slots fill in ~1.6s. Break-even is ~1.3 presses/s. Without presses: 2 in, 3.3 out, so the queue doesn't fill.

*Prediction vs result:*
*Prediction:* CanTxTask's drop counter rises. StatusTask's own lines vanish without a trace (NULL counter). `logQ wait` is captured at the press, not when printed. CAN timing unchanged.
*Result:* 
* `logQ wait` climbed 0 -> 2 -> 3 -> 5 and stayed at 5.
* The missing TX ok lines on minicom (seq 19-23, 25-26, 28-35, 37) = 16, and the final status line showed CanTxTask drops = 16. 16=16.
* The decoder showed seq 3 -> 73 continuous, dt ~510 ms, 0 gaps.

**FreeRTOS Sensor Node - Stage 6: priority inversion experiment:**
*Problems encountered:*
1. The test task functions ran once and returned.
2. All three tasks started Ready at the same time.
3. The `PI_LOCK_TYPE` `#if` wrapped L's and H's take/work/give code, and the initial give in `main()` sat outside the `#if`.
4. A `%u` format for a `uint32_t`.
5. `PRIORITY_STATUS_TASK` had drifted to 1.

*Root cause:*
1. A FreeRTOS task must never return; on CM4 it jumps to the kernel's task-exit error handler.
2. H (4) runs first, finds the lock free, waits 0, and no inversion ever occurs. The order must be forced : L takes first, H blocks on it, then M wakes.
3. The take/give API is identical for both lock types, so the task code must be identical for a fair comparison. Only creation differs. In the mutex build, L did nothing, `wait` didn't exist, and `main()` gave a NULL handle.

*Fix:*
* `for(;;) vTaskDelay(portMAX_DELAY);` at the end of each test task (for `vTaskDelay`, `portMAX_DELAY` is ~49 days, not "forever", hence the loop).
* Start offsets: L immediately, H blocks 10 ms, M blocks 20 ms.
* `#if` only in main(): binary = `CreateBinaryStatic` + initial give (it starts empty); mutex = `CreateMutexStatic`, no give (it starts available).
* `configUSE_MUTEXES 1`.
* L and H take with `portMAX_DELAY`. L's result is asserted, which catches a missing initial give. H's wait is the measurement.
* `wait = t_after - t_before` (unsigned subtraction is safe across wrap). Give first, then log.
* New `EVT_PI_RESULT` (arg0 = wait ms, arg1 = lock type). L and M spin on elapsed ticks (real CPU work; a delay would block and nothing would happen).
* Compile switch `COMPILATION_MODE` (NORMAL/PRIORITY_INVERSION_TEST); Status restored to 2.

*Prediction vs result:*
| Lock | Predicted | Measured | Timeline |
| ---- | --------- | -------- | -------- |
| binary semaphore | ~210 ms | 210 ms | 0 L takes -> 10 H blocks (no owner, so no inheritance) -> 20 M (3 > 2) preempts L and spins 200 ms -> 220 L resumes, its wall-clock loop is already past 50, it gives -> H: 200 - 10 |
| mutex | ~40 ms | 40 ms | 0 L takes -> 10 H blocks, L inherits priority 4 -> 20 M stays Ready (3 < 4) -> 50 L gives, drops to 2 -> H: 50 - 10; M runs after H |

# 2026-11-27

**Morning:**
- Finished the Stage 4.
- Tested single presses as well as burst experiment. Works.

**Evening:**
- Closed the Stage 4.
- Made the part of the Stage 5: Slow CanTxTask.
- Started deriving the Slow LoggerTask part.

**FreeRTOS Sensor Node - Stage 4: StatusTask bugs:**
*Problems encountered:*
1. StatusTask did take -> work -> give (with comments about a "shared resource").
2. `xTaskCreateStatic(vSensorTask, "STATUS_TASK", ...)`.
3. `sendEntryToQueue` always incremented `canTxTask_drop_counter`, and my first fix was `if (event_id != EVT_BUTTON_STATUS)`.
4. Then the helper took a counter pointer, and StatusTask passed NULL.

*Root cause:*
1. That's the mutex pattern applied to a signal. The task gives back its own token, the next take succeeds immediately with no press, StatusTask (2) never blocks, `logQueue` fills in µs, and LoggerTask (1) never runs. minicom shows nothing, not even the CAN lines, although Sensor and CanTx keep working. Same symptom as the missing `spi_init`.
2. A copy-paste slip: two SensorTasks on the same hbmp and I2C bus, and no StatusTask at all.
3. StatusTask's drops were reported as CanTxTask's, and the counter had two writers: the exact `x++` race from Stage 0. The `event_id` check made a generic helper depend on its callers.
4. `(*NULL)++` is invisible until the first time the queue is full, then it writes to 0x0 and HardFaults. That's exactly the overload Stage 5 creates.

*Fix:*
1. For signalling, the ISR only gives and the task only takes.
2. `vStatusTask`.
3-4. `sendEntryToQueue(&entry, &my_counter)` with `if ((res == errQUEUE_FULL) && (counter != NULL))` (short-circuit). SensorTask now uses the same helper, so there's one send policy in one place. StatusTask passes NULL: its own failed sends can't be reported anyway.

*Verification:* One status line per single press, all drop counters 0, `logQ wait` up to 1-2 when clicking fast.

**FreeRTOS Sensor Node - Stage 4: lost-event experiment (binary semaphore saturation):**
*Prediction vs result:* I predicted 1 status line for a burst StatusTask's delay. The correct answer is 2:
- Press 1 is taken immediately (bowl 1 -> 0) and StatusTask enters its delay.
- The first give during the delay succeeeds (bown 0 -> 1); al later gives fail.
- After the delay: line 1, then the take finds the saved token: line 2.

`xSemaphoreGiveFromISR` on a full binary semaphore doesn't overwrite. It returns `errQUEUE_FULL` and the event is gone.

*Problems encountered:* I wrote `vTaskDelay(20000)`, which is 20 s at 1 kHz, not 2 s, and my first log snippet ended before the second line appear.

*Fix:* Use `pdMS_TO_TICKS(20000)`, never raw ticks. Added `failed_gives_counter` in the ISR (checking the give's return value) to measure losses directly.

*Measurements:*
* Status lines at seq 43 and seq 80: 40 frames * 500 ms = 20 s apart.

| Count | Value |
| ----- | ----- |
| EXTI interrupts (= presses, thanks to the RC filter) | 178 |
| failed gives | 175 |
| successful gives | 3 |
| token taken (2 lines printed + 1 in its delay) | 3 |

# 2026-11-26

**Morning:**
- Finished implementing the Stage 3. 
- Tested the Stage 3.
- Built a breadboard circuit for the Stage 4: button, binary semaphore and StatusTask.

**Evening:**
- Implemented the PA0 EXTI0 button initialization function.

**FreeRTOS Sensor Node - Stage 3: verification and bus fault test:**
*Verification:* `decode_frame.py` for 10-11 minutes: "Gaps detected: 0". Clean wrap `seq 255 -> 0` without a false gap (the modulo-256 check works). Values 24.2 °C and 1020.2 hPa.

*Measurements / Root cause (dt = 510 ms, not 500):* STM32 ticks are exactly 500 apart, but the PC measures ~510 ms. The STM32 runs on the HSI (16 MHz RC, no PLL/HSE yet), so its clock is ~2 % slow. DS10314: +-1 % at 25 °C (factory), -4/+4 % over -10...85°C. The CAN bit rate is unaffected (the MCP2515 has its own 8 MHz crystal), and the UART tolerates a few percent. The fix is HSITRIM (to +-1 %) or the 25 MHz HSE crystal on the board, as a later topic.

*Problems encountered (fault test):* Unplugging the CANable's USB crashed the decoder (`OSError: [Errno 100] Network is down`): `can0` disappears on the PC. That's a PC-side artefact, not firmware. The wires are in screw terminals, so I couldn't pull them.

*Fix:* `sudo ip link set can0 down`, so the CANable stop ACKing without any rewiring, then `up type can bitrate 500000`. minicom is the observer.

*Measurements:*
* TX ok up to seq 60, TX error for 61-80 (20 lines, one per period), TX ok again from 81. The error lines fill the gap exactly.
* EFLG = 0x15 = 0001 0101 -> EWARN (bit 0), TXWAR (bit 2), TXEP (bit 4), no TXBO. TEC passed 96 and reached 128, and stayed error-passive. This matches the Stage 0 prediction for a lone transmitter.

**FreeRTOS Sensor Node - Stage 4: EXTI0 setup and bounce measurement:**
*Problems encountered:*
1. `volatile exti0_counter = 0;` (no type).
2. I named the semaphore handle `xSemaphoreHandle`.
3. The init order needed fixing.

*Root cause:*
1. Implicit int was removed in C99, so it gives a warning (an error on newer GCC).
2. With `configENABLE_BACKWARD_COMPATIBILITY 1`, FreeRTOS defines `xSemaphoreHandle` as a macro for `SemaphoreHandle_t`. Confirmed: setting it to 1 gives `'SemaphoreHandle_t' redeclared as different kind of symbol`. It only compiled because backward compatibility was 0.
3. Without clearing RTSR, a leftover rising trigger (bootloader, re-init) would fire on every release. Without clearing PR before ISER, an edge latched during configuration fires the ISR once with no press.

*Fix:*
* Clocks -> PA0 input, `PUPDR = 00` -> `EXTICR1` port A -> FTSR set, RTSR explicitly cleared -> priority `BUTTON_IRQ_PRIORITY << 4` -> IMR -> clear PR (write-1) -> ISER.
* The semaphore is created (`xSemaphoreCreateBinaryStatic`) before `button_init()`.
* Renamed the handle to `xButtonSemaphore`. Backward compatibility stays 0 for new projects.

*Measurements:*
| Setup | Presses | EXTI0 interrupts |
| ----- | ------- | ---------------- |
| no capacitor | 10 | 25 |
| 10 kOhm + 1 µF (τ = 10.5 ms) | 10 | 10 |

Extra falling edges come from both ends of a press: re-closures during the press bounce and during the release bounce. The RC filter keeps the voltage from recovering above V_IH between bounces.

# 2026-11-25

**Morning:**
- Implemented the CanTxTask. The refactoring is next.

**Evening:**
- Continued working on CanTxTask and fixing its bugs.

**FreeRTOS Sensor Node - Stage 3: frame layout and CanTxTask design:**
*Design decision:* One frame instead of Week 21's two (0x100 temperature, 0x101 pressure).

| Byte | Content |
| ---- | ------- |
| 0-1 | temperature int16, 0.01 °C, MSB first (explicit narrowing from int32) |
| 2-5 | pressure uint32, Q24.8 Pa, MSB first |
| 6 | seq uint8 (alive counter, wraps 255 -> 0) |
| 7 | reserved = 0 (room for a CRC-8) |

ID 0x100, DLC 8

Why one frame: one TX buffer means one TXREQ check, and temperature and pressure travel as one consistent snapshot. The receiver detects a gap with `(new - old) mod 256 != 1`.

Other decisions:
* `EVT_CAN_TX_OK` meaning: with check-before-load, success is only known at the next reading. TXREQ clear and not aborted by me means frame N - 1 was sent, so it's logged ~500 ms after the fact. CanTxTask keeps the previous reading and a `frame_pending` flag as locals.
* Logging: SensorTask logs only failures; CanTxTask's TX_OK line carries seq, temperature and pressure. `EVT_SENSOR_READ_OK` was deleted.
* seq comes from SensorTask, carried in the reading. A counter assigned downstream of the loss point would hide the loss (42, 43 instead of 42, 44).
* Wake-up order: `xQueueOverwrite` makes CanTxTask (3) Ready, but SensorTask (4) keeps the CPU until it blocks a few µs later. Then CanTxTask runs before the logger (1).
* `SensorReading_t` != the wire format: native little-endian, 16 bytes, includes the tick. The frame is packed byte by byte with shifts. Never `memcpy` a struct onto the wire.
* Two failure signatures: a seq gap = a frame lost in transport; a failed reading = no frame at all, which the receiver's timeout monitor catches.
* New events: `EVT_CAN_CONFIG_FAIL` (the controller never came up; EFLG is meaningless and the MCP2515 isn't touched) and `EVT_CAN_TX_DEAD`.

**FreeRTOS Sensor Node - Stage 3: CanTxTask bugs:**
*Problems encountered:*
1. Temperature packed from bits 31-24 and 23-16 (I misread "MSB first").
2. The abort wait used `xTaskDelayUntil(&xLastAbortWake, 2)`, with the wake time captured once before the loop.
3. The config-fail event logged `prev_reading.seq`.
4. In the abort retry loop, the second check (TXREQ clear because the abort finished) overwrote the entry with TX_OK.
5. `abort_requested` was declared before the main loop and never reset.
6. A shared `retry` plus one shared send left the success path unsent (the `break` skipped it) and logged one failure up to 4 times.
7. The dead path sent stale entries or nothing.

*Root cause:*
1. For 24.54 °C, `temp = 0x00000996`; bits 31-16 = `0x0000`, so the bus always carried 0. "MSB first" is the byte order on the wire, not which bytes to take: narrow to the low 16 bits (0x0996), then send `0x09`, `0x96`.
2. Minutes later, `last + 2` is long past, so it returned immediately (the catch-up behavior) and didn't wait.
3. `prev_reading` is never assigned on the config-fail path: uninitialised stack.
4. "TXREQ clear" means sent only on the first check; after an abort it means "abort finished".
5. Once set, every later success was logged as the old TX_ERROR.
6. One variable shared by many paths, where each path had to remember to set it and send it.

*Fix:*
2. A one-of wait uses `vTaskDelay`, not `DelayUntil`.
3. Log `current_reading.seq`.
4-5. Track `abort_requested` per attempt, reset on every exit.
6. Every outcome builds and sends its own event at the point where it's decided: TX_OK before the `break`; TX_ERROR only on the first abort; TX_DEAD for each reading after 4 failed checks (e.g. dead SPI where MISO floats high and reads `0xFF`). The loop is bounded.

* Also: explicit (`uint8_t`) for seq, the logger casts `arg1` back to `int32_t`, and the `xQueueReceive` result is checked.

*Tooling:* Wrote `decode_frame.py` (python-can, `struct.unpack(">hIBB")`): prints seq, °C, hPa and dt; flags gaps mod 256; prints the gap total on Ctrl + C. Later added `excepr can.CanOperationError.`

**FreeRTOS Sensor Node - Stage 3: system completely silent (missing spi_init):**
*Problems encountered:*
Flashed it: no CAN frames and nothing at all on minicom, although the logger had worked in Stage 2.

*Root cause (register level):*
`spi_init (SPI_BR_8)` was never called in this project. SPI1 was not clocked or enabled, so its SR read 0, and TXE/RXNE never set. `spi_transfer` waits on those flags with no timeout, so CanTxTask (priority 3) spun forever inside `mcp2515_reset()`. A non-blocking priority-3 task starves LoggerTask (1). SensorTask (4) kept running, but successful readings now go only to the mailbox, so it was silent too.

*Fix:* `spi_init(SPI_BR_8);` in `main()` after `I2C_Init()`. TODO: a timeout in `spi_transfer`.

# 2026-11-24

**Morning:**
- Tested the breadboard circuit with the multimeter.
- Tested the "can-sensor-node" application after the osal refactoring. Works.
- Refactored the MCP2515 (for the Stage 3) and UART drivers.
- Bumped submodules.

**Evening:**
- Continued working on Stage 3: Sensor queue.

**FreeRTOS Sensor Node - MCP2515 driver: mcp2515_configure() and a preprocessor trap:**
*Problems encountered:*
1. The new `mcp2515_configure()` didn't call `mcp2515_reset()`.
2. `#if (MCP_INTERRUPT_MODE == MCP_INTERRUPT_ENABLED)`, where the option names were defined only in `app_config.h`.
3. Unused CNF/CANCTRL readbacks.
4. `mcp2515_init()` (EXTI15/NVIC) ran even in interrupt-disabled mode. 
5. Tagged `v2.0`, then added the missing header declaration afterwards (`git status`: "HEAD detached from v2.0").

*Root cause:*
1. CNF1-3 are writable only in Configuration mode. After an STM32 reflash with the MCP2515 still powered and in Normal mode, the CNF writes are silently ignored.
2. In `#if`, an undefined identifier evaluates to 0. If mcp2515.c doesn't see `app_config.h`, the mode falls back to 0, `ENABLED` is undefined = 0, `0 == 0`, and interrupts get enabled: the opposite of the intended default.
5. At tag `v2.0`, mcp2515.c defined `mcp2515_configure` but mcp2515.h did not declare it.

*Fix:*
- Reset first, then a CNF readback compare that returns `MCP_CONFIGURE_ERROR` on mismatch (a cheap SPI/chip test: a loose MISO shows up as a clear error instead of a node running at the wrong bit rate). Mode change polled with a 10 ms timeout. The interrupt setup is inside the `#id`.
- The driver owns its option names (mcp2515.h, same fix in uart.h); `app_config.h` only selects one. Added `-Wundef`.
0 CNF values moved into `app_config.h` with the derivation: 8 MHz osc, BRP = 0 -> Tq = 250 ns; SyncSeg 1 + PropSeg 2 + PS1 3 + PS2 2 = 8 Tq = 2 µs = 500 kbit/s, sample point 75%.
- Tagged `v2.0.1` on the fixed commit. A published tag is never moved.

# 2026-11-23

**Morning:**
- Finished refactoring the BMP280 driver.
- Finished the Stage 2: real BMP280 inside the Sensor Task.

**Evening:**
- Built a breadboard circuit and tested the Stage 2: both normal and error (pulled out the SDA wire) paths. 
- Built a breadboard ciruit for the Stage 3: CanTxTask + mailbox.

**FreeRTOS Sensor Node - BMP280 driver v2: moving the state machine into the driver:**
*Problems encountered:*
I had copied the BMP280 state-machine `switch` from `main()` into a new project for the 4th or 5th time. Moving it into `BMP280_Process()` caused a series of bugs:
1. `&hbmp` copied into a function where `hbmp` is already a pointer, which gives `BMP280_HandleTypeDef **` and writes into the stack.
2. `hbmp = NULL;` in `BMP280_Configure` to "zero" the struct.
3. Configure set 5 fields, while the handle is a task-stack local, so the rest was garbage.
4. `BMP280_Process` had no `return` at the end.
5. A NULL check returned `BMP280_ERROR` from a function returning `BMP280_ProcessState_t`.
6. After removing the per-measurement resets from READY, measurement #2 timed out, and moving them back into the READY case didn't help.
7. `StartMeasurement` read `hbmp->state` before its NULL check.
8. I needed a decision on what follows calibration.

*Root cause:*
2. It only changed the local copy of the pointer. The next line writes through NULL to address 0, the flash alias, which faults.
3. If `request_status` happened to equal `REQUEST_FIRED`, `Init`'s first call would wait for a transaction that was never started.
4. Undefined behaviour: the caller reads whatever is in r0.
5. `BMP280_ERROR = 1 = BMP280_PROCESS_BUSY`, so the caller loops forever. C converts between enums silently.
6. `measure_start_tick_status` stayed `ALREADY_CAPTURED` from measurement #1, so `osal_get_ms() - measure_start_tick >= 15` was true on the first poll (~500 ms stale). In the RTOS the READY case never executes: the transition into READY happens inside COMPENSATE, and SensorTask stops calling Process once in sees READY. The bare-metal super-loop always passed through READY once, which hid the dependency.
8. Going to READY right after calibration would report "reading ready" before any measurement had happened.

*Fix:*
- `BMP280_Configure()`: NULL checks, `memset(hbmp, 0, sizeof(*hbmp))`, then explicit `request_status`/`measure_start_tick_status`, and it returns a status.
- `StatusMeasurement()`: NULL check first, accepted only in IDLE or READY, and it resets `retries`, `measure_start_tick`, the tick status and `request_status`. It runs exactly once per measurement, whatever the caller's loop looks like.
- `Process()`: runs one step, then a second `switch` over all states (checked by `-Wswitch-enum`) maps the state to IDLE/BUSY/READY/FAILED, with `return FAILED` after it for corrupted state values.
- Calibration ends in IDLE (calibrated, no reading yet).
- Step functions, `enter_error` and the compensation are `static` and removed from the header (a `static` definition after a non-static declation doesn't compile).
- The error counters moved into the handle.

*Design decision:*
- The handle pattern: the driver defines the type, the application owns the instance (two BMP280 at 0x76/0x77 = two handles). The handle is owned by SensorTask, never a `main()` local.
- Versioning: tagged `v1.0` (old API) and `v2.0` in the driver repo, plus `phase4-complete` in embedded-journey before bumping. Pinned projects keep building against their recorded commit.

**FreeRTOS Sensor Node - Stage 2: real BMP280 in SensorTask:**
*Problems encountered:*
1. No init phase: Configure leaves the driver in INIT, the first `StartMeasurement` was refused (result ignored), Process walked INIT -> calibration -> IDLE, and then returned IDLE forever, while the inner loop only exits on READY/FAILED.
2. An empty `if (configure_res != BMP280_OK) {}`. I didn't know what to do on an error.
3. A refused `StartMeasurement` was logged as a successful reading.

*Root cause:*
1. Nobody handled the IDLE result after init.
2. Two kinds of failure need different handling. A programming error (NULL argument) can't happen in a correct program, so stop with `configASSERT`. A runtime fault (missing chip, bus error) gets reported and the system keeps running. Configure can only fail on NULL.
3. `process_res` carried over from the previous period (READY), and the log entry was decided in two places.

*Fix:*
* An init loop inside SensorTask, before the main loop: `I2C_Process` + `BMP280_Process` every 2 ms (`xTaskDelayUntil`, blocking, so it does not spin at priority 4) until IDLE or FAILED. It has to be inside the task: the OSAL timeouts run on the kernel tick, and SensorTask owns the BMP280.
* `process_res = FAILED` at the top of every period; only a completed inner loop sets READY.
* The fail even carries `(uint32_t)hbmp.last_error_code`.
* Checked that `I2C_Init()` doesn't call `osal_delay_ms`, so it may run before the scheduler. `hi2c` must stay non-static, because `i2c.c` reaches it via `extern`.

*Verification:*
* `temp = 2454` (24.54 degrees C), `press = 25 966 514` (divide by 256 = 101 432 Pa = 1014.hPa), +- 1500 counts of noise (+-6 Pa at oversampling x1).
* Finger on the sensor: 24.5 -> 27.1 degrees C, then a slow decay.
* Ticks 28, 528, 1028, ...: exactly 500 apart. The 28 ms offset = init (chip ID + calibration) + one measurement, in 2 ms poll steps.
* `seq = 0` at tick 28, no gaps.

*Measurements (fault test):* Pulled SDA -> `BMP280 read failed, err = 1` every 500 ms, logger alive. `err = 1` is `BMP280_ERROR`, not `ERR_TIMEOUT`(2): with no ACK the transaction fails immediately. It stays failed after replugging: 3 retries -> FAULT -> DEAD, and `StartMeasurement` refuses DEAD.

*Design decision:* BMP280 faults are latched; recovery requires a reset. It's detected, reported every period and contained, which meets the done bar. Recovery after a cool-down would be an optional extension.

# 2026-11-22

**Morning:**
- Implemented the Stage 1: two tasks and one queue, with dummy data. It was hard, ngl.

**Afternoon:**
- Started the Stage 2: Real BMP280 inside SensorTask - halfway through refactoring the BMP280 (to prevent copying the state-machine etc).

**Evening:**
- Wrote a linkedin post about the vTaskDelay that guaranteed n-1 tick.

**FreeRTOS Sensor Node - Migrating three driver repos from SysTick to OSAL (git submodules):**
*Problems encountered:*
1. After `git submodule update --remote i2c`: `warning: unable to rmdir 'systick': Directory not empty`, and a leftover `systick/` folder.
2. Running `git submodule update --init --recursive` at the top level  put I2C back on the old commit and re-cloned SysTick.
3. Confusion between "copy" and "clone", and about detached HEAD.
4. I couldn't bump `day-12-can-sensor-node` in embedded-journey because its new commit wasn't pushed yet.

*Root cause:*
- Git only deletes files tracked by this repo. A nested submodule's files belong to the SysTick repo, so they're left behind.
- A parent records one specific commit per submodule. `--init --recursive` restores the recorded commit, which was still the old one, because the bump wasn't committed yet.
- A submodule folder is a full clone with its own history. A parent checks out a commit, not a branch, so the submodule is in detached HEAD, and commits made there aren't on my branch.
- A parent can only point at a commit that exists on GitHub.

*Fix:*
- Order: move forward with `--remote`, clean up (`rm -rf <sub>/systick` and `"$(gif rev-parse --git-dir)/modules/.../systick"`), run the recursive init inside the moved submodule, then commit the pointer.
- Work bottom-up: OSAL -> I2C -> BMP280/MCP2515 -> application -> embedded-journey.
- Rule: edit drivers only in the standalone clones; submodule folders only consume.
- In the parent's `git status:`: `(new commits)` = bump the pointer; `(modified content)` = something was edited in the wrong place, or nested submodules are out of date; `(untracked content)` = leftovers.

*Verification:*
- `make clean && make` of the bare-metal `stm32-can-sensor-node` with `time_baremetal.c` + `-Isystick` built. The newlib `_clone/_read/_write is not implemented` warnings are from `nosys.specs` and existed before.
- Later, on hardware, `decode_bmp280.py` showed 24.30 degrees C and 1017.50 hPa on IDs 0x100/0x101. Wiring + refactor proven, pushed, day-12 bumped.
- `git submodule status --recursive | grep -i systick` shows only the applications' own SysTick submodules.

**FreeRTOS Sensor Node - Stage 1: SensorTask + LoggerTask with dummy data:**
*Problems encountered:*
1. The dummy reading was sent as `EVT_CAN_TX_OK`.
2. The period was passed via `pvParameters` as a pointer, first to a main() local, then I tried to pass & of a `#define`.
3. `drop_counter` was local in the task.
4. The logger used `xQueueReceive(..., 0)`.
5. The struct's event-ID field was typed as the enum and was named `SensorTask_Frame_t`, with press declared twice.

*Root cause:*
2. When vTaskSTartScheduler() starts the first task, the CM4 port resets MSP to the vector-table value, so `main()'s` stack belongs to the ISRs from then on. `*period_ms` would contain whatever the last interrupt left there. A macro has no address. 
3. StatusTask must read the counter later. A local on SensorTask's stack is invisible to other tasks.
4. Timeout 0 on an empty queue returns at once, so the logger busy-loops and starves idle (no cleanup, no tickless sleep later).
5. The log even is shared by every producer, so its args must be generic (arg0..arg3), and the type should be named `LogEvent_t`/`LogEvent_ID_e`.

*Fix:*
1. `EVT_SENSOR_READ_OK`.
2. No `pvParameters`: `pdMS_TO_TICKS(SENSOR_TASK_PERIOD_MS)` directly. `pvParameters` is for one function instantiated with different settings.
3. The sequence counter stays local, declared before the loop (it lives for the task's lifetime and is private by scope). The drop counter is a file-scope static plus a getter.
4. `portMAX_DELAY`, with `INCLUDE_vTaskSuspend 1` so it really means forever. That isn't against "prefer finite timeouts", which is about locks; a consumer waiting for work is the normal state.
5. Generic args and the 24-byte struct from Stage 0. Temperature is int32_t stored in a uint32_t arg and cast back in the logger.

*Verification:* minicom showed `seq = 0..21` with `tick = 0, 500, 1000 ... 10500`, no gaps, exactly 500 apart. GDB: `sizeof(LogEvent_t) = 24`, `sizeof(raw_tx_storage) = 512`.

**FreeRTOS Sensor Node - Stage 1: LoggerTask, UART buffer and compiler warnings:**
*Problems encountered:*
1. The UART driver's TX ring buffer falls back to 32 bytes if `UART_TX_BUFFER_SIZE` isn't defined. I planned 128.
2. len from snprintf was passed straight to `usart2_tx_write`.
3. I added `default:` to the switch over a `uint8_t`.
4. After restructuring, for empty `case`s reach the common tail with an uninitialised len.
5. A format string `0x%021X` (digit one, not lowercase L).
6. `EVT_QUEUE_FULL` in the enum.
7. The status line format still had a "sensor dropped" field.

*Root cause:*
1. Two buffers in series behave like a smaller one. The logger pushes a 6-event burst (~270 bytes) in < 1ms, but the UART drains only ~11.5 bytes/ms, so a 128-byte buffer drops half the burst. The drops then show up in `tx_drop_counter`, which doesn't say who lost a line, an the 6-slot `logQueue` becomes decoration.
2. `snprintf` returns the length it would have written (or a negative value on error), so a 150-character line would make the write read past `buffer`.
3. Switching on a `uint8_t` gives `-Wswitch` nothing to check, and a `default` silences `-Wswitch` even on an enum.
4. Uninitialised `len` -> garbage bytes sent. At `-O0`, GCC usually doesn't warn about maybe-uninitialised variables.
5. `%021X` means width 21, zero-padded,`unsigned int`. `-Wall` caught it: `format '%X' expects 'unsigned int' ... 'long unsigned int'`.
6. You can't report a failure through the channel that just failed: a "queue full" event would be dropped by the full queue.
7. That counter disappeared with the mailbox (xQueueOverwrite can't count overwrites).

*Fix:*
1. `UART_TX_BUFFER_SIZE 512U` (power of two required; < 0.5 % of the F411's 128 KB SRAM, which is a property of the STM32F411, not of the Cortext-M4 core). Checked the define in GDB, which rules out the silent 32-byte fallback.
2. Check len < 0 and clamp to sizeof - 1, in one common tail after the switch.
3. Cast the switch to (LogEvent_ID_e) and add `-Wall -Wextra -Wswitch-enum` (it warns event with a default).
4. Every case sets `len`. 
5. `0x%021X`.
6. Delected `EVT_QUEUE_FULL`; drops are counted locally and reported later by the status event.
7. The status event became: `arg0` = logQueue waiting, `arg1` = SensorTask log drops, `arg2` = CanTxTask log drops, `arg3` = UART TX drops (getter in `uart.c`).

*Calculations:* Longest status line = 84 fixed characters + 4 * 10 digits = 124 < 127 usable. At 115200 baud, one character = 10 bits * 8.68 µs = 86.8 µs. Normal load (~100 bytes/500 ms) against UART capacity (~5700 bytes / 500 ms) leaves a huge sustained margin.

**FreeRTOS Sensor Node - Stage 1: fully static allocation and the stack-overflow hook:**
*Problems encountered:*
1. `configASSERT(xLoggerHandle)` after `xTaskCreate`.
2. In the overflow hook I declared `volatile char *vAppSOH_TaskName`.
3. Turning dynamic allocation off: how do the idle and time tasks get memory.

*Root cause:*
1. `xTaskCreate` writes the handle only on success. On failure the local stays uninitialised (non-zero garbage), so the assert passes. `xTaskCreateStatic` returns the handle, or NULL on failure, so asserting the handle is correct there.
2. C declarations read right to left: `volatile char *p` makes the characters volatile. The pointer has to be volatile so the store survives `-O2`: `char * volatile p`.

*Fix:*
- `xQueueCreateStatic`/`xTaskCreateStatic` for everything.
- `configSUPPORT_DYNAMIC_ALLOCATION 0`, no `heap_x.c` in the Makefile, and `configKERNEL_PROVIDED_STATUS_MEMORY 1` (V11) for idle/timer.
- `configCHECK_FOR_STACK_OVERFLOW 2` with the hook (`taskDISABLE_INTERRUPTS`, store the name, for(;;)). Method 2 checks the last 16 bytes of the `0xA5` fill pattern only at context switches.
- Logger stack; 256 words = 1 KB (estimate: newlib-nano `snprintf` 300-500 B + 128 B line buffer + up to ~200 B FPU exception frame + locals). The depth parameter is in words. `configMINIMAL_STACK_SIZE` is left alone, because it sizes the idle task.

*Measurements:* `arm-nona-eabi-size`: text 37077, data 84, bss 5528. The whole system uses ~5.5 KB of RAM, all known at link time.

**FreeRTOS Sensor Node - Stage 1: vTaskDelay vs xTaskDelayUntil, overruns:**
*Prediction vs result:* I predicted that `vTaskDelay` is relative to the call and `xTaskDelayUntil` absolute. Confirmed by the exact 500-tick spacing.

- `vTaskDelay` -> period = work + delay. Drift accumulates: 15 ms of work -> 515 ms periods -> 1.5 s behind after 100 cycles. Preemption, ISRs and the n-1 tick rounding also stretch it.
- `xTaskDelayUntil` -> fixed release times (0, 500, 1000, ...). Jitter is possible but doesn't accumulate, as long as work < period.
- On overrun it retuns `pdFALSE` and advances `xLastWakeTime` by only one period, so a 1600 ms overrun replays 3 cycles back to back. That starves the lower tasks and produces 3 near-identical readings.

*Design decision:* For sampling tasks, skip missed periods, don't catch up. On pdFALSE, set `xLastWakeTime = xTaskGetTickCount()`. A missed sample can't be make up later; a late reading is just a reading of a different moment.

# 2026-11-21

**Morning:**
- The debounce design is done: the RC filter values are calculated.
- Implemented the OSAL (Operating System Abstraction Layer): the bare-metal and freeRTOS time functions.
- Refactored the existing drivers and projects to use OSAL.

**Evening:**
- Implemented the vSensorTask (the vLoggerTask is next).

**FreeRTOS Sensor Node - OSAL time abstraction (one driver, two kernels):**
*Problems encountered:* My I2C, BMP280 and MCP2515 drivers called the bare-metal SysTick driver directly. I wanted to copy them into a "freertos" folder. Later I couldn't see how a "standalone" time_freertos.c could include FreeRTOS.h, and IntelliSense showed red squiggles.

*Root cause:* Two copies of a driver means every bug gets fixed once and forgotten once. The ERRIF bug would have lived in both. "Reusable" doesn't mean "contains everything it needs". The FreeRTOS kernel itself does `#include "FreeRTOSConfig.h"` for a file that only exists in the application. The squiggle is the editor's include path, not the compiler's.

*Fix:* osal_time.h declares osal_get_ms() and osal_delay_ms(), which two implementations:
* time_baremetal.c -> my SysTick driver.
* time_freertos.c -> xTaskGetTickCount / vTaskDelay.

The application's Makefile compiles exactly one of them and provides the include paths: kernel include/, portable/GCC/ARM_CM4F, the folder with FreeRTOSConfig.h, and systick/ for bare metal. OSAL has no submodules. SysTick became a dependency of the bare-metal application, not of the drivers.

*Design decision:*
- Select the implementation at link time in the Makefile, not with #ifdef USR_FREERTOS in app_config.h. If both files are compiled you get a "multiple definition" link error; if neither, "undefined reference". With #ifdef, a file than forgets to include the config silently falls back to the default and you get a buld that mixes both. app_config.h is for parameters, not for swapping implementations.
- Named osal_time.h, not time.h, which collides with newlib's `<time.h>` through -I paths. Functions prefixed `osal_`.
- Two README rules: "compile exactly one" and "time_baremetal.c requires the SysTick driver".

**FreeRTOS Sensor Node - OSAL: osal_delay_ms rounding bug:**
*Problems encountered:*
1. First version: `vTaskDelay(pdMS_TO_TICKS(ms))`.
2. First fix: `pdMS_TO_TICKS(ms + 1)`.
3. Second fix: `pdMS_TO_TICKS(ms) + 1`, and I wrote down the requested ticks as "guaranteed".

*Root cause:*
- `vTaskDelay(n)` counts tick interrupts, and the first can come immediately, so it guarantees only n - 1 full ticks. At 1 kHz, delay(2) guarantees 1 ms and delay(1) guarantees nothing. mcp2515_reset() needs 2 ms for the oscillator start-up.
- The +1 was in ms, not ticks. At 1 kHz they're identical, which hid the bug.
- `pdMS_TO_TICKS` truncates. At 100 Hz, 5 ms -> 0 ticks, and `vTaskDelay(0)` doesn't block at all, it only yields.

*Fix:* Ceiling conversion in uint64_t (like the kernel's own macro, to avoid overflow), then +1 tick: `(ms * configTICK_RATE_HZ + 999) / 1000 + 1`, with `ms == 0 -> 0`. Rule: `ticks = ceil(ms / tick_period) + 1`.

*Verification (by calculation):*
| Rate | Call | ceil | requested | guaranteed (n - 1) | needed |
| ---- | ---- | ---- | --------- | ------------------ | ------ |
| 100 Hz | delay(5) | 1 | 2 | 10 ms | 5ms |
| 100 Hz | delay(15) | 2 | 3 | 20 ms | 15 ms|
| 1 kHz | delay(2) | 2 | 3 | 2 ms | 2 ms |

# 2026-11-20

**Morning:**
- Derived the CAN TX and ERRIF mechanisms handling for the FreeRTOS implementation. The Stage 0 is truly finished.

**Evening:**
- Calculating the RC filter values for the project breadboard circuit.

**FreeRTOS Sensor Node - Review of the bare-metal Week 21 MCP2515 error path (latent bug):**
*Problems encountered:* I believed my Week 21 code "does nothing" when the CANable is unplugged. Tracing it showed it actually makes the node deaf.

*Root cause (registe level):*
1. No ACK -> TEC rises -> EFLG gets EWARN/TXWAR and then TXEP.
2. The EFLG change sets ERRIF in CANINTF -> INT goes low -> EXTI15 fires once.
3. The handler treats TXEP as "something else" and clears ERRIF only `if (EFLG == 0)`.
4. TXBO, TXEP, RXEP, TXWAR, RXWAR and EWARN (bits 5-0) are read-only status bits that mirror the counters. Only RX1OVR/RX0OVR (bits 7-6) can be cleared by the MCU. So EFLG never reads 0, ERRIF is never cleared, and INT stays low permanently.
5. EXTI15 is configured for the falling edge only. With INT already low there's never another edge, so later RX frames never interrupt. This survives replugging the CANable.

My first fix idea, "clear ERRIF when at least one of bits 5-0 is set", was also wrong. ERRIF is an event ("the error state changed", per the ERRIE wording), not the state itself.

*Fix (planned, for the RX task in Week 31/32):* Read EFLG and log the state -> clear RX0OVR/RX1OVR -> clear ERRIF unconditionally. That gives one interrupt per state change.

*Verification:* Still open. Unplug test, then in GDB check that ERRIF = 0, TXEP = 1, and PB15 IDR = high. Week 30 runs with CANINTE = 0 (TX only, no RX task), so this is a TODO.

**FreeRTOS Sensor Node - Stage 0: EXTI0 NVIC priority:**
*Design decision:* EXTI0 calls xSemaphoreGiveFromISR, so it must not be a zero-latency ISR. It needs a numeric priority >= configMAX_SYSCALL_INTERRUPT_PRIORITY. I chose 5: 5 << 4 = 0b0101 0000 = 0x50 in the IP byte (only the top 4 bits are implemented). Named BUTTON_IRQ_PRIORITY, and the priority is set before the ISER enable. With configASSERT defined, a forgotten priority (reset value 0) is caught the first time the ISR calls the API.

**FreeRTOS Sensor Node - RC debounce design (worst case):**
*Problems encountered:* Three attempts failed the requirement τ >= 5 ms.
1. Internal pull-up, R = 50 kOhms -> C = 100 nF. The internal pull-up is 30-50 kOhms. With a chip at 30 kOhms, τ = 3 ms.
2. External 10 kOhms, 470 nF. I rounded down: τ = 4.7 ms nominal. I also ignored tolerances: with -20 % C and -5 % R, τ = approx. 3.6 ms.
3. 560 nF. With 1 % resistors and C at -20 % (448 nF): τ = 448 nF * 9.9 kOhms = 4.44 ms < 5 ms. Rejected.

*Root cause:*
Worst-case design means taking, for each tolerance, the value that hurts you, and rounding standard values in the direction that keeps the guarantee.

*Fix:* External 10 kOhms 1 % resistor with the internal pull-up off (PUPDR = 00; otherwise it sits in parallel). 680 nF:
- min corner 544 nF * 9.9 kOhms = 5.39 ms.
- max corner 816 nF * 10.1 kOhms = 8.24 ms.

Release delay t = -τ * ln(0.3) = 1.2τ = 6.5-9.9 ms.

The release delay doesn't matter. EXTI triggers on the falling edge (press), where the switch discharges C instantly. The slow rise is on release. A human-scale soft deadline is ~100 ms. The only side effect is a minimum gap of ~10 ms between presses.

*Design decision (hardware change):* I had no 684 ceramic (the biggest was 104), so I used 1µF electrolytic, -lef (stripe) to GND. Worst case at +-20%: τ = 7.9-12.1 ms, release delay 9.5-14.6 ms. Leakage of ~1 µA * 10 kOhms = 10 mV, negligible. A 104 would have needed ~50 kOhms, a weaker, noisier pull-up.

*Measurements:*
- AN8009, out of circuit: 1.045 µF, so the actual τ = approx. 10.5 ms.
- DC check: PA0 released 3.3 V, pressed 92.5 mV, far below V_IL = 0.3 * VDD = 1 V. The 92 mV is contact resistance * 0.33 mA.


# 2026-11-19

**Morning:**
- Finished the Stage 0. Have hard time working with the task's deadlines and a mailbox queues.

**Evening:**
- Learned about deadlines and a mailbox queues. Now it kinda makes sense.

**FreeRTOS Sensor Node - Stage 0: priorities and deadlines:**
*Problems encountered:*
I justified SensorTask = 4 with "the BMP280 conversion takes 6.4 ms" and CanTxTask = 3 with "a frame takes 222 µs, and starving it breaks nothing". Then I argued CanTxTask ha no deadline because its work takes only tens of µs.

*Root cause:*
I kept mixing up execution time (C) and deadline (D).
- The 6.4 ms is the BMP280 converting while the task should be Blocked; it isn't in C.
- The 222 µs is the MCP2515 hardware putting bits on the bus; it's in neither C nor R of the task.
- In forced mode nothing overwrites the BMP280 result, so there's no hardware deadline there.
- A deadline doesn't come from the task's code. It comes from whoever consumes the output. CanTxTask waiting for SensorTask is CanTxTask's release (its trigger), not its deadline.

*Fix:* Recipe:
1. For each task: output -> consumer -> when does lateness hurt? -> D and its kind (hard, firm, soft).
2. Measure worst-case C; blocking waits are not C.
3. Shortest D gets the highest priority.
4. Check R <= D, where R = C + higher-priority C + blocking.

| Task | Consumer | Deadline |
| ---- | -------- | -------- |
| SensorTask | CanTxTask | firm, < 500 ms; wants low sampling jitter |
| CanTxTask | receiving ECU's timeout monitor | hard from the receiver's side; well inside the period |
| StatusTask | me at the button | soft, ~100s of ms |
| LoggerTask | me at minicom | soft, effectively none |

*Design decision:*
Sensor 4, CanTx 3, Status 2, Logger 1. The real reason: produce-higher gives SensorTask minimal sampling jitter, and CanTxTask's C is so small that the frame still goes out within a few ms. Either 4/3 or 3/4 works here, because both deadlines are hundreds of ms and both response times are a few ms.

**FreeRTOS Sensor Node - Stage 0: CAN TX with no ACK:**
*Problems encountered:*
What happens to CanTxTask if nobody ACKs its frame? I first proposed a 1 ms timeout (approx. 4 * the 270 µs worst-case frame) followed by an abort.

*Root cause:*
With no ACK, the MCP2515 retransmits forever and TXREQ never clears. The TEC rises by 8 per error until error-passive at 128. After that, an ACK error with no other node signalling doesn't raise the TEC any further, so a lone transmitter never reaches bus-off. Waiting for TXREQ makes R unbounded: busy-polling also starves Status and Logger, and even blocking between polls never ends. A fixed 1 ms timeout would also about healthy frames on a loaded bus, where a low-priority ID can legitimately lose arbitration for several ms.

*Fix / Design decision:* Check-before-load.
When the next reading arrives (500 ms later), TXREQ should have been clear for a long time, so "TXREQ still set" is the fault detection. No separate timer is needed, and CanTxTask never waits on a healthy bus.

From the datasheet: a frame already on the bus finishes its current attempt before the abort takes effect, and TXB0 can't be written while TXREQ is set. So: abort -> bounded wait <= 2 ms (one attempt = 270 µs + an error frame) -> log EVT_CAN_TX_ERROR -> load the fresh frame.

*Calculations:*
Frame = SOF 1 + arbitration 12 + control 6 + data 64 + CRC 16 + ACK 2 + EOF 7 = 108 bits, + 3 interframe = 111 bits * 2 µs = 222 µs nominal. With worst-case bit stuffing (+~ 24 bits), ~135 bits = approx. 270 µs.

# 2026-11-18

**Morning:**
- Finished learning about semaphores and mutexes.
- Learned about priority inversion. The theory is done.
- Repeated the theory from my head: everything makes sense. The practical task is next.

**Evening:**
- Started deriving the Stage 0 of the practical project: design.

**FreeRTOS Sensor Node - Stage 0: log queue item design:**
*Problems encountered:*
My first idea was one character per logQueue item, {char, uint32_t seq, uint32_t tick}.

*Root cause:* 
Three things are wrong with that.
- Torn lines: three producers (SensorTask, CanTxTask, StatusTask) send to the same queue. The scheduler can switch tasks between two character sends, so the logger receives "TECAN TX OKMP=23". A queue guarantees that one item arrives whole, not that a 40-item line does.
- Cost: 40 kernel calls per line instead of 1, each with a critical section and a possible context switch.
- Overhead: 1 + 3 padding + 4 + 4 = 12 bytes to carry 1 useful byte.

*Fix:*
Rule: one queue item = one complete message. I chose the log event design. The item is a small struct; only LoggerTask turns it into text, so formal strings stay in flash and never travel through the queue, and only the logger needs snprintf stack.

*Design decision:*
- No source-task field. The event ID already identifies the sender, so the field would be redundant bytes in every item.
- The event ID is a uint8_t field, assigned from an enum with an explicit cast. An enum-typed field is normally int-sized (4 bytes); a uint8_t gives a known size.
- 4 * uint32_t args, because the biggest event (the button status) needs 4. Every item pays for the largest event. I chose the simplest option over splitting or packing, because the project is about queues, not item granularity.
- {arg0..arg3, tick, uint8_t event_id} = 21 bytes + 3 bytes of tail padding = 24 bytes.

**FreeRTOS Sensor Node - Stage 0: queue lengths, overflow policy, drop counters:**
*Problems encountered:*
1. I sized sensorQueue at 32 "because power of two", which is 16 s of tolerated stall.
2. I wanted drop-oldest for logQueue, and called it "LIFO".
3. For the shared log_dropped++ race, I proposed letting only one task write to logQueue.

*Root cause:*
1. Power-of-two sizes mattered only for my bare-metal ring buffer's index mask. The kernel wraps its pointers with a compare. A length must come from the stall you're willing to absorb, and a 16 s old reading is worse than none: it looks valid but describes the past.
2. Drop-oldest is still FIFO, just with a different overflow policy. FreeRTOS only has it built in for length 1 (xQueueOverwrite). For logs it's also the wrong choice: the first error is usually the root cause.
3. That would remove the point of a log queue. Many producers on one queue is safe, because the kernel protects its own queue operations. The counter was the problem. x++ is load/add/store, so one increment is silently lost; nothing is "overwritten".

*Fix / Design decision:*
| Item | Decision |
| ---- | -------- |
| sensorQueue | mailbox: length 1, xQueueOverwrite, 16-byte item {int32 temp, uint32 press, uint32 seq, uint32 tick}; loss detected by a seq gap at the receiver (42 -> 44) |
| logQueue | length 6, 24-byte item, drop-newest (send timeout 0) + count |
| Drop counters | one per producer, written only by that producer; StatusTask only reads (an aligned 32-bit read is atomic on Cortex-M4) |
| RAM | ~96 + ~224 bytes |

I first chose length 4 (2s of stall) with drop-newest. I switched to the mailbox because drop-newest would make CanTxTask send 2 s old readings first after a stall.

**Root cause at the register level:**
-

# 2026-11-17

**Morning:**
- Finished learning the theory: TCB (Task Control Block), LDR and SVC 0.
- Started the Week 30: queues, mutexes and semaphores, priority inversion. Learned about queues. Started wrapping my head about mutexes and semaphores. It's hard :)

**Evening:**
- Learned and wrote down theory about mutexes and semaphores.

**FreeRTOS Sensor Node - Theory check: semaphores, mutexes, priority inversion:**
*Problems encountered:*
My first mental model had four errors.
- I thought a semaphore "remembers" an event because the giver can't be preempted.
- I believed the fix for Priority inversion is "Priority Inversion Protocol".
- I assumed L drops back to its own priority when the task finishes.
- I assumed H waits for L's whole running time. I also didn't see why it's bad that M preempts L.

*Root cause:*
The token stays in the bowl until someone takes it. Preempting the giver only delays the give; nothing in between can erase a token that's already there. Inversion is the problem; inheritance is the fix. L drops back at the give, not at task end. H waits only for the rest of L's critical section (take -> give), which is short and known.

*Lesson learned:*
In a real-time system, "correct" means meeting deadlines. Priority scheduling promises that a task can only be delayed by more urgent tasks, and that promise is what makes H's worst case computable: `R = C + higher-priority interference + blocking`. Waiting for L's 50 µs critical section is a cost you can measure. Waiting for an unrelated 20 ms M task is a cost you can't predict, and H misses a 5 ms deadine by 15 ms. The scheduler isn't wrog; it doesn't know H is waiting on L, and inheritance gives it that information. It's intermittent (all three tasks must line up), which is how it got past testing on Mars Pathfinder. A mutex additionally has an owner, only the owner may give it back, and its protection is only a convention: a task that touches the data without taking the lock walks through the wall.

**Root cause at the register level:**
-

# 2026-11-16

**Morning:**
- Continued learning and writing down theory: Idle task, round-robin, MSP's 8-word unused space , MSP sizing, superloop, R0-R3, R12, LP, PC, xPSR, R4-R11 registers, PendSV, PendSV handler.
- Wrote a Linkedin post about the Multi-LED FreeRTOS Logger.

**Evening:**
- Learned and wrote down: PendSV handler (once again since in the morning I did not understand much) and function's prologue + epilogue.

**Problems encountered:**
- (None today) etc

**Root cause at the register level:**
-

# 2026-11-15

**Morning:**
- Completed the JOURNAL logs for 09.11, 10.11, 11.11, 12.11, 13.11, 14.11.

**Morning -> afternoon:**
- Wrote a README.md for the FreeRTOS Multi-LED Blink project.

**Evening:**
- Learned and wrote down the theory: preemption priority, make rebuild, pvParameters in FreeRTOS task, MSP when one handler returns and the next ISR fires, stack cost, SVC, boot sequence, xTaskDelayUntil and vTaskDelay.

**Problems encountered:**
- (None today) etc

**Root cause at the register level:**
-

# 2026-11-14

**Morning:**
- Finished the project's questions. The Week 29 project is done.

**Evening:**
- Completed the Journal logs for 07.11, 08.11 and partly 09.11.

**FreeRTOS Multi-LED Blink - First-task launch: Thumb bit and the abandoned MSP frame**
*Problems encountered:*
I thought that xPSR = 0x01000000 with T = 0 would cause lockup. I first thought the 8 words below the MSP top were the first task's registers.

*Root cause:*
- Thumb bit: bit 24 is T. With T = 0, the first instruction raises a UsageFault with INVSTATE (UFSR bit 1 = CFSR bit 17). UsageFault is disabled by default, so it escalates to HardFault (HFSR.FORCED). The HardFault handler runs normally, because its own T comes from bit 0 of its vector. Lockup only happens for a fault inside HardFault/NMI. The same rule is why vectors and function pointers are odd.
- MSP: `svc 0` is executed by `prvPortStartFirstTask`, so the hardware stacks its 8 registers onto MSP. The SVC handler returns with 0xFFFFFFFD, which unstacks from PSP (the first task's fake frame). Nothing ever pops the MSP frame.

*Verification:* `x/8wx 0x2001FFE0` showed:
- R0 = 0 (the value just written to CONTROL)
- R1 = 0x00F00000 (CPACR CP10/CP11)
- R2 = 0xE000EF34 (FPCCR)
- R3 = 0xC0000000 (ASPEN | LSPEN)
- LR = 0x08004D7B 
- PC = 0x08004BDA = prvPortStartFirstTask + 32
- xPSR = 0x41000000

MSP stays at 0x2001FFE0 forever, 32 bytes permanently lost, and harmless.

# 2026-11-13

**Morning:**
- Finished the Stage 5c: equal priority and time slicing.
- Almost done with the Stage 6: walking one context switch by hand. Hard to wrap the head around it, not gonna lie.

**Evening:**

**FreeRTOS Multi-LED Blink - Stage 5c: time slicing and round-robin**
*Problems encountered:*
I didn't understand why busy-waiting tasks sharing the CPU still blink at the right rate. My run-2 prediction ("returns to the task PA10 preempted; one LED stays dark") was wrong.

*Root cause:*
- The busy-wait compares the tick, which SysTick advances regardless of who runs. It measures elapsed time, not CPU time received. The cost is up to 1 tick of jitter, which doesn't accumulate thanks to the `+=` grid. A `for (i < N)` delay would halve the blink rate.
- Each priority has a circular ready list with an index. Every selection (`listGET_OWNER_OF_NEXT_ENTRY`) takes the next entry. configUSE_TIME_SLICING only decides whether the tick triggers a selection.

*Measurements:*
- Run 1 (slicing = 1, PC13 and PA1 both busy-waiting at 2): a GDB `commands` script on the PendSV breakpoint printed xTickCount and the outgoing task. The tick went +1 per hit (484, 485, ...) and alternated PC13/PA1, so about 1000 switches/s. Both LEDs kept their rates.
- Run 2 (slicing = 0): PendSV only at PA10 events (20400, 22100, 23800, ... a 1700 grid). After each PA10 block the other priority-2 task came in: PC13 out at 22100, PA1 out at 23800, PC13 out at 25500. That's about 1.2 switches/s. Each LED was active 1.7 s and frozen 1.7 s, and the catch-up toggles after resuming were too fast to see. That explains the "taking turns, slower" pattern.

**FreeRTOS Multi-LED Blink - Stage 6: one context switch, word by word**
*Problems encountered:* Stepping `si` through `__asm volatile` showed nothing. The fix was `display/i $pc` and `x/30i 0x08004eb0`, which shows the real sequence: `mrs r0, psp` -> `ldr r2, [r3]` -> `tst lr, #16` / `vstmdbeq` -> `stmdb r0!, {r4-r11, lr}` -> `str r0, [r2]` -> BASEPRI = 0x40 -> `bl vTaskSwitchContext` -> BASEPRI = 0 -> `ldmia` -> `msr psp` -> `bx lr`.

*Measurements:* Outgoing task PA10. PSP at entry was 0x20001A48, and after the push it was 0x20001A24, so 36 bytes = 9 words. `$lr` = 0xFFFFFFFD (bit 4 = 1: no FPU frame). After `str`, `pxCurrentTCB -> pxTopOfStack` = 0x20001A24.

| Address | Value | Register | Saved by |
| --- | --- | --- | --- |
| 0x20001A24 | 0x000006A4 | R4 = 1700 (xDelay) | PendSV |
| 0x20001A28 | 0x00000000 | R5 | PendSV |
| 0x20001A2C | 0x00000000 | R6 | PendSV |
| 0x20001A30 | 0x00001A68 | R7 (frame pointer at -O0 = 1700 | PendSV |
| 0x20001A34 | 0x0019F0A0 | R8 | PendSV |
| 0x20001A38 | 0x00000000 | R9 | PendSV |
| 0x20001A3C | 0x0000D480 | R10 = 54 400 = 32 x 1700 (next wake time) | PendSV |
| 0x20001A40 | 0x00000000 | R11 | PendSV |
| 0x20001A44 | 0xFFFFFFFD | EXC_RETURN | hardware |
| 0x20001A48 | 0x000006A4 | R0 | hardware |
| 0x20001A4C | 0x20001AE4 | R1 | handware |
| 0x20001A50 | 0x10000000 | R2 = PENDSVSET bit | hardware |
| 0x20001A54 | 0xE000ED04 | R3 = ICSR address | hardware |
| 0x20001A58 | 0xFA000000 | R12 | hardware |
| 0x20001A5C | 0x08001905 | LR (xTaskResumeAll + 484) | hardware |
| 0x20001A60 | 0x08000DA0 | PC (xTaskDelayUntil + 236) | hardware |
| 0x20001A64 | 0x61000000 | xPSR (T bit + flag) | hardware |

# 2026-11-12

**Morning:**
- Finished the Stage 4: the UART logger with the 200+ bytes array experiment.
- Completed Stage 5 tasks A: the highest-priority task busy-waits and B: the PC13 (priority 2) busy-waits instead.

**Evening:**
- Continued implementing and testing Stage 5c: equal priority and time slicing.

**FreeRTOS Multi-LED Blink - snprintf clamp: three off-by-one rounds**
*Problems encountered:*
First version sent `len` as returned. The clamp then went `len > 250` -> `len = 250`, then `len > sizeof(output)` -> `sizeof(output)`.

*Root cause:*
- snprintf returns the length the full string would have had, not the bytes written. A 300-char line would send 300 bytes from a 250-byte buffer, leaking other stack locals and saved registers over UART.
- A 250-char line needs 251 bytes, so `len == 250` is already truncated.
- After truncation, index 249 is `\0`, so sending 250 transmits a NUL.
- A negative return (encoding error) would fall into the driver's "send until NUL" mode by side effect.
- `int` against `size_t` is a signed/unsigned comparison.

*Fix:*
| snprintf returns | Meaning | Sent |
| < 0 | error | `ERROR!\n` fallback |
| 0-249 | fits | exactly len |
| >= 250 | truncated | 249 (no NULL) |

Handle `len < 0` first, then `len >= (int)sizeof(output)` -> `sizeof(output) - 1`.

**FreeRTOS Multi-LED Blink - Stage 4 measurements: the log is a measurement**
*Measurements:* Tick 436 000 -> 467 000 (31 s):

|#| Full period | Expected | Measured|
| --- | --- | --- | --- |
| Tick step | - | 1000 | 1000 every line |
| PC13 | 1.0 s | 31 | 437 -> 468 = 31 |
| PA1 | 2.4 s| approx. 12.9 | 182 -> 195 = 13 |
| PA10 | 3.4 s | approx. 9.1 | 129 -> 138 = 9 |

It ran over 7 minutes with no assert or fault.

*Observation:*
PC13 always reads tick/1000 + 1. At every `k*1000` tick, PC13 (priority 2) and the logger (1) wake together. The scheduler runs PC13 first, so the logger always sees that tick's increment. The priority order is visible in the data.

**FreeRTOS Multi-LED Blink - Stage 4: catching preemption mid-print**
*Problems encountered:* 
The planned "long print doesn't disturb the fast task" experiment would have proved nothing as designed.

*Root cause*:
With the logger printing at `k*1000` to `k*1000 + ~18`, the LED wake-ups mod 1000 are PC13 {0,500}, PA1 {200, 400, 600, 800, 0}, PA10 {700, 400, 100, 800, 500, ... }. None falls in 1-17, so the logger is never interrupted mid-line.

*Fix:*
- Shifted the logger grind with `xTaskDelayUntil(&tick_counter, pdMS_TO_TICKS(497))` before the loop. The grid start is computed (0 + 497), not observed, so it can't absorb lateness. That's better than vTaskDelay plus re-reading the tick.
- Padded the line to approx. 200 chars (`len` = 196, then 200 as the counters grow).
- TX time: 10 bits x 8.68 microseconds = 86.8 microseconds/byte, 210 bytes on the wire (with the added `\r`) = approx. 18.2 ms.
- Worst-case length with four 10-digit fields = 229 < 250, so the clamp can never trigger, shown by calculation.

*Result:*
- Breakpoint in PC13 after its delay: `xTaskGetTickCount() = 500`.
- The terminal showed a partial line, `497 | PC13: 1 | PA10: 1 | PA1: 1` (approx. 32 chars). The prediction was 3 ms / 86.8 microseconds = 34 bytes.
- The tick column stepped 1497, 2497, ... by exactly 1000, and the counter rates were unchanged.
- Every 17 s PA10 also hit 500 mod 1000 and runs first (priority 4).

**FreeRTOS Multi-LED Blink - Stage 5a/5b: starvation in both directions**
*Prediction vs result (5a: PA10, priority 4, busy-waits):*
- Predicted: PA10 blinks correctly, the logger never prints, the tick keeps advancing (an ISR), Idle never runs, PC13 is frozen lit and PA1 dark (`led_init` never touches ODR, reset 0, so active-low PC13 is lit).
- Observed: exactly that. Minicom was silent, the PendSV breakpoint never hit, `pcTaskName` was always "ToggleLED_PA10", and xTickCount went 60 786 -> 73 851.

*Correction to my model:* The starved tasks were never "moved from delayed to Ready". They never ran, so they say in the Ready list since `xTaskCreate`. The SVC launched the highest-priority task first, not the first one created.

*Prediction vs result (5b: PC13, priority 2, busy-waits):*
- Predicted: PA10 runs, blocks; PA1 runs, blocks; PC13 spins; the logger and Idle never run.
- Observed: matched. PendSV outgoing sequence: PA10 -> PA1 -> PC13 (PA1 woke) -> PA1 -> PC13 (PA10 woke) -> PA10. PC13's counter went 2 -> 9, and the logger and IDLE never appeared.

*Busy-wait design:* `while ((xTaskGetTickCount() - xLastWakeTime) < xDelay) { }` with `xLastWakeTime += xDelay`. The subtraction is wrap-safe, the function call prevents the compiler optimizing it away, and the grid is computed rather than re-read.

# 2026-11-11

**Morning:**
- Finished the Stage 2: one task, one LED. Measured period, verified vectors, thread mode on PSP, Handler mode on MSP, the tick, measured the real TCB size etc.
- Added 2 more LEDs with their 220 Ohms resistors to the breadboard circuit.
- Started and finished the Stage 3: three LED tasks, three priorities.

**Afternoon:**
- Implemented the Stage 4: the UART logger. To be tested.

**Evening:**
- Tested the Stage 4 - works.
- Implemented the deliberately 200+ byte UART line test case to check whether the RTOS earns its keep.

**FreeRTOS Multi-LED Blink - LED driver: ODR read-modify-write -> BSRR:**
*Problems encountered:*
`*odr_reg &= ~(1 << pin)` and `|=` in a driver that several preemptible tasks would call. Then `1 << hled->pin + 16` with  signed literal.

*Root cause:*
- An ODR read-modify-write is load, modify, store. If task A is preempted after the load and task B changes its pin on the same port, A stores is stale copy and erases B's change. It's a stale read, not a half-written value.
- `1` is a 32-bit signed int, so `1 << 31` (BR15) is undefined behavior. `+` binds tighter than `<<`, so the expression was correct by luck, but unreadable.

*Fix:*
- New `bsrr_reg` field plus `led_on_bsrr`/`led_off_bsrr`, each a single plain `=` store. PC13 is active-low: on = BR13 (bit 29), off = BS13 (bit 13).
- `1U << (pin + 16)` in all shifts.
- Old ODR function kept so earlier project still build.
- `led_init` (a read-modify-write on AHB1ENR and MODER) is called only from `main()` before the scheduler, when no other task exist.

**FreeRTOS Multi-LED Blink - Stage 2: proving the scheduler, not trusting the blink:**
*Verification:*

| Check | Result |
| --- | --- |
| Period | 60 blinks in 60 s (stopwatch) |
| Vector table | word 0 =0x20020000 (initial MSP), words 2-6/12 = 0x080001F9 (Default_Handler), word 11 = 0x08004AD1, 14 = 0x08004DD9, 15 = 0x08004E3B, all different from the default and odd (Thumb bit) |
| In the task | CONTROL = 0x2 (SPSEL = 1), sp = psp = 0x2000988 (in ucHeap), msp = 0x2001FFE0 |
| In SysTick_Handler | CONTROL = 0x0, sp = msp = 0x2001FFD0 |
| ICSR | 0x80F: VECTACTIVE = 15 (SysTick), bit 11 RETTOBASE = 1 (not nested) |
| Tick | xTickCount 0 -> 5161 over approx. 5 s|
| sizeof(TCB_t) | 84 bytes |
| PendSV outgoing task | IDLE ToggleLED, IDLE, ToggleLED... |

*Problems encountered:*
`print SCB->ICSR` failed with "No symbol SCB" (it's a macro), so I read `x/wx 0xE000ED04`. I didn't know how to confirm handler address. The answer: `info symbol` or `nm`.

**FreeRTOS Multi-LED Blink - Stage 3: three tasks, one function, and the DelayUntil grid**
*Problems encountered:*
- Only PC13 was initialized, so GPIOA's clock was off and PA0/PA1 were still in reset mode.
- Code priorities didn't match my plan.
- PA0 is the Black Pill KEY button pin.
- In `vToggleLedHighest` I set `xLastWakeTime = xTaskGetTickCount()` before every `xTaskDelayUntil`, and passed `half_period_ms` directly as ticks.

*Root cause:*
- `xTaskDelayUntil(&xLastWakeTime, x)` wakes at `xLastWakeTime + x` and writes the new wake time back through the pointer (`*pxPreviousWakeTime = xTimeToWake`). Re-reading the clock each pass turned it into vTaskDelay, counted from whenever the task got the CPU.
- The second argument is in ticks. It only worked because 1 tick = 1 ms.

*Fix:*
- LEDs: PC13 (priority 2, 500 ms half period), PA1 red (3, 1200 ms), PA10 green (4, 1700 ms). PA10 is free.
- `half_period_ms` lives in the handler, so one function serves two tasks.
- A separate DelayUntil function for the top task, with `xLastWakeTime` read once before the loop and `pdMS_TO_TICKS` applied once.
- All `led_init` calls in `main()`.

*Verification:*
At the same breakpoint, `xLastWakeTime` went 1700 -> 5100: exactly 3400 = 2 * 1700, no extra tick. The grid starts at 0 because the task read the tick before the first SysTick.

**FreeRTOS Multi-LED Blink - Stage 4: logger task bugs and the warnings that caught them**
*Problems encountered:*
The first logger implementation had six problems:
1. `xHandleLogger` was passed by value (NULL), so the task was created but `configASSERT(xHandleLogger)` would wait.
2. `uint32_t half_period_ms = (uint32_t *)pvParameters`: the SRAM address became the period.
3. The vTaskDelay tasks never incremented their counters.
4. The printed tick was `xLastWakeTick`, which steps by 1000 by instruction, so it proves nothing.
5. `#if (TARGET_UART_MODE != UART_MODE_TX_ISR)` used an undefined macro.
6. printf went through newlib with nosys stubs.

*Root cause:*
- In `#if`, an undefined identifier becomes 0, so the test was really `!= 0`. Selecting TX_ONLY (0) would silently compile out `_write`.
- On the first printf, newlib calls `_fstat`/`_isatty`, which are stub failures (the linker warns "will always fail"), and may choose full buffering.

*Fix:*
- `&xHandleLogger`, and dereference the parameter pointer.
- `counter++` once per loop in every task, so there is still one writer each.
- Print `xTaskGetTickCount()` at the moment of printing.
- Defined `UART_MODE_TX_ISR 4U`.
- Added `-Wundef -Wall -Wextra`. The only warnings left were the unused `file` in `_write` and `void main`.
- Confirmed POLLING mode sets only TE|RE and enables no NVIC line.
- Logger at priority 1, period 1000 ms with xTaskDelayUntil, counters `volatile` in the handles.
- Replaced printf with `snprintf` into a local buffer plus `usart2_write_string`. Lines arrived once per second either way.

# 2026-11-10

**Morning:**
- Started writing the first FreeRTOS task: finished the layout, now fixing the problems.

**Evening:**
- Wrote a Linkedin post about my FreeRTOS struggels :)

**FreeRTOS Multi-LED Blink - main(): five bugs before the first blink**
*Problems encountered:*
1. `ledHandle` was a local in `main()`.
2. AIRCR written as `(0x5FA << 16) | ~(0x7 << 8)`.
3. Task priority 6 with configMAX_PRIORITIES = 5.
4. The task only called `led_on`.
5. Stack depth 64 words, believed "more than generous".
6. No `vTaskStartScheduler()`, then `configASSERT(xHandle)` placed after it.

*Root cause:*
1. `vPortStartFirstTask` resets MSP from vector entry [0], so main's frame is reused by handler prologues. `odr_reg` would then hold a stacked register value, which can corrupt RAM or cause a BusFault.
2. `~` inverts all 32 bits: `0xFFFFF8FF | 0x05FA0000 = 0xFFFFF8FF`, so the key does not match and the write is ignored. With a matching key, bit 2 (SYSRESETREQ) would reset the chip.
3. Valid task priorities are 0 to 4. It's a separate space from NVIC, and higher means more urgent. The assert would fire in xTaskCreate.
4. LED always on, so the test proves nothing. 
5. One saved context alone is 17 words (51 with FPU), plus the vTaskDelay call chain at -O0.
6. Creating a task only puts it in the ready list. On this port vTaskStartScheduler returns only if Idle can't be allocated (heep is too small).

*Fix:*
- Handle is now `static` at file scope (`.data`).
- `SCB->AIRCR = (0x5FA << 16U)`: PRIGROUP 0b000, all 4 bits preemption. The reset value 0xFA050000 is already correct, but I write it explicitly against handoff. Note the read shows 0xFA05 while a write needs 0x05FA.
- Priority 2, on/off with vTaskDelay, 512 words.
- `configASSERT(xHandle)` before the scheduler start, then a trap loop that means "check the heap".
- Pass `&ledHandle` through `pvParameters`.

# 2026-11-09

**Morning:**
- Started to adjust the FreeRTOS config file, learning it.

**Evening:**
- Continued configuring the FreeRTOS config file.

**FreeRTOS Multi-LED Blink - Kernel integration: submodule, Makefile paths, header dependency**
*Problem encountered:*
- Added FreeRTOS-Kernel as a submodule inside the week folder instead of the repo root.
- Makefile errors and typos.
- `program.elf` depended only on `$(SRC)`.

*Root cause:*
- A submodule pinned to a tag is always in detached HEAD. That's correct.
- `-I` is only for folders with headers that something includes. `.c` files go in SRC with their full path, and `MemMang/` has no header.
- Make only expands `$(VAR)`. Without `$` it is a literal file name.
- Make rebuilds only when a listed prerequisite is newer. An edit to FreeRTOSConfig.h alone would flash the old binary, which would silently invalidate the Stage 5c time-slicing experiment.

*Fix:*
- Removed and re-added the submodule at the root (`git rm -f`, delete the cached clone in `.git/modules/...`), checked out V11.3.3, and committed the pointer.
- Fixed all paths after an `ls` of the real tree.
- Added `$(CONFIG)/FreeRTOSConfig.h` as a prerequisite of the ELF. It's not in the gcc command, which uses `$(SRC)`, not `$^`.
- Added `-Wall -Wextra -Wundef`.

The build linked on the first full attempt, and the image is 21.83 KB.

**FreeRTOS Multi-LED Blink - FreeRTOSConfig.h: every value derived**
*Problems encountered:*
- I didn't understand "priorities as shifted bytes".
- I thought an unshifted 4 written to BASEPRI would mask everything.
- My configASSERT was a bare `if`, then `do {...} while (0);` with a trailing semicolon.
- I didn't know what the handler mapping did.

*Root case:*
- The F411 implements only priority bits [7:4]. Level 5 is the byte 0x50. BASEPRI and the system-handler priority registers take the raw byte.
- Writing plain 4 gives 0x04. The low nibble isn't implemented, so BASEPRI holds 0x00, and 0 means "mask nothing" (according to PM0214), not "mask everything" (that's PRIMASK's job). The kernel's critical sections would protect nothing. There's no warning, the system works almost always, and lists corrupt rarely, ending as a HardFault far away.
- A bare `if` macro steals a following `else`. With the trailing `;` inside the macro, `configASSERT(x);` adds an empty statement and breaks `if/else`.
- The startup file's `SVC_Handler`, `PendSV_Handler` and `SysTick_Handler` are weak aliases to Default_Handler. Without a rename the link still succeeds, and the first `svc 0` lands in an infinite loop.

*Fix:*
| Item | Value | Reason |
| --- | --- | --- |
| configCPU_CLOCK_HZ | 16 000 000 | reset HSI, no PLL. SysTick reload 15 999 fits the 24-bit field (max 0xFFFFFF) |
| configPRIO_BITS | 4 | |
| configKERNEL_INTERRUPT_PRIORITY | 0xF0 (level 15) | PendSV only switches when no other handler is active |
| configMAX_SYSCAL_INTERRUPT_PRIORITY | 0x40 (level 4) | CAN EXTI at 4 may call FromISR. A few microseconds of masking vs 222 microseconds per 8-byte frame (approximately equals 94 microseconds at DLC 0) is safe |
| Tick width | 32 bits | single aligned LDR, no critical section. Wraps after approx. 49.7 days, so compare by subtraction |
| configASSERT | `do { if ((x) == 0) { taskDISABLE_INTERRUPTS(); for (;;) { } } } while (0) ` | no trailing `;` |
| Handler mapping | `#define vPortSVCHandler SVC_Handler` (+PendSV, SysTick) | strong definitions override the weak ones. Old SysTick_Handler removed |
| Heap | 16 384 B | 5 tasks x (2048 B stack + TCB) = approx. 10.7 KB |

Hooks, stack-overflow checks, timers, trace and static allocation are all off.

# 2026-11-08

**Morning:**
- Continued trying to understand the FreeRTOS. Revisited the compiler prologue's and epilogue's, registers. Learned TCB, PendSV and its handler.

**Afternoon:**
- Continued learning and trying to wrap my head around the FreeRTOS. Derived the whole switching model: what triggers a switch, who decides which task runs, and how many switches happen.

**Evening:**
- For now stopped learning the FreeRTOS theory. It started make sense for me.
- Added the FreeRTOS-Kernel as a submodule.
- Started preparing the first project.

**FreeRTOS Multi-LED Blink - Why switching happens in PendSV, and what PENDSVSET really is:**
*Problems encountered:*
I did not understand why does SysTick pend PendSV instead of switching itself. Also I believed PENDSVSET is set once and the Ready tasks then run one after another.

*Root cause:*
- Nesting C handlers is always safe, so SysTick's prologue can't corrupt a preempted CAN ISR. The real danger is a swap while another handler is active. R4-R11 would hold that ISR's values, not the task's, so the switch must happen at the lowest priority when no other handler is running.
- PendSV specifically gives two things. First, one switch path for every requester: a task (vTaskDelay, queue block), an ISR (portYIELD_FROM_ISR) and the tick all just write ICSR bit 28. A task can't "call SysTick", but it can pend an exception. Second, batching: one pending bit, so three requests give one switch.
- After PendSV returns, no kernel runs in the background. The CPU is executing a task. Kernel code only runs on an API call, SysTick, a FromISR call, or PendSV. One PendSV equals one save and one load. The hardware clears the pending state on entry. Every later switch needs a new event, usually a task blocking, whitch sets PENDSVSET on its way out.

*Fix (model):*
PENDSVSET is a doorbell, and the ready lists are the queue. Ringing three times is one switch. Nobody is lost, because the lists remember who's Ready. The chain continues as long as every task eventually blocks, and Idle (priority 0, never blocks) is always there at the end.

# 2026-11-07

**Morning:**
- Finished writing down about the PendSV, SVC, interrupts under FreeRTOS.
- Learned about the differences between FreeRTOS and other RTOSes (AUTOSAR Classic OS, Zephyr etc.
- Started derive the theory myself, trying to understand why do we need the RTOS, when do we need it, what it is etc. It is ... hard. It is awesome.

**Afternoon:**
- Added 16 more GB RAM. Total: 32 GB.

**Evening:**
- Continued trying to understand the FreeRTOS.

**FreeRTOS Multi-LED Blink - Building the understanding of the FreeRTOS concepts:**
*Problems encountered:*
- After reading the theory, my honest state was "I do not understand what I'm doing". I had two wrong ideas. 
Firstly, I thought an exception is an "unexpecte internal error", as opposed to an interrupt, which is external.
Second, I described the RTOS as something that guarantees an urgent job is never delayed.

*Root cause:*
- Exceptions: on ARMv7-M, exception is the umbrella term. It means any event that stacks a frame and jumps through the vector table. Interrupts (IRQ 16+) are one kind. Only HardFault, MemManage, BusFault and UsageFault are errors. SVC (11), PendSV (14) and SysTick (15) are deliberate, and FreeRTOS fires them thousands of times per second.
The distinction that matters is timing: SVC is synchronous (taken at the instruction), while PendSV is asynchronous (it pends until its priority allows).
- The guarantee: the highest-priority Ready task runs within bounded latency and never waits behind lower-priority work. It can still be delayed by any ISR, kernel critical section, the switch itself, or priority inversion. FreeRTOS knows priorities, not deadlines. Turning deadlines into priorities is my job, and the usual rule is that a shorter period gets a higher priority.

*Fix:*
Rewrote my "why an RTOS" notes.

- A superloop's period is the sum of every job's worst case, so one slow job shifts all the others.
- An RTOS gives each job its own loop, stack and priority, and switches by saving the CPU state onto that task's own stack.
- It's concurrency, no parallelism.
- ISRs stay ISRs: the ISR grabs the data, and a task processes it.
- A blocked task costs zero CPU but not zero RAM, because its stack stays reserved.

**FreeRTOS Multi-LED Blink - Who saves which registers, and why PendSV is naked:**
*Problems encountered:*
I believed SysTick entry saves R4-R11 only the task's stack. When asked what protects the logger's R4 if SysTick's C code uses R4, I said "the logger's stack". Additionally I didn't understand the question "what if PendSV used a normal prologue?".

*Root cause:*
Three different actors save registers:

| Actor | Saves | Where | When |
| --- | --- | --- | --- |
| Hardware | R0-R3, R12, LR, PC, xPSR | active SP before entry (PSP for a task) | every exception |
| Compiler prologue/epilogue | only the R4-R11 that function uses | MSP (Handler mode) | every handler that uses them |
| PendSV (FreeRTOS asm) | R4-R11 (+S16-S31), EXC_RETURN | the outgoing task's own stack | only on a switch |

While SysTick runs, the logger's R4 is still in the CPU register. If the handler uses R4, its prologue parks it on MSP and the epilogue puts it back to the same owner. That works for nesting, but fails for a switch. If PendSV were plain C, it would push the logger's R4 to MSP, swap PSP, and pop the logger's R4 into the LED task. Nothing would ever have saved the LED task's own R4. MSP can't hold it until later either, because every ISR reuses MSP from the same top.

*Fix (understanding):*
`xPortPendSVHandler` is naked: no prologue, no epilogue. It pushed R4-R11 and EXC_RETURN through R0 = PSP onto the outgoing task's stack, and pops the incoming task's set from its stack. For a task that never ran, pxPortInitialiseStack() writes dummy values there.

# 2026-11-06

**Morning:**
- Ordered 16 GB of RAM and thermal paste.
- Started learning the RTOS (FreeRTOS): what is is, tasks and task states, scheduling and context switching triggers.

**Evening:**
- Learned about the FreeRTOS ticks and context switching on Cortex-M4: two stack pointers, task's saved context, PendSV.

**Problems encountered:**
- (None today) etc

**Root cause at the register level:**
-

# 2026-11-05

**Morning:**
- Finished the SPI interview questions for now: 12 out of 12 done.
- Wrote a Linkedin post about the error handling bug in the Integration Project.

**Evening:**

**Problems encountered:**
- (None today) etc

**Root cause at the register level:**
-

# 2026-11-04

**Morning:**
- Reminded myself the SPI theory.
- Started answering the most relevant questions about SPI (interview-like): did 4 out of 12. 8 to go.

**Evening:**
- Continued answering the relevant questions about SPI: 4 more. 8 out of 12. 4 to go.

**Problems encountered:**
- (None today) etc

**Root cause at the register level:**
-

# 2026-11-03

**Morning:**
- Finished the Integration Project README.md.
- Started learning the theory: DWT, CPU time spent on I2C traffic, cycles counting, resistors, endianness.

**Evening:**
- Learned about ADDR, ACK and STOP in N=1 I2C transactions.

**Problems encountered:**
- (None today) etc

**Root cause at the register level:**
-

# 2026-11-02

**Morning:**
- Almost finished the Integration Project README.md: Known Limitations are left.

**Evening:**
- Wrote the Known Limitations section and finished the Breadboard Circuit section.

**Problems encountered:**
- (None today) etc

**Root cause at the register level:**
-

# 2026-11-01

**Morning:**
- Finished the Stage 4 and 5. Made the profiling table.
- Wrote a Breadboard Circuit README.md part.
- Dismanteled the breadboard circuit. Organized my wires, parts, board and peripherals.

**Afternoon:**
- Completed the Journal logs for 20.10, 21.10, 22.10, 23.10.

**Evening:**
- Completed the Journal logs for 24.10, 25.10, 27.10, 28.10, 30.10, 31.10, 01.11.

**Multi-Sensor Logger - End-to-end test and the 10-minute run:**
*Problems encountered:* 
The firmware counters alone couldn't prove the stream was correct on the wire.

*Root cause:*
Only the host can verify sync, CRC and record ordering, and cangen't incrementing payload is the only independent check for gaps.

*Fix:*
Ran a Python decoder, `logger_rx.py`. It self-checks the CRC against 0x906E, finds the sync, verifies the CRC, decodes both record types, and counts cangen gaps.

*3 minutes run:*
* Host: 
CAN ok 81000; sensor 2642 (= approx. 13.2/s); CRC err, unknown type, skipped bytes, gaps all 0.
* Firmware:
`tx_drop_counter`, both push counter, `cumulative_error_counter` all 0

*10 minutes run (-n 27272):*
* Host:
CAN 272727/272727, 0 gaps, 0 CRC errors; sensor 8956 over about 680 s (13.2/s), all "fresh"
* Firmware:
all counters 0

Sensor values were 26.9°C, 1027 hPa and 80 RPM in the 3-minute run (25.3-25.4°C in the 10-minute run). The status reports "retrying" until the first measurement completes (`measure_tick == 0`), and "dead" for FAULT/DEAD.

**Multi-Sensor Logger - Stage 5: Profiling table and CPU load:**
*Problems encountered:*
The worst-case measurements came out huge: TXE byte 5736 cycles, `sensor_fill` 5807, `CalculateData` 5287.

*Root cause:*
Preemption inflates the worst case again. USART at priority 9 can be interrupted by CAN (4390) and TIM2 (690), and 4390 + 690 + entry/exit = approx. 5200, close to the 5736 measured. A worst case measures latency; the load table needs each function's own cost.

*Fix:*
Recorded the minimum (initialized to `UINT32_MAX`), which is the uninterrupted run, and added about 24 cycles of entry/exit for ISRs. I2C EV events per measurement were estimated at about 120 (14-16 status polls * 6 events + 20 for the burst + 3 for CTRL_MEAS).

* TIM2 handler: 667 cycles, 66.7 rate/s, load 0.28%
* CAN ISR: 3615 cycles, 450 rate/s, load 10.2%
* I2C EV event: 136 cycles, 15000 rate/s, load 12.75%
* USART TXE byte: 152 cycles, approx. 9300 rate/s, load 8.8%
* `can_fill` + CRC: 1143 cycles, 450 rate/s, load 3.2%
* `sensor_fill` + CRC: 1113 cycles, 13.3 rate/s, 0.09%
* CalculateData: 944 cycles, 125 rate/s, 0.74%

The total is about 5.77 M cycles/s, roughly 36% of 16 MHz, so about 64% headroom. The dominant rows are I2C EV (many cheap events, mostly 0xF3 polling) and the CAN ISR (few expensive ones, polled SPI).
Future improvements, out of scope for now: wait the known maximum conversion time instead of polling 0xF3; DMA for UART TX; -O2.

# 2026-10-31

**Morning:**
- Wrote a Linkedin post about the I2C SR1 |= ACK bug in the Integration project.
- Continued implementing the Stage 3: CAN fill function.
- Continued deriving and implementing the USART and the TX ring.

**Afternoon:**
- Implemented the USART TX ISR path. Updated the Ring Buffer driver.

**Evening:**
- Finished and tested the Stage 3.

**Multi-Sensor Logger - Stage 3: Building records byte by byte, and five small bugs:**
*Problems encountered:*
Building the 22-byte sensor record (sync, type, timestamp, temp, pressure, fast channel, status, CRC) and the 20-byte CAN record produced a chain of bugs.

*Root cause:*
- Struct copy: a struct with the same fields has `sizeof` = 24 (padding after type and after status), and memcpy on the little-endian M4 sends bits 7-0 first.
- Union: `message.payload.tick_count = SysTick_GetTick()` overwrote the first 4 bytes of the CAN frame in the union. The timestamp belongs outside the union.
- CRC variant: my week-25 code is reflected (0x8408) with a final XOR of 0xFFFF (CRC-16/X-25).
- CRC call: `crc16_table(sensor_buf[2], 20U)` passed the value 0x02 as an address (read from 0x00000002), and a length of 20 instead of 18 (last - first + 1 = 19 - 2 + 1). An earlier `start_index` parameter had quietly changed len into an end index.
- Cast precedence: `(uint8_t)value >> 8` casts first, so the high byte was always 0. Sync read 00 55, and every CRC lost its high byte (00 A8 instead of AD 88). The host would have rejected every record.
- Type byte: `can_fill` wrote `RECORD_TYPE_SENSOR`. The CRC can't catch that, because the type is inside the CRC range.

*Fix:*
- `put_be16`/`put_be32` helpers using shifts on the value (endianness-independednt), with an explicit `(uint32_t)` case for signed fields.
- Fixed offsets: sensor CRC over `&buf[2]`, length 18; CAN over `&buf[2]`, length 16.
- `(uint8_t)(value >> 8)`.
- Sync 0xAA55 instead of 0xAAAA, because a pattern with two different bytes can't match itself shifted by one byte.
- Shared constants in app_config.h.
- `id & 0x7FF`, `dlc & 0xF`, data zeroed past DLC.
- CRC moved into a reusable module and verified against the standard check value: "123456789" -> 0x906E.

**Multi-Sensor Logger - Stage 3: Sensor record rate and TX ring sizing:**
*Problems encountered:*
I had to decide how often to send sensor records, and I couldn't wrap my mind around how long a main iteration takes without `logger_snapshot()`.

*Root cause:*
- Option A, one record per measurement: about 125 measurements/s x 22 B = 2750 B/s, plus 9000 B/s of CAN = 11750 B/s > 11520. Constant overflow.
- The TXE ISR keeps draining while main stalls, so a slow main never fills the ring. The burst that fills it comes after a stall, when main converts a full queue into records back to back.

*Fix:*
- Option B: one sensor record every 5 control ticks (75 ms), about 13.3/s = approx. 293 B/s. Total = approx. 9300 B/s, about 81% of UART. This finally gave the tick message a real job.
- Ring size: the queue holds at most 15 messages, so 15 * 22 = 330 B, rounded to 512. Index type `uint16_t`, mask 511.

**Multi-Sensor Logger - Stage 3: Interrupt-driven UART TX:**
*Problems encountered:* I wanted to reuse the queue module for the TX ring and I doubled whether the polluting the shared `uart.c` driver with project code is worth it. The first implementation had also several bugs.

*Root cause:*
- Queue module: with item size 1 there's no "is there room for 22?" check. With item size 22, CAN records leave 2 garbage bytes per slot and desync the host.
- Interrupt storm: setting TXEIE in `usart2_init` with an empty ring causes a storm. TXE is a level flag, so the ISR fires forever and main never runs.
- Missing barriers: without them in push and pop, the compiler may move head before the data store.
- TXE check: TXE is 1 whenever DR is empty. In a TX + RX build, an RX interrupt would run the TX branch unless it also checks TXEIE.
- Drop counter: `*drop_counter++` incremented the pointer, not the counter.
- Priority: USART2 was never given one. The reset value 0 is the most urgent in the system and would preempt TIM2.

*Fix:*
- Reused my week-20 byte ring, plus `ring_buffer_free_space()` = mask - used. It returns 511 when empty, so the reserved slot is counted.
- `__COMPILER_BARRIER()` between the data access and the index move.
- New mode `UART_MODE_TX_ISR`, with buffer size from `UART_TX_BUFER_SIZE` in app_config.h.
- `usart2_tx_write()`: check space, push all bytes or count a drop, then set TXEIE (CR1 bit 7).
- The TX branch checks `SR & TXE` and `CR1 & TXEIE`, pops and writes DR, and disables TXEIE when the ring is empty.
- USART2 at priority 9 (`IPR[38]`, `ISER[1]` bit 6). A late TXE only leaves a gap on the wire, while a late RXNE would lose a byte.
- The CR1 RMW race between main and the ISR is safe by ordering: main sets TXEIE only with  >= 20 bytes queued, and the ISR clears it only when the ring is empty, about 87 microseconds per byte away.
- Removed printf from the logger build, because two writes to DR would interleave bytes.

# 2026-10-30

**Morning:**
- Wanted to write a post on Linkedin, but found the bug with failed BMP280 transactions under the CAN load. Debugged it. Fixed it.

**Evening:**
- Tested and integrated the fix. Understood what have I done :)

**Multi-Sensor Logger - Stage 2: Root cause, a CR1 read-modify-write while STOP was pending:**
*Root cause:*
A 16-entry ring of I2C events (CYCCNT, SR1, state), written only by the EV handler, showed the pattern: the transaction right after a 1-byte read always died after its address, about 1100 cycles (70 microseconds) after that read's RxNE. The captured failures happened at boot in READ_CALIBRATION, where the sensor went FAULT/DEAD after four. The N=1 RxNE handler did `CR1 |= ACK` while the hardware was still executing the STOP set at ADDR.
- Without delay: both the read and the write see STOP = 1, so writing 1 back is harmless.
- With a delay (the CAN ISR's BASEPRI window, or the TIM2 motor tick): the RMW straddles the moment hardware clears STOP. It reads 1, the hardware clears it, and the write sets its again. A fresh STOP request waits silently and fires in the next transaction right after the address. The master is released with no error flag.

The reference manual (RM0383)(I2C_CR1): software must not write CR1 while STOP, START or PEC is pending. One mechanism explains every number: rare without load, mostly BASEPRI, the rest TIM2.

*Fix:*
No CR1 writes after STOP is requested.
- Removed the ACK write from the N=1 RxNE branch.
- Removed four post-STOP writes in the BTF branches (N=2: POS clear + ACK; N>=3: ACK, in both RX and TX_RX paths).
- Restored ACK and POS in `I2C_PolStopConfirmation()`, only after BUSY=0.

*Result:* 0 errors, 81000/81000 with `NVIC->ISER[1] = 257` (bits 0 and 8), so the CAN interrupt was verifiably on.

# 2026-10-29

**Morning:**
- Implemented the big-endian helpers.
- Implemented the sensor fill function.
- Extracted the CRC16 driver to the separate reusable driver.
- Integrated the CRC16 driver to the Integration project.

**Evening:**
- Tested the CRC and the Sensor fill in the Integration project.

**Problems encountered:**
- (None today) etc

**Root cause at the register level:**
-

# 2026-10-28

**Morning:**
- Debugged BMP280 interaction with CAN load 450 frames per second. Found the electrical hardware caused issue of dropped frames. The Stage 2 is done.

**Evening:**
- Started deriving the Stage 3: CAN and logger structs, their offsets.
- Started implementing the big-endian 16 and 32 bits functions.

**Multi-Sensor Logger - Stage 2: Forced-timeout test found a length-blind timeout:**
*Problems encountered:*
- My one-shot `skip_stop_once` first used `if (!skip_stop_once)`, which never skipped.
- After fixing it, one injected fault produced 3 errors, `retries` reached 3, and one glitch would have killed the sensor.

*Root cause:*
- The first cleanup found `hi2c.state = ERROR`, not RX_ADDR. With STOP skipped, BUSY stays 1, so `I2C_PollStopConfirmation()` timed out after about 2 ms and set ERROR before the 3 ms helper fired.
- After cleanup the bus was healthy (SR2 = 0, SCL and SDA both high on PB6/PB7).
- The second cleanup hit the retry's 24-byte calibration read: RxLength = 24, index = 18, BTF and RxNE set, ACK = 1. It was a healthy transaction, and RX_ADDR is the normal state for the whole N>=3 data phase.
- The calibration read is 9 * (1 + 1 + 1 + 24) + 3 = 246 bits = 2.46 ms on the wire, but `>= 3` ticks guarantees only 2 ms. The timeout aborted it mid-byte and left the bus unusable for the next start.

*Fix:*
Timeout raised to `>= 5` ticks (guaranteed >= 4 ms, about 55% margin over ~2.55 ms worst case). It's a named macro, with the derivation in the comment. 
Retest from boot:
- `cumulative_error_counter` = 1
- `sb_hits` = 20795 and growing
- the pipeline cycles normally

**Multi-Sensor Logger - Stage 2: I2C failures under CAN load, the investigation and its wrong turns:**
*Problems encountered:* 
CAN passed (81000/81000, 0 queue drops), but the BMP280 lost 80-190 transactions per 3-minute run under 450 frames/s, and 0 without CAN traffic.

*Root cause (narrowing):*
- Per-state counters: all timeouts, `[MEASURING] = 189`, `[READ_MEASUREMENTS] = 7`. The 15 ms conversion timeout never fired.
- `NVIC->IPR[40] = 0x80`: CAN really was at 8, so it couldn't preempt I2C. The N=1 window theory was dead.
- Registers at `I2C_Cleanup` showed state TX_ADDR, `SR1 = 0`, `SR2 = 0` (MSL = 0, BUSY = 0), and `CR1` = PE + ACK. The master had silently left master mode after the address byte.
- Counters on AF, ARLO, BERR and both `I2C_PollHardwareBusy` branches were all 0.
- `I2C_Process()` silently wipes AF/ARLO, so `error_code = 0` alone proved nothing.
- I disabled CAN with `NVIC->ICER[1]`, saw the errors stay, and concluded that it is an electrical issue. That test was invalud: `mcp2515_init()` ends with `NVIC->ISER[1] = (1 << 8)` and re-enabled it.
- Repeated with the interrupt verifiable  off (ISER checked in GDB): 0 errors. So it was software all along.
- Bisect: removing only the CAN ISR's BASEPRI section cut errors from about 190 to 36.
- The SPI chip select (PA4, ODR read-modify-write) can't touch PB6/PB7, so that was ruled out.

# 2026-10-27

**Morning:**
- Finished implementing the Stage 2.

**Evening:**
- Finished debugging and testing the Stage 2 and its fault recovery/fault detection.

**Multi-Sensor Logger - Stage 2: Missed-STOP timeout and I2C cleanup:**
*Problems encountered:*
If STOP is never set, the BMP280 waits forever, because "no DONE" returned OK with no bound. My first plan reused `measure_start_tick` (the 15 ms conversion timer).

*Root cause:*
- A transaction bound and a conversion bound are different waits and need separate start ticks.
- `>= N` SysTick ticks guarantees only N-1 ms.
- The BMP280 ERROR state retries only when `hi2c.state == IDLE`, which never happens after a hang.
- `request_status` stayed FIRED, so the next function would wait for a completion that never comes. 

*Review also found:*
- `ReadMeasurements` had no return after its DONE branch, so it fired a second burst read into raw_adc while the state moved to RECONSTRUCT.
- `ReadCalibration` and `WriteCtrlMeas` had no timeout at all.
- Any INIT failure went to FAULT, so a power-up glitch was permanent, and retries restarted at CTRL_MEAS with zero calibration data.

*Fix:*
- One helper, `BMP280_InflightTransactionTimeout()`, with its own `missed_stop_start_tick` set next to `request_status = FIRED`. On timeout it calls `I2C_Cleanup()` and resets `request_status`.
- `I2C_Cleanup()` runs:
* `hi2c.state = IDLE` first, so the EV guard discards stale events during the reset.
* Request STOP.
* Bounded 2 ms wait on BUSY.
* SWRST set, then cleared.
* `I2C_Reinit()`.
* Reset index, phase and mode.
- Added the missing return and the missing timeouts.
- Chip-ID mismatch -> FAULT; any other failure -> ERROR.
- ERROR retries from INIT while `isInitialized == 0`.

**Multi-Sensor Logger - Stage 2: Error counting, FAULT handling and C pitfalls:**
*Problems encountered:*
- The FAULT state printed its message on every loop iteration (41 characters = approx. 3.6 ms per pass), and the earlier version froze main with `while(1)`.
- My cumulative error counter in the ERROR case counted once per loop pass, and missed the final failure that leads to FAULT.
- The guard is `enter_error()` never let anything through.
- `BMP280_Status_t init_res = ...` sat directly after a case label.

*Root cause:*
- The ERROR case body runs on every main loop pass until I2C is IDLE, so one error could count hundreds of times.
- `(state != ERROR) || (state != FAULT)` is true for every value, so the function always returned early: no counting and no state change.
- A declaration right after a label is an error before C23.

*Fix:*
- FAULT prints once (with `\n`) and moves to a terminal `BMP280_STATE_DEAD` with an empty case. The loop keeps draining the queue and logging CAN.
- `enter_error()` sets the state and counts once per detected failure. Chip-ID -> FAULT counts; ERROR->FAULT (retries exhausted) doesn't, because that failure was already counted.
- Guard changed to `&&`.
- Declaration moved above the switch.

# 2026-10-26

**Morning:**
- Continued implementing the Stage 2: measured the I2C EV interrupt window values, redefined the scope of the project, almost finished the Stage 2.

**Evening:**
- Continued designing the Stage 2: Missed-STOP timeout ("no bus hangs").

**Problems encountered:**
- (None today) etc

**Root cause at the register level:**
-

# 2026-10-25

**Morning:**
- Finished implementing the Stage 1.

**Afternoon:**
- Started designing the Stage 2: BMP280 integration.
- Wired the BMP280 into the breadboard circuit.
- Integrated the BMP280 and I2C drivers into the Integrated project. 
- Continued to derive and design the Stage 2.

**Evening:**
- Wrote a Linkedin post about the logger struct and seqlock. Started cleaning the profile.

**Multi-Sensor Logger - Stage 1: Refactor bugs:**
*Problems encountered:*
The refactored main.c was half-migrated, with several silent bugs.

*Root cause:*
- `Encoder_Init()` was never called (TIM1 clock off), and the ISR still read TIM1->CNT through an old global prev_count.
- `EMA_Init(&ema, 1, 4)` set up `ema`, but the ISR updated `ema_filt` (k=0, frac=0). I first thought the acc would grow by x each sample. In fact `acc >> 0` is acc, so `acc += x - acc` gives acc = x: alpha = 1, no filtering at all.
- TIM2 still had ARR = 159999 (10 ms) while dt was 15 ms. The speed read 2/3 of reality, so the integral drove the motor to about 120 RPM while the reading said 80. That is a scale error the controller cannot see.
- `derivative` was uninitialized on the first PID call.
- The `SCB->CPACR` FPU enable was missing. With `-mfpu=fpv4-sp-d16 -mfloat-abi=hard`, the first fload instruction faults and escalates to HardFault (FORCED).
- A printf in the TIM2 ISR (priority 1): polled UART at about 87 microseconds per character, inside the most urgent interrupt.

*Fix:*
- Called `Encoder_Init()` and used `Encoder_ReadDelta()`.
- Pointed `EMA_Init` at the filter the ISR actually uses.
- ARR from integer math, `CONTROL_TICK_MS * (TIMER_CLOCK / 1000U) - 1U`, from the same macro as dt.
- `derivative = 0.0f` on the first call.
- CPACR + DSB/ISB restored.
- Counters instead of the ISR printf.
- Init failures call `halt_init()`: `Motor_Disable()` (STBY low via BSRR bit 30), then `while (1)`.

**Multi-Sensor Logger - Stage 1: Verifying the refactor and TIM2 jitter:**
*Problems encountered:*
`min_period` read 0, and I guessed 0.

*Root cause:*
`min_period` was a static starting at 0, so `period < min_period` was never true. A real minimum period can't be 0.

*Fix:*
Initialized `min_period` to `UINT32_MAX` and skipped the first entry with a `have_last` flag. Results:

* TIM2->ARR - Value: 239999
* Period, min/max - Value: 239873 / 240121 (+-127 cycles, symmetric)
* TIM2 handler - Value: 643 typical / 690 worst (40-43 microseconds)
* CAN ISR - Value: 3591 typical / 4390 worst
* Clean 27000 run - `can_counter` = 27000, both push counters 0
* Fault run - `tim2_push_counter` = 503 (prediction: at least ~440)

- The period is symmetric because a late entry makes one period longer and the next shorter by the same amount.
- The 127-cycle lateness is under the ~160-cycle bound set by the CAN ISR's BASEPRI window.
- The CAN worst case grew by about 719 = approx. one TIM2 preemption (690 + 24), the predicted flip.

**Multi-Sensor Logger - Stage 2: I2C priority and the N=1 STOP deadline:**
*Problems encountered:*
- With CAN at 4 and I2C EV at 5, I compared the I2C delay to the 155-cycle BASEPRI window.
- I firstly derived the master transmitter sequence when the question was the master receiver.

*Root cause:*
- I2C EV waits for the whole CAN ISR (224 - 274 microseconds), not just its push.
- Late events are usually harmless, because hardware stretches SCL. But the 1-byte receive (my 0xF3 poll) has a real deadline: ACK clear -> ADDR clear (SR1 then SR2) -> STOP. After ADDR clears, SCL is released and the byte clocks in. STOP must be set before the last clock, so the design target is 8 data clocks = 80 microseconds (1280 cycles).
- In the N=2 and N>=3 paths, STOP is set while BTF holds SCL low, so there is no deadline there.

*Fix:*
- Moved CAN to priority 8. Final table: TIM2 1, SysTick 2, I2C EV 5, I2C ER 6, CAN 8.
- Measured EV at 112 cycles typical (962 worst, one TIM2 preemption) and the undisturbed window at 47 cycles.
- Forced the worst case by pending TIM2 (`NVIC->ISPR[0]` bit 28) and SysTick (`SCB->ICSR` PENDSTSET) inside the window: 928 cycles = 58 microseconds. Margin: 352 cycles, 27.5%.
- TIM2 alone measured 875 against the predicted 761. The in-handler 690 misses about 114 cycles of overhead. Cause not investigated, because the bound is measured, not derived.

Decision: accept, and document the invariant that TIM2 handler growth eats this margin.

# 2026-10-24

**Morning:**
- Finished building the breadboard circuit: the DC motor, MCP2515, lever shifter, CANable, UART-to-USB adapter, ST/LINK. Tested with multimeter and fixed some problems.
- Finished the Stage 1.
- Started moving the Motor Speed Control Loop in the project, realized that I have conflict - two TIM2 with Motor Control Loop TIM2 with priority of 1 and 15 ms interrupts.
- Extracted the queue to the reusable generic driver.

**Afternoon:**
- Extracted the PID in the separate reusable driver.
- Extracted the EMA in the separate reusable driver.
- Extracted the Encoder in the separate reusable driver.
- Extracted the Motor output in the separate reusable driver.

**Evening:**
- Continued refactoring the Motor Speed Control Loop for the Stage 1.

**Multi-Sensor Logger - Stage 1: Frame accounting and the queue-full fault test:**
*Problems encountered:*
- 27000 frames gave `can_counter = 27000`, but `tick_counter = 7031` instead of the ~5940 expected for 59.4 s.
- In the fault test, where main stopped popping at 24000, I came out 12 frames short.

*Root cause:*
- The extra ticks were my ~10 s halt delay. 7031 ticks is 70.3 s, against 59.4 s of traffic. Compare frames to cangen's count, never to ticks.
- The 12 frames were still in the queue: 27000 = 24000 popped + 2988 rejected + 12 queued.

*Fix:*
I dumped the queue in GDB and confirmed:
- head = 15, tail = 0: 15 live entries, 12 CAN + 3 ticks (5921 + 5923), with slot 15 reserved.
- cangen's incrementing payload: slot 15 held 0x5DBF (23999, the kast popped), and slots 0-14 held 0x5DC0-0x5DCB with no gaps.
- ID check: (36 << 3) | (96 >> 5) = 0x123.
- Queue-full counters are written only by their own ISR. TIM2's sits inside the BASEPRI block, which makes it doubly safe, but the singer-writer rule is the real reason.

**Multi-Sensor Logger - Stage 1: Merging the motor project and extracting reusable modules:**
*Problems encountered:*
The logger design assumed TIM2 at 10 ms and priority 8. My motor project already used TIM2 and 15 ms and priority 1 for the PID loop, and I was about to copy PID, EMA and queue code into a second project.

*Root cause:*
There is only one TIM2, and the PID gains were tuned for 15 ms. With TIM2 at priority 1 the race flipped: CAN (4) became the interruptible producer. Copied code also meant two diverging version.

*Fix:*
- Kept 15 ms, so the expected CYCCNT delta is 240000 and the tick rate about 67 Hz.
- The CAN ISR now raises BASEPRI to 1 around its push. That blocks TIM2 and SysTick for one 20-byte copy.
- Split the code into: 
* Pure logic: PID, EMA, queue. No register access, and the parameters (dt, target, k, frac, item size) are passed it.
- Peripheral drivers: encoder (TIM1) and motor (TIM4 PWM + H-bridge). The motor driver takes u as a parameter, returns the CCR value for the caller to log, and no longer touches the global u or the logger.
- Application glue: the TIM2 ISR body stays in main.c, and TIM2 is not a "motor peripheral".
- Safe start order kept: brake, STBY low, PWM, STBY high last.


# 2026-10-23

**Morning:**
- Started implementing the Integration project: TIM2 init function.

**Evening:**
- Continued implementing the Stage 1: skeleton - TIM2 tick, queue, fast channel running, ISR cost measured.

**Multi-Sensor Logger - Stage 1: TIM2 time base, first-period bug and the 8-cycle offset:**
*Problems encountered:*
- My copied TIM2_init from the previous project used down-counting.
- PSC, CNT and SR.UIF were not set explicitly.
- I assumed "16 MHz everywhere".
- The first DWT measurement of the period gave 160008 cycles, not 160000.

*Root cause:*
- After reset CNT = 0. In down-counting the first clock underflows immediately, so the first interrupt fires about 62.5 ns after CEN instead of 10 ms.
- A stale CNT or a pending UIF from a previous run (re-init, bootloader handoff) would distort the first period or fire the ISR at ISER.
- `RCC->CFGR = 0` gives SWS= 00 (HSI), HPRE = /1 and PPRE = /1. With an APB1 prescaler of 1, TIMxCLK = HCLK = 16 MHz, so it's proven.
- The 8 extra cycles came from my handler: the first capture ran after one compare (`interrupts_count == 0`), the second after two. The captures weren't at the same distance from ISR entry.

*Fix:*
- Up-counting.
- Explicit `PSC = 0`, `CNT = 0` and `SR &= ~UIF`, all before ISER and CEN.
- DWT enabled via DEMCR bit 24 (TRCENA) and DWT_CTRL bit 0 (CYCCNTENA).
- The CYCCNT capture moved to the first line of the handler, after which the delta read exactly 160000.
- Formula: period = (PSC + 1) * (ARR + 1) / f_timer.

**Multi-Sensor Logger - Stage 1: ISR cost, BASEPRI window and the 3898-cycle outlier:**
*Problems encountered:*
TIM2 measured 208 cycles at idle. Under CAN load, `worst_delta` jumped to 3898 while the typical value stayed at about 215.

*Root cause:*
- An in-handler capture excludes hardware entry (stacking, vector fetch), the compiler prologue, the epilogue and exception return, plus anything before the first capture.
- CYCCNT keeps counting while a higher-priority ISR runs. 3891 = approx. 215 (TIM2's own cost) + 3671 (the CAN ISR's worst case) + a few cycles of stacking, so the CAN ISR ran inside TIM2's unprotected part (before the BASEPRI value).
- Expected hit rate: a 60-cycle window at 450 frames/s gives P = approx 1 - e^(-450 * 60/16 MHz) = approx. 1.69 * 10^(-3) per tick, about 10 hits per minute. That fits a single large outlier.

*Fix:*
Measured the CAN ISR directly with its own single-writer worst-case variable.

* TIM2 handler (with -O0)   Cycles: 215     Time: 13 microseconds
* BASEPRI-raised interval   Cycles: 155     Time: 9.7 microseconds, 4% of the 222 microseconds frame gap
* CAN ISR                   Cycles: 3633 - 3671     Time: 227-230 microseconds

The CAN ISR is about 10% of the CPU at 450 frames/s. It is also longer than 222 microseconds, so 100% bus load is impossible.

# 2026-10-22

**Morning:**
- Finished designing the Stage 0: all ISRs, all timings are done. The implementation is next.

**Evening:**

**Multi-Sensor Logger - Stage 0: MPSC race and the BASEPRI direction:**
*Problems encountered:*
In original design both the CAN EXTI ISR (priority 4) and TIM2 (priority 8) push into one queue. I believed BASEPRI masks the more urgent interrupts, so that writing TIM2's lever would block 0-7.

*Root cause:*
If TIM2 has read head and CAN preempts it with a full push, TIM2 resumes with the old head, overwrites CAN's slot, and the CAN event disappears silently. A compiler barrier doesn't help, because the problem is preemption, not instruction order. BASEPRI blocks every priority number equal to or greater than its value (same or less urgent), and 0 disables it.
Writing 8 would have blocked 8-15 and left CAN at 4 free to preempt: a fix that looks like a fix but isn't.

*Fix:*
In TIM2: save BASEPRI, raise it to 4 (blocks 4-15, including CAN), push, then restore the saved value. My `__set_basepri()` wrapper does the `<< 4` shift internally and carries a "memory" clobber, so the compiler can't move the push out of the section. 
Cost: one push of a few microseconds, against 222 microseconds between frames.

**Multi-Sensor Logger - Stage 0: TX ring drop policy, TXEIE order and ownership table:**
*Problems encountered:*
- I called drop-newest policy "LIFO".
- I said a stale tail read could make main see less free space than really exists and treated that as a danger.
- I assigned the TX ring's reader to "the PC".
- I created per-ISR "TX record dropped" counters.

*Root cause:*
- Drop-newest (tail drop) is the right policy, and the strongest reason is the single-writer rule: drop-oldest would make main move tail, which the TXE ISR owns.
- The ISR only ever advances tail, so a stale read makes free space look smaller, never larger. That's the safe direction, and no critical section is needed.
- Records are built in main after pop(), so a full TX ring is only ever detected in main.
- TXE is a level flag. If TXEIE is enabled before head moves, the ISR can see an empty ring, disable TXEIE, and leave the new byte stranded.

*Fix:*
- Whole record or nothing.
- Push the bytes, move head once, then enable TXEIE.
- One main-owned drop counter.
- Each queue producer owns its own queue-full counter.
- The latest filtered value is a single aligned 32-bit word: written by TIM2, read by main, atomic, and `volatile`. A pair of values in a struct would need more than that.

# 2026-10-21

**Morning:**
- Continued designing the integration project: calculating the timings of CAN frames, BMP280 messages etc.

**Evening:**
- Continued designing the CAN logger record.

**Multi-Sensor Logger - Stage 0: Queue depth from worst-case arrival:**
*Problems encountered:*
I had to size the event queue for a 3 ms worst-case main iteration. My CAN frame count was 13 per 3 ms, which was too low.

*Root cause:*
- A standard 8-byte frame is 108 bits (1 SOF + 12 arbitration + 6 control + 64 data + 15 CRC + 1 delimiter + 2 ACK + 7 EOF). I forgot the 3-bit interframe space, so back-to-back frames take 111 bits, or 222 microseconds at 500 kbit/s.
- 3000/222 = 13.5, and I floored it. A window can catch frames at both edges, so the maximum count is the ceiling, 14. I had used ceiling logic correctly for TIM2 (at most 1 tick per 3 ms window).
- Bit stuffing only makes frames longer, so the unstuffed frame is the worst case for arrival late.

*Fix:*
16 = 14 CAN + 1 tick + 1 reserved slot. It's a power of two, so indices use a mask. 8-byte frames at 100% bus load, 3 ms main iteration.

**Multi-Sensor Logger - Stage 0: CAN log record format and UART bandwidth:**
*Problems encountered:*
I mixed up the CAN frame (what arrives from the bus) with the log record (what I send over UART). I also argued that a 1-byte sync could only hold 0x0-0xF, and listed a length field even though the record is fixed-length.

*Root cause:*
- A byte has 256 values, and no sync value is ever unique, because any byte can appear in a timestamp or in data. The sync is only a candidate start of a record, and the CRC confirms it. Two bytes still help, because a random match froms from 1/256 to 1/65536.
- In a fixed-length record the receiver already knows the size, and DLC alone says how many of 8 data bytes are valid.
- The CAN bus CRC is checked by the MCP2515 and never reaches me. My CRC protects the UART link.

*Fix:*
The CAN log record is 20 bytes: sync (2), type (1), timestamp (4), ID (2), DLC (1), data (8), CRC (2).

- The timestamp is the 1 ms SysTick counter, which wraps after 2^32 ms = 49.7 days. It is captured in the CAN ISR, because main can be up to 3 ms late.
- Padding bytes are zeroed, so identical frames give identical CRCs and no stale data leaks.
- The CRC covers type through data, not the sync.
- On a CRC mismatch the host drops the record and resyncs. There is no retry, because the UART is TX-only.

Bandwidth: 11520 B/s / 20 B = 576 records/s, against about 4500 frames/s at 100% bus load.The definition of Done: no overflow at 450 frames/s (10% bus load, 78% of UART) for 10 minutes.

# 2026-10-20

**Morning:**
- Wrote the README.md part for the Digital Filters topic.
- Wrote a Linkedin post about the Digital Filters. The topic is done.

**Evening:**
- Started the Data Structure integration project: started designing.

**Multi-Sensor Logger - Stage 0: Project goal:**
*Problems encountered:*
The project integrates weeks 20-27 into one node: a fast channel (encoder speed with EMA), a slow channel (BMP280), CAN frame logging via the MCP2515, and CRC-protected records streamed over UART. The first design question assumed the BMP280 batch blocks main for about 48 ms. I first answered that CPU time equals bus time, and that the fast channel would need to "preempt" the BMP280.

*Root cause:*
The 48 ms came from the week 24th estimate of batch latency (7 conversions x 6.4 ms plus bus time). That is the time until results exist, not time main is stuck. 
My I2C driver is interrupt-driven and the BMP280 state machine is called once per main loop iteration, so nothing waits on the sensor.

My numbers:
* One 6-byte burst read is 9 * (address-write + register + address-read + 6 data) + 3 (START, repeated START, STOP) = 84 bits, or 840 microseconds at 100 kHz.
* One 0xF3 status poll is 39 bits, or 390 microseconds.
* CPU cost per burst is about 20 events * (12 entry + 10 exit + ~60 handler cycles) = approx. 164 cycles, about 10 microseconds at 16 MHz, roughly 1% of the wire time.

The 0xF3 "measuring" bit doesn't make the conversion faster. It tells me where it's done, so the CPU can do other work in between.

*Fix:*
No sensor block, the BMP280 is event-driven, and the TIM2 ISR owns the fast-channel sample. A long main iteration delays processing of a sample but never the sample itself. The real long iteration was the BMP280 READY printf: 31 characters * 10 bits * 8.68 microseconds = approx. 2.7 ms, rounded to 3 ms.

# 2026-10-19

**Morning:**
- Made conclusions and finished the Digital filters experiments.

**Evening:**
- Completed the JOURNAL logs for 17.10 and 18.10.

**Problems encountered:**
- (None today) etc

**Root cause at the register level:**
-


# 2026-10-18

**Morning:**
- Implemented the filter switch, logger snapshot, finished the C implementation.

**Afternoon:**
- Tested the EMA in the loop and Unfiltered baseline.
- Made a stall exercise, peak-to-peak.

**Evening:**
- Finished the Digital filters project: baseline and in-loop. Redefined the plan of learning since the scope was too senior.

**Problems encountered:**
**Digital Filters / Motor Speed Loop - Seqlock logger: three versions of the snapshot functions:**
Version 1 had four bugs. `last_seen` actually held the seqlock start value, the discard branch did nothing, so a torn copy lost a data point, the private copy's `tick` was never set (the log printed 0), and the printf arguments put PID_output before setpoint, swapping the two columns. %d was also wrong for `int32_t`(long) and uint32_t. Version 2 contained an infinite loop: `seqlock_start` was sampled outside the do-while and printf sat inside it. If the ISR fired during the few-millisecond print, tick was start + 1 forever, so the loop never exited and the log froze. It also had no duplicate check at entry, so consecutive calls printed the same line.

*Root cause:*
The loop's one job is to produce one consistent copy, so each attempt needs its own start sample and its own single read afterwards. The print has no business inside the retry.

*Fix:*
The final version has an early return when `logger_primed && logger.tick == last_seen`. The loop samples `seqlock_start`, runs the barrier, copies the five fields, runs the barrier, reads `tick_after_copy` once, and repeats while the two differ. After the loop it set `last_seen` and does `printf("%ld,%ld,%ld,%ld,%lu\n", ...)`. A `logger_primed` flag, like primed in the EMA, handles the first call. The plain retry cannot spin more than once or twice because the ISR fires every 15 ms and the copy takes microseconds.

**Blocking UART logger: the 0U bug and the line budget:**
In `usart_write_string` the loop condition `(len >= 0U && i < len) || (len < 0U && string[i] != '\0')` could never work in null-terminator mode.

*Root cause:*
0U is unsigned, so len converts to unsigned before the comparison. `-1` becomes `0xFFFFFFFF` (not `0xFFFF`), `len >= 0U` is always true and `len < 0U` is always false. The terminator was never consulted, and the loop would walk through memory until something faulted. In was latent because I only ever pass positive lengths.

*Fix:* 
I removed the `U` suffixes. I also checked the framing question. The function expands `\n` to `\r\n`, so a binary payload byte of 0x0A would insert a 0x0D and turn a 16-byte frame into 17, desyncing the PC. That settles it: ASCII lines, which a plain script can plot and I can read by eye. Format strings end in `\n` only, because `\r\n` would send `\r\r\n`.

**Log fields: units, float truncation, what the PC divides:**
The Logger_t fields were int32_t, but the ISR assigned RPM floats to them.
C truncates toward zero, so 64.58 RPM was logged as 64 and the resolution this project is meant to measure was thrown away. `%f` was the other temptation.

*Root cause:* Float-to-int conversion truncates. Printing floats on newlib-nano needs `-u _printf_float` and costs about 5-12 KB of flash (order of magnitude). `%f` promotes to double, which the single-precision Cortex-M4F FPU runs in software.

*Fix:*
I log integers with a stated scale:
- raw = delta (counts per tick);
- filtered = acc (count * EMA_SCALE);
- setpoint is while-number RPM, cast explicitly.
- PID_output is the TIM4 compare value (out of TIM4_ARR + 1 = 640), which is what the hardware sees. It is written inside the same ISR, so the seqlock coverts it. It is the magnitude only, so the sign is lost in reverse.
- tick is uint32_t, since signed overflow is undefined.

In the baseline build `filtered = delta * EMA_SCALE`, so the PC's single `/EMA_SCALE` works in every build. Q16.16 for the setpoint was rejected: it is a representation for doing fixed-point arithmetic, and the PID runs in float.

**Build-time filter switch:**
I was not sure whether to use the `#if` pattern from my UART mode block or a runtime flag. My first `#if` also had braces on the preprocessor line, which are C code, not preprocessor syntax. Modes 2 and 3 were empty `#elif` branches, so selecting them compiled without complaint while `speed` never updated and the PID chased a stale number.

*Root cause:*
A runtime mode shared between the ISR and main needs `volatile`, a single read at the top of the tick, and an EMA re-prime on every change. The experiments are one run per configuration, so a reflash is cheap. In `#if`, an identifier that isn't a macro evaluates to 0, so enum constants would silently picj one branch and #error woudl never fire. Mine were #define's, so it worked.

*Fix:*
I used `#define` constants (`UNFILTERED_BASELINE 0U`, `EMA_IN_LOOP_FILTER_MODE 1U`, `MEDIAN_EMA_IN_LOOP_FILTER_MODE 2U`, `EMA_OUTSIDE_LOOP_FILTER_MODE 3U`) and `#define FILTER_MODE`. A single #if selects both `speed` and the logger `filtered`, so the choice appears once, and a final `#else #error` stops the build on unknown values.
EMA_Update runs in every build, so ISR timing is identical across configurations. The baseline silences the unused acc with `(void)acc`. I decided on two separate modes rather than one: the baseline logs `delta * EMA_SCALE`, while EMA-outside-loop would control on raw but log acc. Modes 2 and 3 still need a build stop, not an empty branch.

**Self-describing log header and the PC script:**
A log of bare integers doesn't say which build produced it or what scale to use. My first header printf had no '\n', the mode was typed by hand (mode=0), and the format specifiers didn't match the types. I am not also comportable with Python yet.

*Root cause:* 
The plot script cannpt see my C macros. A hand-typed mode would repeat exactly the mistake the header exists to catch. `EMA_SCALE` is an int (`%d`), whiel `COUNTS_PER_REV`, `CONTROL_TICK_MS`, `FILTER_MODE` and `TIM4_ARR + 1` are unsigned (`%u`). The float tick macro cannot go through nano printf.

*Fix:*
One line printed during init, after `usart2_init()` and before `TIM2_Init()` prints all 5 values. It goes before the timer starts because the blocking print takes several ticks, and the first data line would then show a false gap against `last_seen = 0`. A line starting with `#` can never be a data line, so the script skips it. `ccr_full=640` lets the script convert PID_output to duty. The terminal logger must start before the board is reset, or the file misses the header. For analysis I used a working Python script (standard library only): it drops tick 0 (the fake pre-interrupt line), reports tick gaps, and gives mean/std of raw and `filt/scale` plus the PID min, max, p-p and std.

**Stale firmware after flashing:**
The capture I took as the baseline still showed the EMA tail in the filtered column (2456, 2464 etc). In the baseline build that column can only hold multipliers of 32. The PID_output sawtooth also matched the previous run.

*Root cause:*
The source was right. `make flash` compiled every source in one gcc command with no intermediate `.o` files, so nothing could be stale, and a deliberate `#warning` proved the baseline branch was built. 
The old image was still running on the chip. The tick counter started at 153 in that capture, which showed the board had just reset into the old firmware. I did not pin down exactly why the flash step didn't take effect; the leading hypothesis is that the image was written without a reset/run.

*Fix:* I powered the board off and on, and the next capture's filtered column held only 2432, 2464 and 2496, all multipliers of 32. I removed the `#warning`.

**Steady-state numbers at 80 RPM and actuator ripple:**
My paper numbers mixed units. I computed the P-term jump as 80 - 76 = 4, which subtracts RPM from counts. I also wrote the PID_output prediction as "about 350", which was a guess.

*Root cause:*
At 80 RPM with 3840 counts/rev, 80/60 * 0.015 * 3840 = 76.8 counts per tick, so raw can only be 76 or 77, as a repeating pattern of one 76 and four 77s (period 5 ticks = 75 ms = 13.3 Hz). Filtered centeres at 76.8 * 32 = 2457.6. The correct output estimate is 0.5 * 640 = 320, and the log sits near 342, about 0.53 duty, so the effective plant gain is about 150 RPM, not 160. One count is 60/(3840 * 0.015) = 1.0417 RPM, and Kp * 1.0417 * 640 = 20 compare counts per count of speed change.

*Fix:*
Measured jump on a 76 tick:
- Baseline: output goes 339 -> 358 (+19), then back to 342 (-16). That is the 20 predicted minus about 1 from the integrator.
- In-loop EMA: +9 or +10, because the first-tick response to a 1-count step is alpha = 0.5.

The slow slide of about -1 per tick is the integral term: a 77-count tick is 80.21 RPM, so the error is -0.21 and the integrator moves -1. The 76 tick has error +0.83, which gives +4, and the cycle nets to zero. Steady-state PID_output peak to peak was 23 (baseline) against 18 (in-loop), a ratio of about 1.28, not 2.

**Noise prediction: white-noise formula versus a deterministic 5-tick pattern:**
- My prediction for the in-loop/baseline std ration was 0.37, which is only the gain at 26.7 Hz, and the first analysis run coundn't test it at all.

*Root cause:*
The 1/sqrt(N) figure of 0.58 (N = 2/alpha - 1 = 3, matching the exact EMA variance alpha/(2-alpha)) assumes white noise. Mine is a deterministic impulse train with period 5, so its power sits only at 13.3 Hz and 26.7 Hz. The analog gainst with fc = 10.6 Hz are 0.62 and 0.37. Combine by power: 0.51, not an average of gains. 
The first capture also included the spin-up from rest, so it gave a raw std of 5.4, a mean of 76.17 and a PID max of 640 (saturated), which swamps the steady-state pattern (std about 0.4). The baseline's raw and filt matched exactly, which was a good sanity check.

*Fix:*
Skip the start-up ticks in the script (for example rows[200:]) before computing std. The corrected prediction is about 0.5, with a caveat that the analog formula differs a little from a 66.7 Hz sampled EMA.

**Using the spin-up as the step response:**
I first compared a filtered peak with a raw peak and got 7.5% for the in-loop overshoot. I treated rise time as settling time.

*Root cause:*
The speed that matters is raw, so the in-loop peak is raw 84 counts: (84 - 76.8)/76.8 = 9.4%%. The 82.56 peak was already shaved by the filter. Settling time is the point after which the signal stays inside a band, not the first crossing. The +-2% band around 2457.6 (filt units) is about 2408-2507.

*Fix:*
Each capture starts from rest with the integrator at zero, so the first ~30 ticks are a free 0->80 RPM step for each build.
The in-loop run also dipped to 74 counts (about 3.5% below target) at ticks 23-26, which is why settling is so much longer than rise. The 27% prediction failed my own threshold (below 10%), so the paper estimate was too pessimistic.

**Conclusion:**
- **Bought:** steady-state PID_output peak-to-peak 23->18 compare counts (about 3.6% -> 2.8% duty), and the first-tick jump halved.
- **Cost:** one tick of rise time, settling 285 -> about 400 ms, overshoot from rest about 4% -> 9%.
- **Pick:** no filter. Revisit if Kd is enabled, since a filter on the D term only adds lag to that term and not to P and I.

**Root cause at the register level:**
-

# 2026-10-17

**Morning:**
- Designed the filter lab on the motor speed loop. The implementation is next.

**Afternoon:**
- Started implementing: wrote EMA updater and the ISR tick write sequence.

**Evening:**
- Continued implementation: the ISR lines, start of the filter switch.

**Problems encountered:**
**Digital Filters / Motor Speed Loop - Project goal and test plan:**
I had the theory (EMA, moving average, cutoff, noise reduction) but no measured question to attach it to. A standalone "filter library" would have been finished without proving anything.

*Root cause:*
Theory alone can't say whether filter helps. That depends on what the noise damages and how much delay the consumer tolerates. In this project the consumer was the PI speed loop I had already turned.

*Fix:*
The project became a filter lap on the motor loop. It had a fixed-point EMA with alpha = 2^-k and extra fractional bits, an optional 3-sample median, and a USART log of raw, filtered, setpoint and PID output every 15 ms tick. The filter configuration was chosen at build time. The planned experiments were lag (63% time against the tau_f prediction), noise (std against the 1/sqrt(N) claim), the fixed-point stall, the closed-loop step response, and D-term chatter. Kd = 0, so the D-term experiment was dropped: filtering a term multiplied by zero changes nothing. Definition of done: three configurations logged, measured lag and noise roughly matching theory, a written conclusion that includes whether "no filter" won, and no race between the ISR and the reader.

**Digital Filters / Motor Speed Loop - Choosing alpha: cutoff, tau_f and loop bandwidth:**
I was not sure what "target cutoff" meant.

*Root cause:*
A low-pass has no wall. |H(f)| = 1/sqrt(1 + (f/fc)^2), so at fc the amplitude is down to 70.7% (-3 dB) with 45° of lag. The cutoff is a design choice, placed between the signal (closed-loop bandwidth about 4 Hz, from ωn = approx. 24 rad/s) and the noise, which is spread up to Nyquist (about 33 Hz). A power-of-two alpha means I get the nearest achievable cutoff, not the target.

*Fix*
From alpha = dt/(tau_f + dt) and `fc = 1/(2pi*tau_f)`:
- alpha = 2^-1 gives tau_f = 15 ms and fc = approx. 10.6 Hz;
- alpha = 2^-2 gives tau_f = 45 ms and fc = approx. 3.5 Hz.

My 10 Hz target lands almost exactly on 2^-1. The 2^-2 option has a cutoff below the 4 Hz loop bandwidth, so it sits inside the band the loop needs. Both fit the check tau_f = (1 - alpha)/alpha samples * dt.

**Phase-lag budget and overshoot prediction:**
I got several steps wrong:

- I applied PM = 100 * ζ unsaturated and got an 88 degrees starting margin.
- I wrote "2.4x smaller phase margin" when the quantity is 2.4x more lag.
- I called 20 degrees of lag "almost saturates a second-order loop".
- I kept ζ = 0. as the baseline, which gave 4.6% overshoot.

*Root cause:*
Lag subtracts from margin; it saturates nothing. The 100 * ζ rule only holds below roughly ζ 0.6-0.7, and the exact relation for ζ = 0.88 gives about 70 degrees of margin. Lag at 4 Hz is atan(f/fc), or 20.7 degrees for fc 10.6 Hz and 48.8 degrees for fc 3.5 Hz. Converted to time, 20.7 degrees / (360 * 4 Hz) = approx. 14 ms, which is about one sample, matching tau_f. Zero-order-hold deltay adds half a sample, 10.8 degrees at 4 Hz.

*Fix:*
The budget was 70 degrees - 31.5 degrees = 38.5 degrees for 2^-1 and 70 degrees - 59.6 degrees = 10.4 degrees for 2^-2.
That gives ζ = 0.385 and 0.104, and overshoot of about 27% and 72%. 
For the true ζ = 0.88 the baseline overshoot is about 0.3% . I wrote hypotheses with thresholds: 2^-2 puts the loop in a ringing regime, and 2^-1 should raise overshoot to about 27%.

**Fixed-point EMA: scaling, headroom, signed shifts:**
I needed to know how many bits the accumulator needs, and x << 4 on a negative signed value is undefined behavior in C.

*Root cause:*
The update `acc += (x << FRAC) - (acc >> K)` settles when `acc >> K = x << FRAC`, so steady state is `acc = x << (K + FRAC)`.
The shift hides a gain of 2^K, and the accumulator carries K + FRAC extra bits, not just FRAC. With x of about 155 counts (8 bits) and 6 extra bits, acc is 14 bits. Even a full int6 delta gives 15 + 6 = 21 bits, which fits int32_t.

*Fix:*
I wrote `acc += x * (1 << EMA_FRAC) - (acc >> EMA_K)` and seeded with `x * (1 << EMA_SHIFT)` on the first call (the primed flag). Multiplication is well-defined for negatives and the compiler still emits a shift. I replaced the hard-coded `EMA_SHIFT 5` with `#define EMA_SHIFT (EMA_K + EMA_FRAC)` and added `EMA_SCALE (1 << EMA_SHIFT)`, so a change to K can't silently desync the plots. I also corrected a contradictory comment: the fractional bits cost range and buy resolution, they do not prevent overflow.

**Rounding and the stall band:**
`EMA_Update` first returned `(acc + (1 << (SHIFT - 1))) >> SHIFT`, a rounded integer. A value drifting around 64.5 would flip between 64 and 65 and chatter like the raw signal, so the rounding reintroduced quantization after the filter. Separately, I expected the stall experiment to freeze the output when the fractional bits were dropped.

*Root cause:*
Rounding to whole counts is a new quantizer after the filter. The stall belongs to the plain form `y += (x - y) >> K` on an unscaled integer.
With K = 2, x = 11 and y = 10 gives `1 >> 2 = 0`, so it stalls below x. Going down, `(-1) >> 2 = -1` (an arithmetic shift of all ones), so it arrives exactly. 
In my scaled form the stall is tiny: at acc = 2465, >> 1 gives 1232 and the update adds 0. At 2466 it adds -1. The filter parks 1 unit above 2464, which is 1/32 of a count (about 0.03 RPM). Its width is 2^EMA_K values; I had wrongly claimed 31 by using the total shift.

*Fix:*
`EMA_Update` now returns the unrounded acc, and the ISR divides by `EMA_SCALE` inside a float expression so the fraction survives. Integer acc/32 would have been a quantizer too. Any scaled output needs its scale documented in the header (EMA_SCALE).

**Sharing data between tick ISR and logger:**
The logger reads four value (raw, filtered, setpoint, output) that must all belong to the same tick, but TIM2's ISR can fire in the middle of the copy. I initially proposed a flag, assigned the writer and reader roles backwards, and mixed up DMB and compiler barrier.

*Root cause:*
An aligned 32-bit load is a single LDR and can't be split, while a 64-bit read is two accesses an ISR can slip between. A struct gives the group an identity but not an atomic copy: the logger could read raw and filtered from tick N, then setpoint and output from N + 1, producing a struct that never existed. The writer is the tick ISR (including EMA_Update) and the reader is the logger in the main loop.

*Fix:*
I used a `volatile` global shared object. A DMB is a CPU instruction, needed when another bus master such as DMA touches the memory. What I need here is a compiler barrier, `__asm__ volatile("":::"memory")`, wrapped in an always-inline function. I use two, one before and one after the copy. Because the shared struct is already volatile, the barriers are cheap insurance, not what holds the design up. The copy is four explicit member reads into a non-volatile private struct, because struct assignment from a volatile object has implementation-defined access order. The retry-flag design worked, but a tick counter does the same job better.

**Root cause at the register level:**
-

# 2026-10-16

**Morning:**
- Finished learning theory of the PID and related (actuators, torque, motors, AC/DC etc).

**Evening:**
- Learned the theory about Digital filters (EMA, moving average).

**Problems encountered:**
- (None today) etc

**Root cause at the register level:**
-

# 2026-10-15

**Morning:**
- Wrote a Linkedin post about the PID Closed-loop speed controller.
- Halfway into writing the README.md for the PID Closed-loop speed controller.

**Evening:**
- Finished the README.md (it was hard and miserable).

**Problems encountered:**
- (None today) etc

**Root cause at the register level:**
-

# 2026-10-14

**Morning:**
- Completed the JOURNAL logs for 04.10, 05.10, 06.10, 07.10 and 08.10.

**Evening:**
- Completed the JOURNAL logs for 09.10, 10.10, 11.10, 12.10, 13.10.

**Problems encountered:**
- (None today) etc

**Root cause at the register level:**
-

# 2026-10-13

**Morning:**
- Tested P-only and PI tests, adjusted them. Debugged and fixed mistakes.
- Made the windup test. Made the disturbance test.
- Finished the Stage 3: the closed-loop on the real motor. The PID week is finished.

**Evening:**

**Problems encountered:**
**Motor Speed Control - Stage 3: Windup, Load Disturbance and Final verification:**
I had to show the close loop survives saturation and a real load on the real motor. I first clained the integral "stays near 0" while `u` is pinned, which is only true when starting from rest. The startup ramp was also slower than a first-order model predicts.

*Root cause:* the guard blocks integration only when the output pinned and the error pushes the same way, so the integral stays frozen at the value it held when saturation began (about 1.1 here). Pinned at 1.0 with a negative error, it can unwind. For the slow ramp, the first three ticks read 3.1, 10.4, and 16.7 RPM, against a predicted 8, 24 and 39. My hypothesis was that the XL4015's 1 A limit clamps the start-up current (the motor stalls at about 2.8 A). The red CC LED blinked at the moment of the step.

*All the tests passed.*

*Windup (target 200, then back to 80):* u left 1.0 immediately. Speed fell from about 134, bottomed at 66.7 RPM around samples 9-10 (a 13 RPM undershoot from the motor braking down from 156 and lagging, not windup), was within 2 RPM at sample 15 (0.23 s) and settled by sample 17. Without the guard, a 44 RPM error adds about 0.66 per tick to the integral, and the Stage 0 simulation took 55 ticks to unwind.

*Disturbance (finger on the wheel rim, target 80):* unloaded 80.2 RPM, u = 0.512, integral = 1.034. Under load 79.2 RPM, u = 0.697, integral = 1.356. After release 79.2, u = 0.547, integral = 1.056. The extra 0.18 duty is the integral (0.5 * 0.32 = 0.16) plus a small P share. Load onset recovered to 80 in 10 ticks (0.15 s) with a 3.3 RPM overshoot, and release jumped to 100 RPM, was back at 80 by sample 4, dipped to 75, and settled by sample 12.

**Verification:**
The step to 80 RPM settles with no steady-state error, the guard works, and the loop recovers from a load. The loop state is ISR-owned, with GDB the only other writer of `target`, and the motor is off at boot.
Deferred as TODOs: Kd and the setpoint-kick test on the real motor, a no-guard comparison on the real motor, and encoder-loss or stall detection (if the encoder cable falls off, the load reads 0 RPM and drives u to 1.0).

**Root cause at the register level:**
-

# 2026-10-12

**Morning:**
- Finished the breadboard circuit.
- Tested the breadboard circuit.
- Ran and tested the open loop plant.
- Started doing characterization.

**Evening:**
- Finished the Stage 2.
- Derived the Stage 3: the closed-loop on the real motor.

**Problems encountered:**
**Motor Speed Control - Stage 2: The Half-Seated Wheel and Plant Characterization:**
At u = 1.0 the encoder read about 37.5 RPM against the datasheet's 160. At 25 kHz, u = 0.2 gave 6.25 RPM and 0.12 A, while at 2 kHz it gave 25 RPM and 0.03 A, which looked like a PWM-frequency effect.

*Root cause:* the wheel was not fully pushed onto the shaft. It rubbed against the gearbox housing and cost a factor of four in speed, and it also faked the frequency dependence. 
A ten-turn counter test (65 535 - 28 368 + 3 475 = 40 642 against 38 400 expected) kept `COUNTS_PER_REV = 3840` standing. With the wheel removed the speed that was 148.96 RPM at u = 1.0, and with it reseated it read 150 and then 158.33.

*Fix:* reseat the wheel and repeat the table at 25 kHz. 
Speed vs duty: u = 0.1 -> 9.4 RPM, 0.2 -> 26.0, 0.3 -> 41.7, 0.4 -> 58.3, 0.5 -> 75.0, 0.6 -> 91.7, 0.7 -> 109.4, 0.8 -> 122.9, 0.9 -> 138.5, 1.0 -> 156.25 RPM, with current rising from 0.02 A to about 0.20 A.
The line fit gives K = approx. 160-163 RPM per unit duty with an intercept near u = 0.045.
The deadband is about 0.05 (the motor starts at 0.06 and not at 0.04).
PWM frequency does not change the plant (42.7 RPM at u = 0.3 at both 2 kHz and 25 kHz), so I kept 25 kHz, which is silent (ARR + 1 = 640 steps at a 16 MHz timer clock). For τ I captured a 100-sample float log (400 bytes, 1.5 s). The ISR takes each sample after `speed` is computed and before the PID and duty write, so sample k reflects the duty from tick k-1. The final speed was about 67 RPM, flickering between 66.7 and 67.7 (one count). The 63.2% level of about 42.5 RPM is crossed near sample 9, which gives about 130 ms, and 95% at sample 28 gives about 140 ms, so τ = approx. 135 ms and dt/τ = approx. 0.11.

**Motor Speed Control - Stage 3: Choosing Gains and the Step response:**
Choosing starting gains for a real plant with measured K, τ and deadband. 

*Root cause:* the first reading was an artifact of halting in GDB.
The motor keeps spinning while the core is halted and TIM1 keeps counting, so the first `delta` after a resume covers the whole halt. That is why the first sample of each log is garbage (values like 12826 etc), and that tick also drives the PID output to 0 for one tick, so the next two samples can dip. For Ki, a too-large value shows up in the log as overshoot above the setpoint and a slow swing with many ticks per cycle, while fast jitter points to Kp.

*Fix:* I chose Kp = 0.03, Ki = 0.5, Kd = 0. The ringing factor is `1 - (dt/τ)*(1 + K * Kp)`. With Kp = 0.1 and τ = 135 ms that is about -0.89, close to sustained ringing, and with Kp = 0.03 it is about +0.36 (`K*Kp = 4.8`). Kd stays 0 because the 1-count flicker (1.04 RPM) is the noise floor.
Results at target 80 with the wheel in the air:

- P-only: predicted 384/5.8 = 66.2 RPM (65.2 when the deadband line is included), measured about 65.1, about 15 RPM short, with no overshoot or ringing.
- PI-step: peak 84.4 RPM (4.4 RPM, 5.5% overshoot), within 2 RPM from sample 22, settled in about 0.33 s, steady 80.2 RPM (within one count). Settled `u = 0.5765` and integral = 1.1156, so the real plant needs about 7% more duty than the speed line predicted (0.536).

**Root cause at the register level:**
-

# 2026-10-11

**Morning:**
- Implemented the `motor_carrier_init` function and tested it on the hardware.

**Evening:**
- Implemented the `motor_carrier_duty_direction` function.
- Brought up the supply, tested it with the adapter 12V.
- Almost finished the breadboard setup.

**Problems encountered:**
**Motor Speed Control - Stage 2: TIM4 PWM Init and the Signed-Duty Function:**
Several register and logic bugs came up.

1. For forced update that loads the preload registers, I used EGR bit 3 (CC3G, a capture/compare event) when the update event is bit 0 (UG).
2. I used `|=` on EGR, which is write-only.
3. `motor_carrier_init()` was never called in `main()`.
4. After that, the sighed-duty function was correct, but nothing called it, so after reset STBY was high, IN1 and IN2 were high and CCR was 0, and the motor sat in short brake. 
5. My clamp `if (u > 1.0) u = 1.0; else if (u < 0) u = 0;` would have killed every negative value, so reverse could never reach the function.
6. I WROTE `1.0` and `-1` double literals in float code.

*Root cause:*
OC3PE means CCR3 is copied into the active register only on an update event, so a forced update is needed. ARR resets to 0xFFFF on the 16-bit TIM4, so doing the forced update before the ARR write wouldn't break anything, only leave the wrong period, but ARR first is the right habit.
On the single-precision FPU, mixing double literals pulls software double-precision routines into the ISR.
Two separate GPIO writes can also create a transient IN1/IN2 combination I never chose.

*Fix:* write ARR and CCR3 first, force the update with `TIM4->EGR = (1 << 0)`, then CEN last. ARPE and CNT are set explicitly, for the same bootloader-handoff reason as on the other timers, and `CCER` has CC3E (bit 8) set with CCP3 (bit 9) and CC3NP (bit 11) cleared. 
TIM4 needs no main output enable. The pins are set via BSRR before MODER switches them to output, so the driver never sees a glitch. One BSRR write sets both direction pins: IN1 = L and IN2 = H is `(1 << 28) | (1 << 13)`, IN1 = H and IN2 = L is `(1 << 29) | (1 << 12)`, and brake (both H) is `0x3 << 12`, with PB14 untouched in all three.
The function takes a signed float, clamps a local copy to [-1, +1] with `1.0f`/`-1.0f`, splits sign from magnitude, and sets `CCR[2] = (ARR + 1) * fabsf(v) + 0.5f` (the +0.5 gives rounding, since float-to-int truncates). 
At 2 kHz, v = 0.2 gives 1600, v = -0.5 gives 4000, and v = 1.7 clamps to 8000 (unclamped it would be 13 600). The ISR calls it every tick after `u` is computed, and `open_loop_duty` is `volatile` and skips `PID_Update` when it is nonzero.
The motor-unpowered check passed: PB8 read 0.2 mV at CCR 0, 826.7 mV at 2000, 1.655 V at 4000 and 3.307 V at 8000, `TIM4->CNT` changed between samples, and `GPIOB->ODR` had bits 12 and 13 set and bit 14 clear.

**Motor Speed Control - Stage 2: Supply Bring-Up and First Spin:**
Some basics were unclear to me at first. 
I was not sure what "mains" was or whether the XL4015's terminals were safe, and a -5.995 V reading only meant the probes were swapped
My first capacitor layout put the 470 microF cap on the supply rails before the wires to the driver. The first spin read - 24.958 RPM.

*Root cause:* the wall outlet is 230 V AC, and the 12 V DC side is safe to touch. A capacitor placed before the supply wires leaves their resistance and inductance between the capacitor and the driver, which defeats its purpose. The negative speed just meant the motor wires were the wrong way round for my forward convention.

*Fix:* the XL4015 was set to 6.0 V (5.995 V on the multimeter) with nothing connected. The limit started near 5 A, so I turned it down counter-clockwise, briefly shorted the output, and trimmed it to 0.98 A.
The limit is a ceiling, not a measure of draw, and the motor draws about 170 mA free-running. The layout became rails, then wires, then the 470 microF capacitor (stripe on GND, legs trimmed to about 8-10 mm), then the driver.
Logic and motor returns use separate GND pins. Driver VCC comes from the Black Pill 3.3 V (a different pin from VM), and continuity was checked through the breadboard rows before power. 
The first spin was wheel in the air at u = 0.2, with reverse always going through duty 0 first, since a hard reversal draws a current spike that trips the 1 A limit. Swapping the motor wires gave +25.0 RPM.

**Root cause at the register level:**
-

# 2026-10-10

**Morning:**
- Soldered the wires and the TB6612 Dual Motor Driver Carrier.
- Started deriving and designing the Stage 2: PWM and the Motor Driver Carrier.

**Evening:**
- Finished deriving the init and the signed-duty function for the Stage 2.

**Problems encountered:**
**Motor Speed Control - Stage 2: Driver Truth Table, PWM Frequency and Pin Choices:**
Four of my answers needed correction.
1. The truth-table mapping was incomplete, and I had treated forward = counter-clockwise as fixed by the driver.
2. I wrote that at duty 0 the driver should be in standby. 
3. The PWM-frequency reasoning was partly backwards.
4. I wrote that STBY high holds the driver off until everything is configured, which is also backwards.

*Root cause:* on the TB6612FNG, IN1 = L with IN2 = H gives CCW and IN1 = H with IN2 = L gives CW with PWM high, but which physical direction that is depends on which motor wire goes to OUT1 and which to OUT2. Brake is IN1 = H with IN2 = H. Stop (coast) is L, L with PWM H. Standby switches the outputs off completely and the motor coasts, so it isn't "duty 0". STBY = H enables the driver, so holding it off needs STBY low until the end.
The frequency point: a higher PWM frequency makes the current smoother, which is good, and the costs are switching loss and edge quality (the TB6612FNG is fine up to 100 kHz). The real problem at 2 kHz is that it's audible.

*Fix:* duty 0 means short brake (IN1 = IN2 = H), chosen because short brake is also what the driver does inside every PWM cycle with PWM low, so between 0 and 100% the motor alternates driver and brake and speed rises roughly in proportion to duty. The frequency is a macro with `ARR = timer_clock / pwm_freq - 1`. At 2 kHz ARR = 7999 gives 8000 steps of 0.0125%, and at 20 kHz ARR = 799 gives 800 steps of 0.125% (about 0.2 RPM per step at 160 RPM, finer than the 1.04 RPM encoder count). I started at 2kHz to hear the whine. 
Pins: PWM on PB8 (TIM4_CH3), IN1 = PB12, IN2 = PB13, STBY = PB14, avoiding the encoder pins, SWD/JTAG, PB2 (BOOT1), PA0 (KEY button), PC13 (LED) and PA11/PA12 (USB). 
The datasheet screenshot showed 200 kOhms internal pull-downs on STBY, IN and PWM, so the driver sits in standby after reset, and the init order is IN1, IN2, PWM at 0, then STBY last. 
In PWM mode 1 the output is high while CNT < CCR, so CCR = 0 gives 0% and CCR = ARR + 1 gives 100% (a compare value about ARR holds the pin high).

**Root cause at the register level:**
-

# 2026-10-09

**Morning:**
- Tested the the encoder's wires, measured their voltages.
- Derived the TIM1 init function, started the implementation.

**Evening:**
- Implemented the TIM1 init.
- Changed the software plant to the motor RPM.
- Finished the Stage 1: measured the speed from an encoder.

**Problems encountered:**
**Motor Speed Control - Stage 1: Speed from counts and the counts-per-revolution measurement:**
The first ISR never updated `prev_count`, so `delta` was the total count since start-up, not the count per tick. 
The subtraction itself was also wrong. Two `uint16_t` operands are promoted to `int` before subtracting, so 16-bit wraparound doesn't happen unless the whole subtraction is cast, and I had only cast `TIM1->CNT`. 

*Root cause:* the integer promotion rules, plus a missing store of the previous reading. Converting a wider unsigned value to `int16_t` is implementation-defined in the standard, though GCC does it modulo 2^16 as expected.

*Fix:* read `TIM1->CNT` once into `current_cnt`, compute `delta = (int16_t)(uint16_t)(current_cnt - prev_count)`, then store `prev_count = current_cnt`. `prev_count` is initialized at the end of the TIM1 init, just before the control timer starts, so `TIM1_Init()` runs before `TIM2_Init()`. Speed is `(float)delta / (COUNTS_PER_REV * CONTROL_TICK_S) * 60`. For counts per revolution, one hand turn gave 3985 and about ten turns gave 38 891 (a slight overshoot from my side). 
That agrees with 3840, which is 32 counts per motor revolution in 4x mode times the 120:1 gearbox, so neither of the two listing-based guesses was right. I put `COUNTS_PER_REV = 3840` in a named macro with a comment on where the number came from. That gives 60/(3840 * 0.015) = 1.04 RPM per count at the 15 ms tick, about 77 counts per tick at 80 RPM and about 154 at 160 RPM, so `int16_t` has roughtly 100x margin. The hand test read exactly 0 at rest (twice), and the sign flipped with direction. 
Counter-clockwise was noted as positive, with the viewing end still to be written down.


**Root cause at the register level:**
-

# 2026-10-08

**Morning:**
- Made the disturbance test and setpoint kick test. Stage 0 is done. Next is real motor integration.
- Wrote a Linkedin post about CRC-16 Python fault injector test for 17-bit burst.

**Evening:**
- Continued designing the project's Stage 1: started learning what is it a motor and how to use it.

**Problems encountered:**
**Motor Speed Control - Stage 1: Encoder Timer, Pins and TIM1 Configuration:**
I first picked PB8/PB9, but encoder mode only works on CH1/CH2 (TI1/TI2), and those pins are TIM4_CH3/CH4, so they cannot carry an encoder.
The TIM1 init had two bugs:
1. SMS = 001 and called it encoder mode 3, but 001 is mode 1 and mode 3 is 011. 
2. CCER masks `~(0x3 << 1)` and `~(0x3 << 5)` cleared CC1P together with the adjacent CC1NE bit and missed CC1NP (bit 3) and CC2NP (bit 7). That only worked because the reset value is 0.

*Root cause:* the polarity bits aren't contiguous (CC1P = 1, CC1NP = 3, CC2P = 5, CC2NP = 7), so a two-bit mask doesn't cover them.

*Fix:* TIM1 on PA8 (CH1) and PA9 (CH2), AF1, both 5 V tolerant per the datasheet. 
PUPDR = no pull. Config: `RCC_AHB1ENR` bit 0 (GPIOA) and `RCC_APB2ENR` bit 0 (TIM1EN); MODER = 10 and AFRH set to AF1 for both pins; SMCR.SMS = 011; CCMR1.CC1S = CC2S = 01; ARR = 0xFFFF; PSC = 0, CNT = 0; polarity masks `~((1 << 3) | (1 << 1))` amd `~((1 << 7) | (1 << 5))`; CEN last. CC1E/CC2E are not needed in encoder mode.
Before connecting anything I tested the wires with the multimeter: encoder supply from the Black Pill 5 V and GND, with A and B reading about 2.5 V while turning (the average of a square wave) and 4.8 V or about 8 mV at rest.

**Root cause at the register level:**
-

# 2026-10-07

**Morning:**
- Tested P-only run, PI runs, windup test.

**Evening:**

**Problems encountered:**
**Motor Speed Control - Stage 0: P-only offset and KI:**
With Kp = 0.1, Ki = Kd = 0, target 80, the loop settled near 75 RPM and not 80. My first estimate of how long Ki would take to remove the offset was off as well.

*Root cause:* at steady state `K*u = speed` and `u = Kp*(target - speed)`, so `speed = K*Kp*target/(1 + K*Kp) = 16*80/17 = 75.29 RPM` at u = approx. 0.47 P needs a leftover error of about 4.7 RPM to keep producing the duty that holds the speed, which is the steady-state error of P alone. The tick table showed why the start looks the way it does: P asks for more than 100% duty for the first six ticks, so `u` is clamped at 1.0, then drops to about 0.5 at tick 7. The small ripple afterwards is a per-tick factor of about -0.7 decaying. My Ki estimate assumed the error stays at 4.7 RPM while the integral accumulates, but the error stays at 4.7 RPM while the integral accumulates, but the error shrinks as the integral works, so the closed-loop time constant is closer to 2.5 s.

*Fix:* turn on Ki. A small Ki = approximatelly 0.043 reached 78.1 at tick 160 (2.4 s) and 79.86 at tick 580 (8.7), monotonic with no overshoot. Ki = 0.2 was faster, and Ki = 0.5 had 79.98 at tick 80 and exactly 80 by tick 240, with integral = u/Ki = 1.0 at steady state.
Ki = 2.0 settles in about 0.3s, but I kept 0.5, because the real motor adds encoder quantization, deadband and driver lag, and a gain that passes the simulation isn't automatically the one to keep. The from-rest start is also a weak test of the guard, because `u` is pinned at 1.0 for six ticks and the integral stays exactly 0 until tick 5.

**Motor Speed Control - Stage 0: Anti-Windup and LOad Disturbance, Measured:**
The conditional-integration guard (`pushingFurther`) had to be shown to do something, and the controller had to be shown to hold a setpoint under a plant change. A first comparison also mixed two things at once, because changing the target and the load together would confuse cause and effect.


*Root cause:* with the target at 200 (unreachable, since `K*u` maxes out at 160), the error stays positive and `u` stays pinned at 1.0. Without the guard the integral keeps growing, and after the target drops it takes many ticks to unwind. With the guard, the integral only grows when `u` isn't pushed further into a limit, and the check on both the saturation side and the error sign is what makes it correct.

*Fix:* run 1 had the guard on. At tick 100 speed was 159.995 with u = 1 and integral = 0. After `set var target = 80`, speed was 104.97 at tick 105 (u = 0) and 76.31 at tick 110 (u = 0.436), recovering in about 9 ticks.
Run 2 had the guard off and the integral reached about 84 by tick 100. It then fell by exactly 1.2 per tick (80 x 0.015), so the output stayed pinned and the motor stayed at about 160 RPM for roughly 55 ticks (0.8s). Speed was 141 at tick 160 and still 81.3 at tick 210, which is about 13x slower than with the guard. The load-change test held the target at 80 and changed only K from 160 to 120 in GDB. The settled `u` moved from 0.5 to 0.667 and the integral from 1.0 to 1.333, which is u/Ki. Speed returned to 79.99999 by tick 240. The extra duty came from the integral, where P-only would have left a permanent offset, and the controller never sees K, only the error.

**Motor Speed Control - Stage 0: Derivative Sign and a Period-2 Limit Cycle:**
A derivative-kicj test (a small setpoint step, 80 to 82, with Kd = 0.002) produced large swings in speed. After I fixed the sign, a run with Kd = 0.0003 produced breakpoint values that had no explanation.

*Root cause:* with `error = target - measured`, delta error = -delta speed. Derivative on error needs +Kd, and derivative on measurement needs -Kd. The code computed the derivative on error but used -Kd, so D pushed with the motion instead of against it. 
The second issue was a period-2 oscillation. `u` alternated between 0 and 1 every tick, and speed alternated between 75.8 and 84.2 (average 80), with the integral frozen at 0.8796 because the guard was active every tick. All the breakpoints (tick 50, 60, 80, 100, 120, 160) were even ticks, which all read 75.79. The odd ticks read `u = 0` at speeds 81.8 and 83.0. Without D the per-tick factor is -0.7 and the swings decay. At Kd = 0.0003 the factor passes -1, so the swings grow until the clamp stops them.

*Fix:* I found the sign, and then dropped D entirely (KD 0.0f), because a first-order plant can't overshoot (Ki = 0.5 and 2.0 both reached 80 with no overshoot). A first test step of 40 RPM was also too large, since Kp * 40 = 4.0 clamps `u` at 1.0 and hides the kick.
A TODO was left to retest the kick and tune Kd on the real motor with encoder noise.

**Root cause at the register level:**
-

# 2026-10-06

**Morning:**
- Finished the Step 2: the stand-in plant.
- Derived the PID for the Step 3.

**Evening:**
- Implemented the PID in the project. Grasped what is all about, since my mind did not understand what I am doing.

**Problems encountered:**
**Motor Speed Control - Stage 0: PID:**
The first PID_Update had four bugs at once.

1. It was never called, so u stayed 0. 
2. The error was computed from the plant input (`K*u - measured_speed`) instead of `target - measured_speed`. 
3. The integral was updated unconditionally above the guard, which made the guard useless. It returned the unclamped value.
4. `#define CONTROL_TICK_S CONTROL_TICK_MS / 1000.0f` without parentheses expands `(measured - prev) / CONTROL_TICK_S` to `.../15U/1000.0f`, dividing by 15000 instead of 0.015.

*Root cause:* `u = target / K` is open loop. It uses the plant's gain, takes no measurement, and bypasses the PID, so it only hits 80 if the real K is exactly 160. Multiplying by 1000 goes the wrong way: an error of 10 RPM held for 1 s (about 67 ticks) must give an integral of 10 RPM * s, which needs dt in seconds. The macro bug is plain operator precedence.

*Fixes:* `u` is a duty fraction 0.0-1.0, `K = 160 RPM per unit duty` taken from the datasheet (full duty = approx. 6 V no-load), to be measured open-loop in Stage 2. 
dt is converted to seconds once, as ((float)CONTROL_TICK_MS/1000.0f). The PID state lives in a `PID_t` (Kp, Ki, Kd, integral, prevMeasured, outMin, outMax). The ISR order is clear flag, count, plant update using the previous `u`, then `u = PID_Update(&pid, speed)`, so the controller acts one tick late as a real one does.
`PID_Update` computes P, I (from the old integral), and D on the measurement, forms the unclamped output, runs the windup guard, then adds `error * CONTROL_TICK_S`. The clamp uses `outMin`/`outMax`. The fake motor line exists only in Stage 0, and PID_Update is the part that survives. With the real motor, `speed` comes from the encoder and `u` goes to the PWM register.

**Root cause at the register level:**
-


# 2026-10-05

**Morning:**
- Finished designing the Step 0 (Software Plant).
- Started implementing.

**Evening:**
- Finished implementing the Step 0: TIM2 init, SysTick priorities, TIM2_IRQHandler, 15ms counter.
- Continued implementing the project: started adding the stand-in plant.

**Motor Speed Control - Stage 0: Interrupt Priorities and the 67-Tick Proof:**
*Problems encountered:* I thought the SysTick by default is more urgent than other interrupts. But I did not assume that all priorities are 0 at reset and equal priorities never preempt. I then gave the two ISRs priorities that contradicted my own premise.
I believed the control tick matters more, yet gave SysTick the smaller (more urgent) number.
The first timing ISR was buggy: it freezes the counter at 67, so `elapsed_ms` is first written on tick 68 (68 * 15 = 1020 ms) and then overwritten on every later tick.

*Root cause:* A late control tick costs more than a late millisecond count, and a pending SysTick is help until TIM2 returns, so one is only lost if TIM2 runs longer than about 1 ms. 
My own estimate of the PID ISR was 150-300 cycles, about 19 microseconds at 16 MHz (under 2% of the SysTick period). So TIM2 gets the smaller priority number.
For the read, `SysTick_GetTick()` is a read-only accessor to a file-static `ms_passed`, and TIM2 only reads it. An aligned 32-bit load is a single instruction on the M4, so it returns the old or the new value, never a mix.

*Fix:* TIM2 priority 1 and SysTick priority 2. The F411 implements only the top 4 bits of the priority byte, so priority 1 is `0x1 << 4`. TIM2 is IRQ 28.
SysTick is a system exception with no NVIC slot, so its priority lives in `SCB->SHPR3` bits [31:28]. The init order is clock gate (`RCC->APB1ENR` bit 0), then PSC/ARR/CNT with ARPE cleared, then clear UIF before enabling UIE and the NVIC line, then CEN last. No forced update if needed because ARPE = 0 at reset, so an ARR write takes effect immediately. The ISR was fixed to increment unconditionally and snapshot once at `== 67`, with SYSTICK_start captured just before CEN, and the snapshot is taken in the ISR.
Measuring 67 ticks makes the +-1ms resolution only 0.1% where a single tick would be +-6.67%. A reading near 502 ms would have meant a 32 MHz timer clock.

**Motor Speed Control - Stage 0: FPU and Silent integer division:**
*Problems encountered:* after the plant line was added, a conditional breakpoint on `TIM2_counter == 1` never fired, and stepping landed in `WWDG_IRQHandler` at `b Infinite_Loop`. Once that was fixed, speed still never moved.

*Root cause:* two independent issues. 
1) The FPU was never actually enabled: `SCB->CPACR = 0xFU << 20U` plus DSB/ISB was correct, but the `SCB_RegDef_t` struct declared a single `uint32_t RESERVED2` for the gap its comment described as 0xE000ED40 to 0xE000ED88 and the write never reached the real register.
The first float instruction raised a UsageFault (NOCP), which escalated to HardFault because UsageFault is not enabled in SHCSR, and the default handler is `b Infinite_Loop`.
2) `CONTROL_TICK_MS / TIME_CONSTANT` with both operands `U` constants is 15U/150U, evaluated at compile time to integer 0.

*Fix:* `RESERVED2[18]`, which puts CPACR at 0xE00ED88, and explicit float casts ((float)CONTROL_TICK_MS / (float)TIME_CONSTANT).


**Problems encountered:**
- (None today) etc

**Root cause at the register level:**
-

# 2026-10-04

**Morning:**
- Learned the theory about PID controller.

**Afternoon:**
- Ordered all parts I needed for the Closed-loop motor speed controller: XL4015, DFRobot motor, TB6612FNG, 12 V adapter, DC socket.
- Started designing the Closed-loop motor speed controller, Stage 0 (software plant). For now I am totally lost.

**Evening:**
- Continued designing the project. Finally grasped the PID mechanics and reminded myself the PWM.

**Motor Speed Control - Project Scoping and Hardware Selection:**
*Problems encountered:* there was no motor at the start, only the PID theory. My first option was a hobby servo, but a servo already has its own position loop inside, so from the outside it is open loop and there is nothing left to tune. While picking replacement parts, several assumption turned out wrong.
TB6612FNG is 1 A continuous and 3 A peak, below the candidate motot's 2.8 A stall current. ONe supply module was called "CC/CV" but had only a voltage pot and no currect limit. The motor listing's "16 pulses per motor revolution" was ambiguous, and the two readings differ by 4x (1920 versus 7680 counts per output revolution).

*Root cause:* the loop needs an encoder for feedback. A driver rated below the motor's stall current means any firmware bug (wrong feedback sign, PWM stuck at 100%, a direction pin held wrong) can destroy hardware, so the supply's current limit is the real protection against firmware bugs.

*Fix*: I chose a DFRobot 6 V 120:1 gearmotor with a quadrature encoder (160 RPM no-load, 0.17 A no-load, 2.8 A stall) nd a Pololu TB6612FNG carrier. For power I used an XL4015 CC/CV step-down modile from a 12V 5 A adapter. 
A 30 RPM N20E motor was rejected as too slow, because friction and backlash would dominate at 15-20 RPM setpoints. Setpoints were planned at 50-70% of no-load speed (about 80-110 RPM) so the output doesn't saturate. The encoder needs 4.5-7.5 V, so it runs from the Black Pill's 5 V pin, and 5 V tolerance only holds for digital input or alternate-function mode with VDD present. The counts-per-revolution question was deferred to a hand measurement on the real motor.

**Motor Speed Control - Stage 0: Sizing the Control Tick and the Simulated Plant:**
*Problems encountered:* Stage 0 needed a fixed control tick and a software plant before the hardware arrived. My first reasoning about dt was circular. I re-derived dt from the new τ (dt - 50/10 = 5 ms) and concluded "proportions still stand", but dt is a timer reload fixed before the real τ is known. I also wanted to change the plants multiplier from 0.9 to 0.368 after comparing 0.9^10 = 0.3487 against e^(-1) = 0.368. The Stage 0 was reset into four small steps: the tick, a one-line plant, the PID, and a step test.

*Root cause:* forward Euler and the exact exponential are two models of the same plant, not a choice of constant. Euler leaves 0.9^10 = 0.3487 of the gap after one τ, against 0.368 for the exact solution. That is an effective τ of about 142 ms, a 5% error, negligible next to the uncertainty about the real motor. The simulation stays lag-like for dt/τ <= 1, rings for 1 < dt/τ < 2, and diverges above 2.

*Fix:* I used a placeholder τ = 150 ms and dt = 15 ms, but as named macros. The argument for dt is to bias toward the fast end of the plausible τ range. A slow tick adds loop delay and risks oscillation, while a fast tick only costs CPU time and encoder resolution (each count is worth more RPM). TIM2 is 32-bit, so the encoder could use TIM3/4/5 later. I computed the period as I did for SysTick: 15 ms = 16 000 * 15 - 1 = 239 999 at 16 MHz with PSC = 0. The timer clock equals the APB1 clock only when the PPRE1 prescaler is 1, so I cleared RCC->CFGR bits 12:10 and verified the assumption instead of trusting it. The plant line is `speed += (dt/τ) * (target - speed)`. The plant is driver + motor + wheel, the control output is PWM duty, the measured output is RPM from encoder counts, and the encoder is the sensor in the feedback path, not part of the plant.
In order to better my understanding, I used the cruise-control analogy: the setpoint is speed and the controller output is throttle (duty), and a hill changes the torque needed.

**Problems encountered:**
- (None today) etc

**Root cause at the register level:**
-

# 2026-10-03

**Morning:**
- Completed the JOURNAL logs for 28.09, 30.09, 01.10 and 02.10.
- Added the CRC-16 part to the bootloader README.md, removed the checksum entries.

**Afternoon:**
- Almost finished the theory of the CRC. The GF(2) and Rocksoft model are the last things to cover.

**Evening:**
- Learnt the GF(2) and Rocksoft model.

**Problems encountered:**
- (None today) etc

**Root cause at the register level:**
-

# 2026-10-02

**Morning:**
- Integrated the CRC-16 to the bootloader project: both C project as well as Python host script. 
- Built the breadboard circuit, tested it.
- Tested the updated bootloader. Manually corrupted the host-side Python script to text 3 failure routes.
- Debugged the program and the script. Now everything works as expected.

**Evening:**
- Wrote a Linkedin post about the 7-to-1 optimization in the previous project that was not possible since the pressure requires the t_fine of that measurement.

**CRC + Checksums - Scope Decisions: Skipping CRC-32 and Deferring Hardware CRC:**
*Decision point:* after CRC-16 was derived, built, and cross-validated two ways, the next plan items were CRC-32 and the F411's hardware CRC peripheral. Both were deliberately descoped for now.

*Reasoning:* CRC-32 at a wider register width is the same algorithm with a different polynomial - re-deriving the bitwise loop, table generation, and combine logic a second time by hand would be repetition, not new learning, once the mechanism is fully internalized from CRC-16. 
The hardware CRC peripheral was a separate, even more interesting case: RM0383 describes it as a fixed, non-configurable 32-bit engine (one polynomial, no init/xorout/reflect options), which makes it structurally unsuitable as a drop-in replacement for the CRC-16/X-25 protocol checksum already built - different width, different polynomial, no way to match it. Its actual intended use (verifying a flashed image's integrity independent of how the bytes arrived) has no real problem to solve yet at this point in the project, and the plan already schedules it for Week 46 alongside secure boot / signed firmware, where it will have an actual job to do. 
Standing it up now would be "enable a peripheral, write words, read a register" with no real purpose behind it.

**CRC + Checksums - End-to-End verification of All three failure modes:**
*Verified:* after fixing the escalation and sentinel bugs, each of the bootloader protocol's three defined failure conditions needed to be forced and observed on real hardware,
since none of them would occur naturally on a working setup.
1. CRC mismatch was forced by permanently corrupting the computed checksum before packing each packet'
(`covered_crc + 1`), which correctly drove `corrupted_counter` to its third strike and produced a clean "Abort!" from the host instead of a crash or stale read. 
2. Byte-timeout exhaustion was forced simply by not writing a packet at al (commenting out `ser.write`), relying on the device's own 2ms inter-byte timeout to fire three times on its own - no careful host-side timing needed, since the retry counter only resets when a byte actually arrives in time.
3. Flash-error injection (write-protecting a sector via option bytes, or a software fault-injection stub) was considered but not required in practice, since its escalation structure is identical to the already-verified corrupted-chunk path.

*Outcome:* both tested failure paths (CRC mismatch, byte-timeout) produced the correct sequence of two non-terminal NACKs after that aborted, with the host correctly distinguishing a real success from an abort and never crashing on an unmapped response code.


**Problems encountered:**
**CRC + Checksums - Wiring CRC-16 into the Bootloader's UART Protocol:**
Replacing the bootloader's 16-bit additive checksum with the verified CRC-16 required the host (Python) and device (C) to compute byte-for-byte identical results, which surfaced a cross-language masking question and, separately, exposed a protocol-level desync bug in the existing retry logic.

1. On the masking side, the question was whether every line of the Python port needed explicit `&` masking the way C's `uint16_t`/`uint8_t` types get truncation for free. On the protocol side, the three-strike escalation logic for `corrupted_counter` and `error_counter` sent the same NACK code (`UART_NACK_CORRUPTED`/`UART_NACK_FLASH`) regardless of whether it was strike 1 or strike 3 - only the byte-timeout path already sent a distinct terminal code (`UART_NACK_ABORT`). On strike 3, this meant the device would give up internally and loop back into `uart_chunk_receive_protocol()`, immediately re-erasing flash and firing an unsolicited UART_ACK_START (value 6) - a code the host's NACK_ACTIONS dispatch table had no entry for, causing `.get(6)` to return None and crash on the next line calling it. 
2. A related bug in the host script ran the closing sentinel exchange unconditionally after the main transfer loop, even when the loop had exited via abort rather than success - which meant the sentinel write and read happened while the device was mid-reset and not expecing it, producing a spurious timeout rather than a clean abort message.

*Root cause:*
1. For the masking question, the real distinction wasn't "C truncates, Python doesn't" in general - it was whether a specific line's result could ever exceed the target width in the first place. `reg ^= data[i]` can't overflow past 16 bits because XOR has no carry and can't exceed the wider operand's width; `index = rag ^ data[i]` doesn't overflow either, but its result is being forced into something that only haas room for 8 bits (a 256-entry table), so only that line needed an explicit mask in Python. 
2. For the protocol bug, the escalation logic picked which NACK code to send before checking whether the strike counter had just hit its limit, rather than checking the limit first - so the terminal strike reused the same "you still have retries" code as ever prior strike.

*Fix:*
1. Masking was applied only where a 16-bit (or wider) value was being narrowed into an 8-bit slot, not reflexively on every line.
2. The escalation logic in both the `corrupted_counter` and `error_counter` branches was restructured to check the strike count first: strikes 1-2 send the specific non-terminal code, strike 3 sends `UART_NACK_ABORT` instead, matching the pattern the byte-timeout path already used.
On the host side, an `is_abort` flag was introduced to track why the main loop exited, so the sentinel exchange only runs on genuine success, and an abort path prints a clean "Abort!" instead of attempting a handshake the device is no longer participating in.

**Root cause at the register level:**
-

# 2026-10-01

**Morning:**
- Finished implementing the Python host CRC16 oracle.
- Implemented the Bitwise CRC implementation in C.

**Evening:**
- Implemented the Table-Driven CRC Implementation in C.

**Problems encountered:**
**CRC + Checksums - Statistical Sweep: the Fixed-Pattern Bug:**
1. Running the fault-injection statistical sweep over 1 0000 000 trials each, both `burst_corrupt(17)` (the m=r+1 boundary case) and `random_corrupt(5)` returned exactly zero misses - a result flagged as suspicious rather than lucky, since the boundary case has a real, nonzero predicted miss rate of ~1/2^15.

*Root cause:* 
1. `burst_corrupt`'s mask was always a fixed all-ones bit pattern of the given length - only its position (offset) was randomized per trial, never its interior bit content.
A 17-bit burst can only slip past CRC-16 when its specific interior pattern exactly matches G(x)'s own bit pattern - which is not all-ones - so a fixed all-ones mask could mathematically never produce a miss, regardless of how many trials ran or how the offset was randomized.
2. `random_corrupt(5)`'s zero-miss result was initially miscategorized as "probabilistic, should show some misses" - but 5 is an odd-weight error, and the polynomial's G(1) = 0 parity guarantee (established back in Stage 0) means every odd-weight error is caught with 100% certainty, independent of length or position. The zero misses weren't a coincidence, they were the parity theorem holding exactly as derived.

*Fix:*
1. `burst_corrupt` was rewritten to randomize the burst's interior bits (keeping only the two endpoint bits forced to 1, so it's still genuinely a ran of the stated length) while leaving the two forced-1 end bits fixed - after the fix, 1 000 000 trials produced 32 misses against a predicted ~30.5, a tight match.
2. The classification of `random_corrupt(5)` was corrected from "probabilistic, ~1/2^16" to "100%-guaranteed by parity", and a follow-up run with an even-weight error (`random_corrupt(6)`) was used to actually observe the probabilistic regime, landing at 30/1 000 000 - roughly double the naive ~1/2^16 estimate, which is expected near the HD=4 boundary rather than far out in the asymptotic region.

**CRC + Checksums - Bitwise CRC-16 Port to C (Stage 2):**
1. Porting the verified Python bit-loop to C on the F411 was mechanically direct (same init, same reflected-poly constant, same bit0-test-then-shift-right structure), but the task's actual requirement was proving correctness a specific way: a register value read in GDB, diffed against the Python oracle's output for the same fixed input - not a desktop recompile,, not a UART printout, not an LED.

*Root cause/point of friction:* an initial misunderstanding that the comparison needed to accound for the fault injector's random corruption state, confusing "the corruption functions are random" with "the CRC function itself is random". `crc16()` is a pure function - same bytes in, same checksum out, deterministically, in both languages - so there was never any random state to keep in sync.

*Fix:* hardcoded a fixed 128-byte test array (`bytes(range(128))`) with a known Python-side answer (61881), ran the same array through the C port, halted right after the function call, and read the register directly in GDB - getting an exact match (61881) on real silicon.

**CRC + Checksums - Table-Driven CRC-16 (Stage 2):**
1. Deriving the 256-entry lookup table and the index/combine logic that replaces the bitwise inner loop took several wrong turns. The first table-generation attempt tried to reuse the real message buffer (`data[i]`) inside the generator loop, which doesn't make sense - the generator answers a standalone question per byte value, not a message-processing question. The corrected version still carried over leftover `reg` state between iterations (`reg ^= i` instead of `reg = i`), contaminating each table entry with the previous entry's result instead of treating each byte value independently. 
2. Once table generation was fixed, the combine logic in the real `crc16()` function used `index = data[i]` (discarding `reg`'s accumulated history entirely) and `reg ^= table[index]` (ignoring that 8 real shift iterations relocate the old high byte down into the low-byte position, which a plain XOR doesn't do). 
3. After correcting both of those to `index = reg ^ data[i]` and `reg = (reg >> 8) ^ table[index]`, a final bug remained: the table itself was declared `uint8_t`, silently truncating every 16-bit post-iteration result to its low byte (confirmed by spot-checking `table[1]` - the real value is 0x1189, but the truncated table held 0x89).

*Root cause:* each bug traced back to not fully accounting for all the information the full 8-shift bitwise loop carries forward - either the accumulated register history (lost by indexing on `data[i]` alone), the repositioning effect of 8 right-shifts on the high byte (lost by a plain XOR instead of a pre-shift), or the full 16-bit width of the table entry (lost by declaring the table as `uint8_t`).

*Fix:* generator loop corrected to `reg = i` (clean per-entry state) with `table[]` declared `uint16_t` to hold the full result; combine logic corrected to compute the index as a pure expression (`index = reg ^ data[i]`, truncated to `uint8_t` by C's implicit narrowing conversion - verified to be safe and well-defined, not an accident) before overwriting `reg`, then `reg = (reg >> 8) ^ table[index]`.
Cross-validated by running the bitwise and table-driven implementations over the same fixed test packet and getting identical results (61881) from both, independently confirming the table, the generator, and the combine logic all agree with an already-trusted reference.

**Root cause at the register level:**
-

# 2026-09-30

**Morning:**
- Started implementing the host-side CRC16 oracle and fault injection.

**Evening:**
- Continued implementing the Python script.

**Problems encountered:**
**CRC + Checksums - Building and Debugging the Python Oracle:**
Porting the derived parameters into a working `crc16()` function and `reflec()` bit-reversal helper surfaced two conceptual bugs before the oracle mathced the standard check value (0x906E for "123456789"). 
1. `reflect()` was run on only the 13 significant bits of 0x1021, dropping its leading zeros, producing a wrong reflected constant (0x1081) instead of the correct 0x8408. 
2. "0x8810" - a Koopman-notation catalogue encoding, which compresses a polynomial by assuming its leading bit - was mistaken for the bit-reversed polynomial value.

*Root cause:* both bugs came from treating "reflect" as a notational trick rather than a literal bit-count-sensitive operation. Reflecting 0x1021 only makes sense over its full declared width (16 bits); dropping leading zeros silently reflects a different (shorter) number. Koopman notation is an unrelated compression scheme, not a reversal.

*Fix:* ran the actual `reflect()` function against the full 16-bit value of the polynomial to get the correct 0x8408, and discarded the Koopman-notation detour entirely.

**CRC + Checksums - Fault Injector Bugs:**
Building the four corruption functions (`swap_corrupt`, `bit_flips_corrupt`, `burst_corrupt`, `random_corrupt`) hit a cluster of small but instructive bugs.

1. `swap_corrupt` first tried item-assignment on an immutable `bytes` object, then - after converting to an int - tried subscript-assignment on an `int`, which also isn't a sequence.
2. `bit_flips_corrupt` referenced `mask` in a `|=` before it was ever assigned, and separately computed bit positions with a little-endian formula (`index*8+bit_position`) while converting with `big` endianness, silently targeting the wrong bytes. 
3. `random_corrupt` had a plain naming bug - assigned to `data_init` but XORed `data_int`.
4. `burst_corrupt`'s first verification pass checked the wrong byte indices, because offset = 0 in a big-endian integer representation actually targets the chunk's last byte, not its first.

*Root cause:* for the swap bug, converting to a big integer was unnecessary complexity for what's fundamentally a whole-byte-aligned operation - a mutable byte sequence was the right tool all along. For the bit-flip and burst bugs, the recurring theme was endianess: which byte of a bytes object maps to which bit-range of an `int.from_bytes()` result depends entirely on the declared byte order, and a formula written assuming one order silently produces nonsense (not a crash) under the other.

*Fix:* 
- `swap_corrupt` was rewritten using a `bytearray` as the mutable copy with a straightforward temp-variable swap.
- `bit_flips_corrupt` was fixed by initializing `mask = 0` and switching both `from_bytes`/`to_bytes` calls to `little` to match the index formula.
- `random_corrupt` was fixed by making the variable name consistent.
- `burst_corrupt`'s indexing was corrected by checking the actual last three bytes of the chunk instead of the first three.

**Root cause at the register level:**
-

# 2026-09-29

**Morning:**
- Continued designing the CRC for the chunk-receive mechanism for the bootloader. Honestly, I do not understand what I am doing :D It is hard as hell

**Evening:**
- Finished the Derivation Stage 0 for the project.

**Problems encountered:**
- (None today) etc

**Root cause at the register level:**
-

# 2026-09-28

**Morning:**
- Learned about checksums and CRC.

**Evening:**
- Started designing the "CRC-hardened chunk protocol (bootloader v1.1)".

**Problems encountered:**
**CRC + Checksum - Parameter Derivation (Stage 0):**
**Problem 1:** Starting from additive-checksum-is-weak premise, the first task was to actually quantify why, then derive a CRC-16 parameter set from first principles instead of copying a named standard. Early reasoning had real gaps: the initial "bit flip-flop" example for checksum blindness was too vague (it needs two corrupted bits at the exact same bit-column position across their bytes to cancel, not just "two flips somewhere"); the burst-length derivation briefly treated "5 digits long" and "degree = 5" as two different thigs when they're the same quantityl a candidate polynomial x^16 + 1 was picked without checking it against the double-error-immunity test; and a G(1) = 0 parity check was used to conclude two candidate polynomials had the same Hamming Distance, when G(1) = 0 only proves odd-weight-error detection and says nothing about HD specifically.

*Root cause:* conflating a necessary condition with a sufficient one - G(1) = 0 guarantees one detection property, not a full HD characterization, and a polynomial's constant term / self-divisibility properties had to be checked explicitly, not assumed from a plausible looking candidate.

*Fix:* rebuilt the derivation properly - m <= r guarantees 100% burst detection, m = r+1 gives a 1/2^(r-1) miss fraction, m > r+1 falls into the generic ~1/2^width heuristic; x^16 + 1 was rejected because it divides itself at d = 16, with sits inside the message's bit range; the HR question was resolved by actually consulting Koopman's published polynomial tables instead of re-deriving it from a single test, confirming 0x1021 and 0x8005 tie at HD=4 up to 32751 bits. 
Init/xorout were pinned down the same way: only a nonzero init (0xFFFF) catches a corrupted run of leading 0x00 bytes - an init of 0x0000 is blind to that case. refin/refout were derived by tracing a 10-bit physical burst through byte-sequential (MSB-first) processing against an LSB-first wire order and showing the effective burst span ballons to 24 bits - past r=16, outside the 100%-detection guarantee - which justified refin=true. refout was not just asserted; it was proven empirically by building the actual right-shifting register loop and getting the correct check value without any separate final-reversal step, showing the shift-right structure already produces the refout=true behavior inherently.

**Root cause at the register level:**
-

# 2026-09-27

**Morning:**
- Finished miscellaneous theory topics of the last project.

**Afternoon:**
- Repeated the SPI and CAN theory.

**Evening:**

**Problems encountered:**
- (None today) etc

**Root cause at the register level:**
-

# 2026-09-26

**Morning:**
- Tested the program. Debugged the program. Fixed bugs and deffered the change from fixed input->output mapping of the pressure to altitude to live computation since the project's goal was to teach me lookup tables, binary search and sorting.
- Completed the JOURNAL logs for 23.09, 24.09, 25.09 and 26.09.

**Evening:**
- Wrote a README.md for the "Median filter + binary-search altitude LUT" project.
- Wrote a Linkedin post about the finished project.

**Problems encountered:**
**Sensor pipeline - the fixed-P0 altitude bug:**
On real hardware, the binary search returned "out of range" for a live pressure reading (1014.68 hPa) that should have bracketed cleanly. 
First decision was to "enhance the const array" - widen its range.
Caught that this treats it as a table-sizing problem when it is not one: the table's 0m entry is a fixed constant (`scipy.constants.atm`, standard atmosphere, 1013.25 hPa), but real atmospheric pressure at a fixed location drifts with weather day to day, independent of altitude entirely - a static table anchored to one hardcoded `P0` has no way of being correct on more than a lucky day.
Confirmed this is exactly why real barometric altimeters require a live, current local sea-level reference pressure (QNH) as an input, not a baked-in-constant.

Decided not to rebuild the pipeline around a live-P0 recalculation, even though that's the technically correct fix - reasoned explicitly that doing so would replace the sort/LUT/binary-search mechanism this project exists to teach with a different algorithm entirely, which is not the point of the exercise. Instead: widened the table's altitude range to include realistic negative values (since local pressure now regularly exceeds the fixed 0m reference), fixed a follow-on bug this surfaced (the LUT's altitude field was still unsigned, so a negative bracket would have wrapped to a huge positive number), and documented the fixed-P0 assumption explicitly as a stated scope boundary - a TODO at the point of use plus a journal/README note.

**Sensor pipeline - printf float support silently disabled at the linker:**
`%f` for altitude produced no output at all, with no compiler warning and a successful link.
Root cause: the default (smaller) `printf` variant this toolchain links against silently drops `%f`/`%e`/`%g` support entirely rather than erroring - confirmed by testing `-u _printf_float`, which forces the linker to pull in the floating-point-capable variant, after which output appeared correctly. 
Ultimately abandoned float display entirely in favor of splitting the value into integer and fractional parts manually (with `fabs()` on the fractional part specifically so a negatie altitude like `-12.87` doesn't print as `-12.-87`), then removed the now-unneeded linker flag.

**Root cause at the register level:**
-

# 2026-09-25

**Morning:**
- Continued implementing the project. Implemented the host-side Python script to generate the pressure-altitude dictionary.

**Evening:**
- Fixed some bugs. The program is done, the next is testing.
- Built the breadboard circuit.


**Sensor pipeline - table sizing, units, and Q24.8 conversion:**
*Point count derived:* First reached for "32 points" as a round number. Forced to actually justify it: computed the true barometric midpoint over a 10m indoor test range against the perfectly linear midpoint between endpoints - deviation came out to 0.0001 hPa, far below the sensor's own +-0.16 hPa noise floor. Mathematically, 2 points already suffice for this range; settled on 4 anyway as a deliberate, stated choice to actually exercise the LUT/binary-search topic, not an unnoticed inefficiency.

*Spacing:* initially reasoned "should be evenly spaced in pressure, since that's the search key" - then checked that against the same linearity result and found it didn't matter in this specifi case (both spacings produce nearly identical tables over a range this flat). Kept the general principle but recognized it wasn't doing any real work here.

*Generation:* computed the four `{pressure, altitude}` pairs offline in Python (never runs `exp()` on the MCU - that's the entire point of the table), hand-typed into the `.c` source. Caught two bugs in the first script draft: calling bare `exp()` after `import math` instead of `math.exp()` (module import doesn't dump names into global scope), and an altitude list ordered backwards relative to the already-decided ascending-pressure array layout.

**Problems encountered:**
**Bug 1: Units mismatch:**
The script printed plain float Pascals, but `BMP280_Pressure_Compensate()` actually returns Q24.8 fixed-point (pressure * 256, packed into a `uint32_t`) - two different units that would have compared cleanly, returned a bracket, interpolated, and produced a confidently wrong altitude with nothing to flag it. 
Chose to convert the table itself into Q24.8 at generation time (cheap, done once, ever) rather than converting the sensor's median value every batch - checked that the float -> Q24.8 truncation this introduces (~0.2 raw units = approximately 0.0000078 hPa) is negligible against the noise floor before committing to it, and separately noted `int()` truncates toward zero rather than rounding, a distinction worth being precise about even though it did not change the conclusion here.

**Bug 2: Median does not equal "pick the index 3":**
Initially assumed the median of the 7-element window was just the 4th element by arrival order. Caught the error explicitly: arrival order and magnitude order have nothing to do with each other - index 3 only means "the median" after the array has actually been sorted by value. Without the sort step, "index 3" is meaningless; it's the sort that makes that equivalence true.

**Bug 3: InsertionSort key truncation:**
`int8_t key = arr[i]` on an array of ~26-million-magnitude Q24.8 pressure values - silently kept only the low byte of every comparison. 
Fixed to `int32_t`.
Separately reasoned through calling the same `int32_t*`-typed sort function on the `uint32_t*` pressure window: verified real pressure values (~26M) sit far below the `int32_t` sign-big threshold (~2.1B), so reinterpreting the bit pattern produces identical ordering either way. This is technically a strict-aliasing violation that would only actually bite if the same memory were accesses through both types somewhere the optimizer could see across.

**Bug 4: Uninitialized output pointers:**
`int *press_range_start, *press_range_end;` declared as pointers but never pointed at real storage - `BinarySearch` writing through them would write to whatever garbage address happened to be on the stack. 
Fixed by using plain local `int`s and passing their addresses in the first place, only somewhere for the callee to write results back into.

**Bug 5: if (binary_res) never false:**
The function only ever returns 1 or -1 - both nonzero, both "true" to an `if` - so the check tested nothing regardless of outcome.
Fix: `binary_res == 1`.

**Bug 6: Integer division inside the interpolation fraction and a live division-by-zero path:**
All operands in the fraction expression were `uint32_t`, so the division ran as integer division and only converted to float after truncating - and the exact-match branch (`start == end`) didn't stop the fraction line from running unconditionally right after it, meaning an exact table hit would divide by zero.
Fix: explicit float casts on both operands and moving the interpolation into the `else` branch, making the zero-denominator case structurally unreachable rather than merely unlikely.

**Bug 7: printf/register-convention mismatch:**
Passed `uint32_t` fixed-point values to `%f` specifiers, which expect arguments in the floating-point register bank under the calling convention - a type mismatch invisible to a casual read but wrong at the API level.
Fix: switched those specifiers to `PRId32`/`PRIu32` to match the actual argument types.

**Bug 8: Signedness issue:**
Changed `temp_median` from `uint32_t` to `int32_t` because the sensor's real spec range (-40°C to +85°C) makes negative readings plausible, and an unsigned type would have silently reinterpreted a genuinely cold reading as a huge positive number.

**Root cause at the register level:**
- 


# 2026-09-24

**Morning:**
- Finished developing (designing) the Windowed Median Filter -> Lookup tables project.

**Evening:**
- Started implementing the Windowed Median Filter and Lookup table project.

**Sensor pipeline - flash placement mental model correction:**
Got confused mid-design about whether the calibration LUT needed to be written using my custom flash driver (`flash_erase`/`flash_program`/BSY-poll/unlock sequence, built earlier for the bootloader).
Worked through the actual distinction: that driver exists for data unknown at compile time that has to change at runtime - an application image arriving over UART at some unpredictable moment. The calibration table is the opposite: every value is known and fixed the moment the source file is written, so it needs no runtime driver at all. Declaring it `const` is was tells the compiler to place it in `.rodata`, and the existing linker script already routes `.rodata` into the FLASH region - it becomes part of the `.bin` image and gets written by whatever tool flashes the firmware itself, the same act that writes the program code.
Confirmed directly against the actual linker script (`.rodata : { * (.rodata*) } > FLASH`).

**Problems encountered:**
- (None today) etc

**Root cause at the register level:**
-


# 2026-09-23

**Morning:**
- Started designing the "Windowed Median Filter -> Binary-Search Calibration" with BMP280 and UART.

**Evening:**
- Continued to design the project. Had hard time grasping what the hell am I doing. Derived how two channels: temperature and pressure - should be calculated and their values put into the 7-element windows.

**Sensor pipeline: median filter + binary-search altitude LUT - design phase:**
Task: combine two Data structures and Algorithms topics (sorting, binary search) into one real pipeline on top of the existing BMP280 driver - a windowed median filter feeding a binary-search calibration loopup table, deliberately avoiding "textbook" fast algorithms (quicksort, hash maps) in favor of bounded, deterministic, non-recursive ones, since that's what automotive requirements actually demand.

*Batching vs. sliding window:* BMP280 runs in forced mode (5.5-6.4ms conversion time per trigger, both OSRS_T/OSRS_P at x1). Chose batching (collect 7 fresh samples, sort once, emit one median) over sliding (resort on every new sample) - the physical quantities being sampled (room temp/pressure) don't move fast enough for continuous resorting to buy anything real.
Computed the real worst-case batch cost by hand rather than assuming it: 7 triggers * 6.4ms + I2C bus overhead (derived from 100kHz clock period * ~39 bits per transaction = approximately 0.5ms * 7) = 48.3ms total. 
Checked this against the rest of the main loop (UART is TX-only, no inbound stream to starve) and confirmed no volatile is needed on the raw window, since nothing in this project runs from an ISR - the whole hazard category the loop's own rules exist to guard against just doesn't apply here.

*The design gap - compensate-then-filter, not filter-then-compensate:* Original assumption was to median-filter raw `adc_T`/`adc_P` first and run Bosch's compensation formula once on the resulting median (to avoid running the compensation math 7 times). Chased this down properly: median-of-transform equals transform-of-median only if the transform is strictly monotonic. Verified temperature's compensation formula actually is monotonic across the sensor's real -40°C to +85°C range by finding the quadratic's vertex (`-C1/C2`) and showing the large linear coefficient (`dig_T2`-driven) keeps it far outside the physical domain, dominating the tiny quadratic term (`dig_T3`-driven). But then found the real blocker: pressure's compensation formula needs its own `t_fine` - a value computed fresh per-sample from that instant's own `adc_T` - so `t_fine` must be computed for all 7 samples regardless, which means the "expensive" compensation math (the actual `var1`/`var2` work building `t_fine`) can never be deffered to
"once, after filtering" - only one trivial final shift-and-scale line was ever avoidable, and that saving didn't survive once `t_fine`'s mandatory per-sample cost was accounted for. 
Separately confirmed a second reason raw values couldn't sit in the windows at all: filtering `adc_T` and `adc_P` independently could return medians from two different original samples, destroying the physical pairing pressure's formula depends on.
Final pipeline: each of the 7 triggers runs full temperature-then-pressure compensation immediately, and only the resulting physically-meaningful T and P values populate the two windows.

**Problems encountered:**
- (None today) etc

**Root cause at the register level:**
-

# 2026-09-22

**Morning:**
- Learned the Quick Sort and Heap Sort.

**Evening:**
- Finished the Sorting methods algorithms theory. 
- Started thinking about the task "Windowed Median Filter -> Binary-Search Calibration".

**Problems encountered:**
- (None today) etc

**Root cause at the register level:**
-

# 2026-09-21

**Morning:**
- Wrote a README.md for the Debug console project.
- Wrote a LinkedIn post about the Debug console project and that signed/unsigned top >= size - 1 bug.
- Learned about arithmetic operations results (`+, -, *, /`) stored into uint32_t and int32_t slots.
- Learned about the array or pointers (In-Place Tokenization) vs the fixed 2D grid (Copied Tokenization).
- Learned about the APB (Advanced Peripheral Bus) and the AHB (Advanced High-Performance Bus).

**Afternoon:**
- Learned about the Binary Searching and its usage in the embedded work.
- Learned the Bubble sort, Selection sort and Insertion sort.

**Evening:**
- Learned the Merge Sort.

**Problems encountered:**
- (None today) etc

**Root cause at the register level:**
-

# 2026-09-20

**Morning:**
- Finished implementing the classificator function.
- Implemented the EVAL branch and fixed bugs.

**Afternoon:**
- Tested the program on the breadboard circuit.
- Debugged the program, fixed more bugs. Now it works.
- Completed the JOURNAL logs for 18.09, 19.09, 20.09.

**Evening:**

**Debug console - token-count-overflow proven unreachable by construction:**

Attempting to construct a test for the 16-token limit revealed it can't be triggered independently of the 31-char line-length limit using single-character tokens.

*Derivation:* N single-character tokens packed tightly need `2N - 1` characters (N chars + N-1 separating spaces).
`token_count` counts the command word too, so the overflow trigger is `N = 16` total tokens. `2 * 16 - 1 = 31` - landing exactly on the line buffer's own limit. One more token (17 in total) needs 33 characters, already over budget - so line-overflow always fires first.
Confirmed empirically: a 17-single-digit test line triggered line-overflow around the 14th digit, exactly as predicted.

*Decision:* left both limits as-is rather than loosening one just to manufacture a test - proving the path structurally unreachable by exact arithmetic was treated as satisfying the "handled" requirement, consistent with not chasing edge cases beyond what the architecture needs. 
Documented the `2N - 1` relationship as a comment at the check itself.

**Problems encountered:**

* **Debug console - EVAL implementation bugs:**

1. *Switch-case scope collision:*
Every case declared `operand_A`/`operand_B`/`result` directly under its own label with no braces - case labels share one scope in C, not separate ones, so this was both a redeclaration collision and independently a label-followed-by-declaration violation.

Fix: hoisted shared variables above the loop.

2. *Variable shadowing:*
`TOKEN_Classification_t result = classify_token(...)` inside the loop shadowed the outer `uint32_t result` meant to hold the arithmetic sum - every `result = operand_B + operand_A` was silently writing to the wrong, enum-typed variable. 

Fix: renamed the inner one to `token_type`.

3. *Division-by-zero detected but not stopped:*
The zero-check printed an error but had no `break`, so the divide ran anyway - Cortex-M4's SDIV doesn't trap by default, it silently returns 0, so this was a wrong-but-plausible result getting pushed rather than a crash.

Fix: added `break` before the divide.

4. *Wrong value printed:*
`printf("Result: %d", stack.top)` printed the stack's index (always `0` on a valid single-item stack), not the value stored there.

Fix: popped the value first and used it in the printf.

5. *Stack never reset between expressions:*
No exit path called `Stack_clear()`, so stranded operands or leftover results survived into the next EVAL call. 

Fix: added an unconditional, idempotent `Stack_clear()` at the end of every dispatch cycle.

6. *Double error messages:*
The leftover-depth check ran unconditionally after the loop, so a specific failure (e.g. division-by-zero) would print its own message and then a redundant "Invalid equation!" because the stack wasn't at the expected depth either. 

Fix: added a gate for the whole leftover-depth-and-result-block behind `if (!is_error)`.

**Dropped as dead weight:**
An INT32_MAX/INT32_MIN range check on the converted operand - `long` is 32-bit on this toolchain, so `strtol` had already saturated anything out of range before the check could matter, and the check itself had a boundary bug (`>=` rejecting the legitimate value of `2147483647`). 
Removed, with a one-line comment nothing the removal depends on long === int32_t on this specific toolchain.

**Debug console - ECHO command and pointer/format-string bugs:**
ECHO needed reconstruct `tokens[1..]` with spacing restored, despite the tokenizer having already destroyed the original spacing.

1. *Integer-as-pointer confusion, twice:*
A `char operands[4] = {'+', '-', '*`, '/'}` array passed to strcmp forced the compiler to treat a raw ASCII values as a memory address and dereference it. 
The same mechanism showed up in an early `print(line_assembly_buf[i])` - passing a char where printf expects a `char *`.

Both fixes: used real pointers, and ulimately replaced strcmp-on-single-chars with `switch (*token)`.

2. *Array out-of-bounds read:*
`operands[4]` on a 4-element array (valid indices 0-3), independent of the bug above.

3. *Per-character printf loop:*
`printf(&line_assembly_buf[i])` in a loop is type-correct but behaviorally wrong - `printf` reads until `\0`, so each iteration reprinted the entire remaining string, not one character. 

Fix: collapsed to a single call.

4. *Wrong source string.*
Even fixed, printf(line_assembly_buf) only printed "ECHO", since the tokenizer had already null-terminated the buffer into separate fragments. 

Fix: iterated `tokens[1..token_count-1]` instead.

5. *Separator bugs:*
No separator ran words together; an unconditional separator produced a trailing space before the newline.

Fix: added `if (i != token_count - 1) printf(" ")`, verified against single-word, multi-word, and zero-argument ECHO.

**Debug console - real-hardware bugs: UART line-ending mismatch and Stack_push signed/unsigned comparison:**

1. *Console hung on every input:*

Firmware checked `popped_byte == '\n'` (0x0A), but minicom sends '\r' (0x0D) on Enter - a terminal setting, not a UART property.
Every keystroke including Enter fell into the ordinary-character branch, so the line never completed. 
Confirmed in GDB (`p byte` -> `13 '\r'` at the exact moment of the push) rather than guessed.

Fix: checked '\r' instead - considered accepting either terminator for robustness, but that risks double-triggering on a CRLF-sending terminal, so checked what this specific terminal actually sends before choosing.

2. *First-ever EVAL reported "Stack overflow!" on a trivial push:*
`Stack_push`'s guard (`stack->top >= stack->size - 1`) mixed a signed `top` (int) with an unsigned `size` (uint32_t) - C's usual arithmetic conversions promote the signed operand to unsigned, so on an empty stack `top == -1` reinterprets as `0xFFFFFFFF`, making an empty stack look maximally full.
Confirmed with GDB (`p stack->top >= (stack->size - 1)` evaluated true with `top == -1`).

Fix: changed to `stack->top >= (int)stack->size - 1`.

**Also caught retesting:** the missing mid-line terminator bug from the tokenizer entry - only visible once real multi-word input was typed rather than single-token GDB tests.

**Root cause at the register level:**
-

# 2026-09-19

**Morning:**
- Continued implementing the UART Debugger: finished the line assembly block.
- Fully derived and designed the tokenization loop.

**Afternoon:**
- Continued designing and implementing the UART Debugger: implemented the tokenization mechanism and designed the dispatcher loop.

**Evening:**
- Finished deriving the classificator function for the project.
- Started implementing the classificator function.

**Debug console - tokenizer boundary detection and terminator bugs:**

*Boundary condition:* "this character" derived as `prev_was_space && current != space` - a two-part condition, not just "not a space" (needed to correctly reject the second space in a double-space run). Index 0 handled by seeding `prev_was_space = true` before the loop starts, standing in for a nonexistent index -1, rather than a separate `if (i == 0)` branch.

**Debug console - classify_token derivation**

Classified an isolated post-tokenizing token (no surrounding-whitespace context survives) into operand, one of four operators, or invalid - branching on length, since every operator is exactly one character (a hard guarantee from the grammer, not a guess).

**Threshold correction:**
Switching from a hand-counted "length" (character + terminator together) to `strlen()` (terminator excluded) silently invalidated every existing threshold - had to explicitly re-derive all three (empty/single-char/multi-char) against what strlen actuall returns rather than assume they carried over.

**Simplification:**
Replaced the hand-rolled digit scan with strtol + checking `*endptr == '\0'` - also naturally absorbs the sign, so the separate "position 0 must be - or a digit" check became unnecessary. 
Accepted as a known, harmless side effect that `strtol` also accepts a leading `+` (outside the original grammar) - flagged with a comment rather than silently asborbed.

**Problems encountered:**

**Bug 1 - stale prev_was_space:**
The  update line was buried inside the token-detected branch, so it only refreshed on iterations where a token actually started - going stale across every space and mid-token character.
Traced on `3 4 +\0`: by index 2 ('4'), `prev_was_space` still held its value from index 0, so the boundary check silently failed and the "4" token was lost.

Fix: moved the update to run unconditionally, once per iteration, as the last statement in the loop.

**Bug 2 - missing mid-line terminator:**
The only '\0' ever written was at the line's end, so the space in "ECHO hi" stayed a literal space - `token[0]` read straight through it into "hi", breaking every dispatch `strcmp`.

Fix: wrote '\0' at every detected token boundary, not just the line's end.

**Bug 3 - the vacuous-truth bug:**
The original digit-validation loop scanned "positions 1 through length - 2" to confirm every character after a sign was a digit. 
For a lone "-" token, that range is empty - the loop runs zero times, finds nothing wrong, and silently reports success.
Caught by explicitly tracing the zero-iteration case rather than eyeballing the logic. 

Fix: added an explicit length check before the scan: a bare digit at length 2 is complete and valid (empty scan correctly passes), but a bare `-` at length 2 has no digit at all (empty scan wrongly passes) - same zero-iteration condition, opposite correctl outcome depending on which character caused it.

**Cleanup:**
`token_count`, `prev_was_space`, and `write_idx` all needed unconditional resets after every line, success or failure, to stop state leaking into the next one.

**Root cause at the register level:**
-

# 2026-09-18

**Morning:**
- Learned about The Sequence Point Rule for Volatile Writes.
- Learned about ARM's architecture that does not guarantee FIFO write completion for any two arbitrary memory writes to different locations without a barrier and about the Cortex-M4 TRM statement that the core mechanically cannot perform out-of-order writes.
- Learned about a Stack.
- Learned about Linked Lists (both Singly and Doubly Linked Lists) and how Doubly Linked Lists are used in RTOS Task Handling once it blocks on queue or the data arrives and from the "waiting" list it goes back to "ready" list.

**Afternoon:**
- Started designing and implementing a line-based command console over UART with an RPN (Reverse Polish Notation) eval command.
- Continued designing the application (I do not like it much, tbh).

**Evening:**
- Continued designing the tokenizer.

**Debug console - design-phase decisions (framing, signedness, token storage, dispatch):**

*1. Framing:*

Newline-terminated fixed-size line buffer with reject-on-overflow, not the chunked bootloader protocol - a human typing can't compute a checksum or track a length the way a host tool can.

*2. Signedness:*

`Stack_t.data` stays uint32_t. Traced `3 - 4` in two's complement to confirm no information is lost on store, just reinterpreted (`0xFFFFFFFF` reads as -1 signed or `4294967295` unsigned) - an (int) cast at print time flips the interpretation. Verified `+ - *` produce identical bit patterns regardless of signed/unsigned typing (pure modular arithmetic), but `/` genuinely diverges - Cortex-M4 emits a different instruction (UDIV vs signed division) depending on operand type. Considered making the stack itself `int32_t`, rejected it: Stack_t is a generic, reusable container and shouldn't bake in a signedness policy. 
Settled: pop stays `uint32_t`, cast to int32_t only at the division site and the final print.

*3. Token storage:*

Pointers into the line buffer (`char *tokens[16]`, boundaries null-terminated in place) over a copied 2D array - checked the actual hazard (pointer invalidation if the buffer mutates while pointers are still live) against the actual control flow (strictly sequential: read -> parse -> execute, no re-entry) and confirmed it can't occure here.

*4. Dispatch:*

Plain `if/else if` chain over a function-pointer table - a table only earns its complexity at a command count or turnover rate this project does not have. The final `else` is naturally the one place "unknown command" lives. 

**Debug console - line assembly overflow-draining state machine:**

Line assembly (byte-by-byte from the ring buffer, gated on terminator) and tokenizing (once per complete line) are separate stages - assembly has to reject an oversized write *before* it happens, not audit after.

*Buffer sizing:* 32-byte buffer = 31 usable chars + 1 reserved terminator slot. Verified the boundary by hand: `write_idx == 30` passes, lands at `buffer[30]` (the 31st char), only then increments to 31, and the next byte's gate correctly fails before touching the terminator slot.


**Problems encountered:**

**Bug 1:**

Resetting `write_idx = 0` immediately on overflow detection would let the next arriving byte (still part of the same too-long line) get misread as character 0 of a brand-new line, since nothing distinguishes "true new line" from "leftover garbage from an abandoned one".

*Fix:* an `is_overflow` flag. Once set, every subsequent byte is drained and discarded (read, never written) until the terminator finally arrives; `write_idx` stays frozen during the drain. Both the flag and `write_idx` reset together only at the terminator, never earlier - and the flag also gates whether the tokenizer runs on that line at all, so a truncated line never gets silently parsed as valid input.

Also the overflow error message was originally printed mid-scan, the moment overflow triggered - moved it into the terminator-handling branch to match the pattern already used for token-count overflow (flag during the scan, message once, at completion).


**Root cause at the register level:**
-

# 2026-09-17

**Morning:**
- Completed the JOURNAL logs of the Task Communication project: 14.09, 15.09 and 16.09.
- Wrote a README.md for the Task Communication project.

**Afternoon:**
- Wrote a Linkedin post about the Task Communication project.
- Learned about the GCC's Volatile Ordering Rule, "memory" in the clobber asm list, GCC Inline Assembly positional operand placeholders, the C standard absolute, zero-initialization guarantee.

**Evening:**
- Learned about Hardware memory reordering on the ARM Cortex-M4 and why it is not a concern for single-core ring buffer implementations.

**Problems encountered:**
- (None today) etc

**Root cause at the register level:**
-

# 2026-09-16

**Morning:**
- Completed the design (development) of the Python host script for the Task Communication project.
- Implemented the Python script for generating and sending out the CAN frames.
- Debugged it and the program on the circuit. Fixed bugs. Now it works.

**Afternoon:**
- Bumped the SPI and Integrational Project submodules.
- Started writing (completing) the JOURNAL logs: finished for 13.09.

**Evening:**

**Python CAN frame generator script**:
* Confirmed CANable was running candleLight/gs_usb firmware (SocketCAN-native, `can0` interface via kernel driver), not the older slcan text-protocol firmware - determines `python-can`'s `interface='socketcan'` argument and rules out `bustype='slcan'`.
* Confirmed bit rate (500 kbit/s, CNF1/2/3=0x00/0x91/0x01 at an 8MHz MCP2515 crystal) is configured entirely at the OS/netlink level via `sudo ip link set can0 up type can bitrate 500000` - not a parameter passed into `python-can`'s bus constructor for a SocketCAN backend.

**Problems encountered:**
**Message decode bugs on the consumer side:**
* **Bug: CAN ID reconstruction missing a bit shift.**
`SIDH | (SIDL >> 5)` treated SIDH's raw byte value as already occupying the correct bit posi
tions of an 11-bit ID, when in fact SIDH holds ID bits 10:3 sitting in byte positions 7:0 -
it needs `<< 3` before ORing with the top 3 bits of SIDL shifted down (`SIDL >> 5`).
Symptom was an obvious, diagnosable pattern once looked at as data: printed IDs cycled repea
tedly through a narrow 8-value band (160-167) with occasional exact duplicates - exactly the
 signature of ORing a constant high byte against a value that only ever varies across 3 low
bits.
* **Bug: DLC mask too narrow.**
`DLC & 0x7` (3 bits) against a real DLC field that is 4 bits wide (`0x0F`). Every test frame carried DLC = 8 (0b1000), whose set bit sits in bit 3 - entirely outside a 3-bit mask, producing `dlc = 0` and a silently empty payload print despite correct underlying data (confirmed via GDB: `frame.data` and `message.payload.mcp2515_frame.DLC` both held correct values throughout; only the masking at print time was wrong).
* **Bug: PRIu8 / PRIx8* printed literal fallback text ("hu", "hx") instead of numbers.**
Root cause: the project's own hand-written/minimal printf implementation recognizes a single `h` length modifier but not the double-h that PRIu8/PRIx8 expand to ("hhx"/"hhx") - so those specifiers fell through to literal text instead of being parsed. PRIu16 ("hu", single-h) printed correctly, which was the diagnostic clue. 
Understood the deeper reason a fix without any length modifier is actually correct, not just a workaround: variadic-function default argument promotion widens any integer smaller than `int` (including uint8_t) to `int` before it reaches `printf` at all, so a bare `%u`/`%x` with no length modifier expects exactly the type that's actually arriving on the stack - no length-modifier support is needed in the first place for this toolchain. Removed `<inttypes.h>` from the file entirely once this was understood; portable-across-ABI macros solve a problem this specific hand-built printf, on this specific known board does not have.

**Python CAN frame generator script - bugs:**
* **Bug: initial ID range assumed 0x2828 as a valid ceiling**.
It is a decimal/hex mixup. An 11-bit standard CAN ID's real ceiling is `2^11 - 1 = 0x7FF` (2047 decimal).
* **Bug: is_extended_id left at its library default of True.**
Without setting it explicitly false, an ID like `0x2828` would not have been rejected as invalid - it would have been silently accepted as a legal 29-bit extended-format value, transmitted as a genuinely different frame format on the wire. The STM32 firmware, which only ever reads SIDH/SIDL and treats EID8/EID0 as permanent don't-care garbage, would have reconstructed a plausible-looking but numerically wrong 11-bit ID from just the top bits of a 29-bit identifier it was never designed to parse - a silent data-corruption bug, not a crash.
Fix: implemented a factory wrapper function (StandardMessage(`**kwargs`)) that always forces `is_extended_id=False`, guaranteeing every call site is protected structurally rather than by remembering a flag each time.
* **Bug: payload derivation data[i] = id + i could exceed a single byte's range for larger IDs, with no truncation.**
The first fix attempt used the wrong mask (`(id + i) & 254`), reusing the ring-buffer wraparound pattern (`x & (SIZE - 1)`) without checking that its correctness depends on SIZE matching the actual boundary being enforced - 254 has bit 0 permanently cleared and can never produce an odd result.
Fix: corrected to `& 0xFF` (256 - 1, the true "keep only the low byte" mask), verified by hand against the raw binary representation of a real example value.
* **Bug: biterate=500000 (misspelled) passed into can.interface.Bus(...).SocketcanBus.__ init __ signature**.
The signature ends in `**kwargs`, which silently absorbed the misspelled keyword with no error - a property of that specific function's signature, not a general Python behavior (an ordinary function without a `**kwargs` catch-all would raise TypeError on an unexpected keyword).
Separately confirmed that even the correctly-spelled `bitrate` kwarg would have done nothing at all for the SocketCAN backend, since bit rate is already fixed by the earlier `ip link` command - removed the keyword entirely, since keeping a non-functional kwarg around implies configuration that is not actually happening at that line.
* **Bug: shebang missing ! (#/usr/bin/env python3 instead of #!/usr/bin/env python3).**
Affects only direct execution (./script.py), not invocation via `python3 script.py`.

**Final verified result:**
Ran the finished script against real hardware: sequential CAN IDs with no gaps or duplicates, each frame's payload bytes matching `(id + i) & 0xFF` exactly as designed - allowing every frame to be hand-verified against its own ID by eye on the UART terminal. Timer heartbeat ticks interleaved cleanly between CAN frames with no stalls or drops, confirming the MPSC mechanism functioning correctly under genuine simultaneous interrupt traffic from two independent real hardware sources. 


**Root cause at the register level:**
-

# 2026-09-15

**Morning:**
- Changed BMP280 to TIM2 in the Task Communication task description since BMP280 does not have an interrupt line.
- Derived TIM2 for the project.
- Continued implementing the task.

**Afternoon:**
- Finished implementating, fixed bugs.
- Built the breadboard circuit.

**Evening:**
- Tested the built circuit with the multimeter.
- Started designing the host Python script to send CAN frames to the STM32.

**BMP280 removed from the project:**
* Discovered, by checking the BMP280 datasheet directly, that it has no dedicated interrupt pin at all - every interaction is polled I2C, driven synchronously from `main()` own state-machine loop, never from an ISR context.
* Conclusion: what had been designed at MPSC (BMP280 + MCP2515) was actually SPSC - BMP280's push and main's pop are two steps of one sequential thread, never running concurrently, since nothing preempts one to run the other except MCP2515's genuine hardware interrupt.
* Decided to introduce a genuine second hardware interrupt source - a periodic timer (TIM2) - specifically so the derived mechanism would be proven against real silicon rather than remain a thought experiment. Rejected a button-press alternative as less representative of automotive firmware than a periodic broadcast/heartbeat pattern.
* BMP280 was fully removed from this project's scope.

**TIM2 design decisions:**
* Selected TIM2 over TIM3/4/5 - for a plain periodic tick, 16-bit vs 32-bit auto-reload makes no practical difference; TIM2 chosen on availability, no other constraint applied.
* First payload idea for the timer message (head/tail/max_size snapshot) was rejected on inspection: max_size is redundant (already a fixed field on the queue itself, accessible to anyone holding a queue pointer), and head/tail inside a message about the queue that contains it is self-referential and inert - it doesn't change any consumer decision. Settled on a monotonic tick count as the minimal, meaningful payload - matches the real automotive pattern of a periodic heartbeat/liveness signal.
* Priority assignment between MCP2515 and TIM2 required an explicit physical-cost argument: a delayed heartbeat causes no real damage (fires late, no data lost, purely a liveness signal); a delayed MCP2515 ISR risks a second incoming CAN frame overwriting one of only two hardware RX buffers, since the MCP2515 does not allow buffer overwrite and instead raises an overrun error, silently and unrecoverably losing the frame.
Conclusion: MCP2515 keeps priority 4 (more urgent, no BASEPRI needed - protected for free by NVIC hardware preemption), TIM2 gets priority 8 (less urgent, BASEPRI-masked push required, masking to level 4 before touching head/buffer).

**Problems encountered:**
**TIM2 implementation bugs:**
* **Bug: TIM2->DIER never touched.**
CEN (bit 0 in CR1) makes the counter count and sets UIF in TIM2->SR on overflow, but does not route that event to the NVIC - that routing is gated separately by the Update Interrupt Enable bit in DIER. Without it, TIM2_IRQHandler would never execute regardless of how long the counter ran.
* **Bug: TIM2's NVIC priority byte and NVIC->ISER bit were never set.** 
Without the ISER bit, the interrupt request never reaches the CPU at all regardless of DIER. 
Separately: an NVIC_IPR byte's reset value is 0x00 - the most urgent level possible - so if DIER and ISER were fixed but the priority byte left untouched, TIM2 would silently become the single most urgent interrupt in the system, inverting the entire asymmetric-BASEPRI design.
* **Bug: TIM2_IRQHandler never cleared UIF in TIM2->SR.**
The NVIC keeps an interrupt pending as long as the peripheral's own status flag remains set. Without clearing it, the instant execution returns from the handler, the NVIC sees the same pending condition and re-enters TIM2_IRQHandler immediately - an infinite re-entry loop, not a misbehavior.
* **Bug: comment/code mismatch on UDIS.**
A comment read "ensure UDIS (bit 1) is 0" directly above a line clearing bit 3. Happened to be harmless only because both bits reset to 0 anyway.

**Queue wiring bugs:**
* **Bug: queue_init() never called.**
Queue_t queue; is a global with static storage duration, guaranteed zero-initialized by the C standard - but queue.buffer is a `Payload_t *` pointer member, not an array. Zero-initializing a pointer sets it to NULL, not to a zeroed backing array. The very first TIM2_IRQHandler firing (~20ms after boot) would execute `queue->buffer[queue->head] = message` against address `0x00000000` - a genuine HardFault via null-pointer dereference, not a silently-wrong logic bug. Separately, `queue_is_full()` max_size - 1 on an unset uint8_t max_size = 0 wraps to 255, producing a plausible-looking but meaningless fullness check.
Fix: called `queue_init()` before any interrupt source could fire.

* **Bug: CANINTF drain loop tested a stale local snapshot.**
`Override_EXTI15_10_IRQHandler` do...while loop checked `can_intf_val & ~((1 << 7) | (1 << 5))` against the same local variable read at the top of that iteration - never a fresh value. Since `mcp2515_read()` is a pure read that never clears any hardware bit, and RX0IF (bit 0) was included in the "keep looking" mask, the loop as originally written could never observe the bit clearing and would spin forever the instant a real CAN frame arrived. Because this ISR runs at priority 4 (more urgent than TIM2's 8), at infinite loop here would starve TIM2 completely - NVIC hardware preemption rules means the less-urgent timer interrupt cannot fire at all while the more-urgent handler never returns.
Root cause traced: the loop terminates once a fresh `mcp2515_read()` each iteration reflects the real, now-cleared hardware state - one guaranteed "wasted" extra SPI read per real event, but never unbounded.

* **Bug: decoded CAN frame never actually pushed.**
`frame` was populated from `can_int_rx0_header`/`can_int_rx1_header`, but never assigned into message.payload.mcp2515_frame, and queue_push() was never called anywhere in the function - a fully-built decode path with no destination. 
Fix: assigned the decoded CAN frame into the union and called queue_push() in both the RX0 and RX1 branches.

**Root cause at the register level:**
-

# 2026-09-14

**Morning:**
- Learned theory about alignment of unions and structs.
- Learned about the reasons why array[] can get away without volatile in the struct.
- Started implementing the Task communication project.
- Derived, designed and implemented BASEPRI assembly inline functions.
- Bumped my_resusable_drivers/core to the new core submodule version.

**Afternoon:**
- Learned theory about GCC inline assembly and finally grasped it (but a little deeper dive in details is needed after the project is done).

**Evening:**

**BASEPRI hardware implementation:**
* Established that BASEPRI is a processor core special register, not part of the memory-mapp
ed address space - ordinary struct/pointer load-store cannot reach it; the only mechanism is
 the `MSR`/`MRS` instruction pair (same instruction class already used once before, for the bootloader's `MSR msp, r0` stack-pointer jump).
* Wrote `__set_basepri()` using `asm volatile("msr basepri, %0" : : "r"(priority) : "memory")` and `__get_basepri()` using `asm volatile("mrs %0, basepri" : "=r"(result) : : )`.
* Justified the "memory" clobber precisely: the project's shared queue state (`head`, `tail`) is already `volatile`, and GCC guarantees volatile accesses are never reordered relative t
o another `volatile asm` statement - so that ordering is already covered without any clobber
. The "memory" clobber's read, non-redundant job is protecting everything not tagged `volatile` (local variables, buffer payloads, ordinary struct fields) from being hoisted across the
 critical-section boundary, since without it GCC treats the bare `MSR` as touching nothing.
* Confirmed BASEPRI's priority number lives in exactly one macro (`MCP2515_INTERRUPT_PRIORITY_LEVEL`), consumed raw (unshifted) by both the NVIC priority-register write (which applies its own explicit `<< 4` at the point of use) and `__set_basepri()` (which shifts internally) - no duplicated bare literal across the two call sites.

**Problems encountered:**
**1. Bug: wrote raw priority value (0x04) directly into BASEPRI and NVIC_IPRx, unshifted**
Root cause: the STM32F411's NVIC only implements bits [7:4] of each 8-bit priority field; bits [3:0] are hard-wired to read as zero and ignore writes.
Writing 4 (0b00000100) lands the bit in position 2 - inside the discarded low nibble - producing zero actual masking while looking correct in code. Confirmed the exact bit range from ST's PM0214.
Corrected value: 4 << 4 = 0x40. Confirmed both NVIC_IPRx and BASEPRI share the identical bits [7:4] encoding, so the same shifted raw value applies to both - no divergence between the two register writes.
* **2. Bug: set_basepri() always shifted its input << 4, but get_basepri() returned the raw hardware value unshifted**.
It was causing inconsistency and breaking in the save/restore round trip the moment the saved value was fed back into `__set_basepri()` for restoration, since it would be shifted a second time. The bug was initially invisible because the first test case happened to save a value of 0, which shifts to 0 either way. Caught by explicitly tracing a nested scenario with a nonzero outer value (raw level 2, hardware value `0x20`): `__get_basepri()` needed to return `result >> 4` to recover the raw level 2, so that a later `__set_basepri(old)` call would correctly re-derive `0x20` on restore. Verified numerically end to end that the round trip holds under real nesting, not just the zero case.

**Root cause at the register level:**
-

# 2026-09-13

**Morning:**
- Learned about Lock-free vs locked and how protect shared state.
- Started designing (deriving) the "Task communication" project: a generic, struct-based FIFO that moves discrete messages (no raw bytes) between two or more independent contexts on bare metal, with an explicit, provable answer to "why is this safe from races".

**Afternoon:**
- Finished deriving and designing the Task communication task.

**Evening:**
- Finished Thread-safery part of designing.

**Project framing:**
No RTOS exists yet. The "Task communication" for this week has to be the bare-metal ancestor of `xQueueSend`/`xQueueReceive` - a hand-built, struct-based FIFO moving discrete messages between independent execution contexts, with an explicit, provable answer for why each shared field is race-free.

**Scenario selection:**
MPSC (Multiple Producers/Single Consumer): two independent interrupt sources (originally, BMP280 I2C completion + MCP2515 CAN RX) feeding one queue, at different NVIC priorities - a genuinely different problem than SPSC.

**Message struct design:**
* Initially conflated "unique message ID" (sequence number) with "type discriminator" (which producer/payload variant). Corrected: only need a small enum tag, not a unique-per-instance ID.
* Renamed the tag field from "ID" to `producer_type` - avoids collision with CAN's own 11-bit arbitration ID, which is a separate, protocol-level field living inside the payload itself.
* Chose a `union` over a worst-case fixed buffer for the payload - avoids wasting SRAM on the smaller producer's messages.
* Considered and rejected a checksum/verification field - checksums exist to catch bit-flit/drop on a physical transmission line. Memory-to-memory struct writes have no such transit; correct write-before-advance-index ordering already prevents the only real corruption mechanism (a preempting ISR observing an advanced index pointing at a slot that hasn't been populated yet).

**Struct sizing arithmetic:**
* First CAN frame field count was wrong (SIDH, SIDL, EID8, EID0, DLC + 4 data bytes = 8, miscounted). Corrected: SIDH, SIDL, EID8, EID0, DLC + up to 8 data bytes = 13 bytes (MCP2515 has two full RX buffers, DLC max is 8).
* Initially summed union member sizes as if it was a struct (13 + 8 = wrong). Corrected: a union's size is at least its largest member, rounded up tp satisfy the alignment requirement of the strictest member. BMP280 variant contains int32_t/uint32_t (4-byte alignment) - so the 13-byte CAN variant gets padded to 16 bytes (3 bytes trailing padding) to satisfy that 4-byte alignment for the union as a whole.
* Enum storage size: arm-none-eabi-gcc defaults to `-fshort-enums`, shrinking a 2-value enum to 1 byte - an ABI choice, not a universal C guarantee. Noted `__attribute__((packed))` or : uint8_t as ways to pin this explicitly, but judged overkill for a trainee project on one fixed toolchain.
* Field ordering: derived from first principles that placing the largest-alignment member first avoids leading padding - verified with a 3-member hypothetical (1-byte flag + 2-byte field + 16-byte union): union-first ordering gives 20 bytes total; flag-first ordering gives 24 bytes.
* Total message struct: `producer_type`(1 byte) + union (16 bytes) + 3 bytes padding = 20 bytes.

**Queue depth and full/empty:**
* Chose queue depth as a power of two for cheap masked wraparound ((index + 1) & (SIZE - 1)) instead of modulo.
* Power-of-two sizing alone does not resolve full-vs-empty ambiguity (`head == tail` looks identical in both states). Two standard resolutions considered: reserve one slot permanently unusable, or track count separately. Rejected the count field - a count shared and written by two independent ISRs is exactly the single-writer violation already rulled out. Chose the reserved-slot approach: 16-slot array, 15 usable slots, one sacrificed to disambiguate full from empty.

**Priority and BASEPRI reasoning:**
* Derived the asymmetric protection principle: NVIC hardware preemption arbitration is purely priority-based and requires no software help - a currently-running ISR can only be preempted by a strictly more-urgent (numerically smaller) pending exception. So the more-urgent producer's ISR needs zero masking; only the less-urgent producer's ISR needs a BASEPRI-based critical section to protect against the more-urgent one preempting it mid-push.
* Hit a terminology collision on "same or lower priority" in the ARM manula - resolved that "priority" throughout Cortex-M4 documentation means urgency, not the raw numeric value: numerically smaller = more urgent = higher priority in the urgency sense.
* Established BASEPRI masks "at or less urgent than" the value written (>=, not >) - to protect against two priorities simultaneously, BASEPRI must be set to the more urgent (numericall smaller) of the two, not the less urgent one.

**Thread-safety design:**
* Initially concluded `pop()` needed a BASEPRI mask against both producers. Later re-derived from first principles that this was over-specification: `tail` has exactly one writer (`pop()` itself), and any stale read of `head` by a producer during a partial pop only ever yields a conservative decision (reject a push that might have technically succeeded - functionally identical to a genuinely full queue, which the design already handles) - never an unsafe one (corrupting a slot). Same argument mirrored on the empty side: a producer's in-flight write that hasn't yet advanced `head` simply isn't visible to `pop()` yet, which is the correct, safe outcome.
Conclusion: `pop()` needs no BASEPRI regardless of producer count, because the argument depends only on "tail has one writer + every stale reader is restricted to conservative outcomes" - not on how many producers exist.
* Established `volatile` requirements precisely: `head` and `tail` need `volatile` (each is read by a context that didn't write it, and nothing else forces a fresh reload). `buffer[]` itself does not need `volatile` - every access to `buffer[tail]`/`buffer[head]` computes its address from an already-volatile index, creating a data dependency the compiler cannot hoist around; the index's volatile qualifier transitively forces a fresh read of whatever memory it points to. Verified this reasoning also holds for a `memcpy`-based pop implementation, not just plain assignment - `memcpy` is an opaque external call the compiler cannot see into, acting as an additional soft barrier independent of the volatile argument.

**Problems encountered:**
- (None today) etc

**Root cause at the register level:**
-

# 2026-09-12

**Morning:**
- Learned about MSR.
- Learned about ldr r1, =symbol.
- Learned about XMODEM.
- Wrote a Linkedin post about the bootloader project.

**Afternoon:**
- Repeated the ring_buffer topic and fixed volatile issues on head/tail.

**Evening:**
- Learned theory about the Circular buffer.
- Learned about the Queue (FIFO), RTOS-style queue - a FIFO plus task blocking.

**Problems encountered:**
- (None today) etc

**Root cause at the register level:**
-

# 2026-09-11

**Morning:**
- Added new info to the JOURNAL logs for 05.09, 06.09.
- Completed the JOURNAL log for 07.09.
- Started the JOURNAL log for 08.09.
- Completed the JOURNAL logs for 08.09, 09.09 and 10.09. All bootloader-project JOURNAL logs are completed.

**Afternoon:**
- Wrote a README.md for the bootloader project.

**Evening:**

**Problems encountered:**
- (None today) etc

**Root cause at the register level:**
-

# 2026-09-10

**Morning:**
- Finished debugging the bootloader application: found the reason it was not working (I have messed up with the submodules).
- Tested the program on the breadboard.
- Completed the JOURNAL log for 31.08.

**Afternoon:**
- Completed the JOURNAL logs for 01.09 and 03.09.
- Completed the JOURNAL logs for 04.09 and 05.09. 
- In a halfway to complete the logs for 06.09.

**Evening:**

**Problems encountered:**
**1. Bug: Unshifted FLASH_SNB2 Enum value - the real bug that has caused these problems:**

*Symptom, after ruling out the tooling issue:* With a genuinely fresh, healthy debug session, signle-stepping through flash_erase() and continuing past the call to flash_bsy_checking() never reached a breakpoint set immediately after it - a real, reproducible hang, confirmed by testing with a full-speed continue.

*Root cause:*
The direct register inspection at the line setting STRT (FLASH->CR |= (1UL << 16U)) and printing the content of FLASH->CR in binary showed: 1000000011. The bit 0 (PG) and bit 1 (SER) were set simultaneously. 
Traced this back to the FLASH_SNB2 enum value, which still had been defined as bare 0x2 rather than pre-shifted into the SNB field's actual bit position (6:3). Since `sector_num` gets OR'd directly into FLASH->CR at whatever bit position it already holds, an unshifted value of 2 lands on bit 1 (SER) rather than anywhere in the SNB field at all.

*Fix:* Redifined the sector-number enum values with the shift baked in at declaration(FLASH_SNB2 = (2 << 3) and so on), so the value already sits in the correct field position before it's ever ORed into FLASH->CR.

*End-to-end confirmation:*
Then I ran the Pythong script fresh, with no debugger attached, board power-cycled clean. Script printed a clean success message with no NACKs or timeouts along the way. LED on the target board physically started blinking - script reported success and there was an observable hardware behavior.


# 2026-09-09

**Morning:**
- Derived and implemented assembling of 133-byte packet.
- Designed the sending and handling the response stage.
- Implemented the sending and handling the response mechanism.
- Designed and implemented sending the sentinel and waiting for the final confirmation.

**Afternoon:**
- Started testing and debugging + learnt how to run Python programs.
- Continued debugging - hit a core lockup state.

**Evening:**
- Continued debugging - fixed the core lockup state - it was OpenOCD/GDB tooling artifact.

**What was done:**
**Python Host-Side Uploader Script (Part 2):**

*Step 3 - checksum and packet assembly:*
Device side computes covered_sum as a uint16_t - every intermediate addition wraps at 16 bits silently in C. Python integers never wrap on their own.
Confirmed modular arithmetic property (a+b+c) mod N == (((a mod N) + b) mod N + c) mode N holds, meaning masking once at the very end (& 0xFFFF) after summing everything gives an identical result to wrapping after every add on the device - no need to mask per-term.

First checksum attempt used `content[0]` (the file's actual first byte) instead of 0xAA (the protocol's fixed Start_byte constant) - an accidental substitution of the wrong variable that happened to compile without error. Caught by tracing that content[0] never changes across loop iterations while the actual device-side checksum uses the fixed framing byte, not file content. Fix: changed to 0xAA.

Confirmed Python 3's sum() works directl on a bytes object, iterating it as plain int (0-255) with no conversion step.

Packet assembly: bytes([0xAA, 128]) + new_chunk + bytes([high_sum, low_sum, 0xBB]) - needed to learn that bytes only concatenates with another bytes-like object, never a bare int (bytes + int raises TypeError), fixed by wrapping every lone int in bytes([...]).

First version of the packet-building loop build packet fresh every iteration but never appended it anywhere - meant only the last chunk's packet survived past the loop. Same category of bug already caught once with chunks.append(). Fix: added packet.append(packet).

*Stage 4 - send/receive loop with retry semantics:*
Built a byte->function dics (NACK_ACTIONS) mapping device response values to host actions, after reasoning that three of the six response values (UART_NACK_RETRY, UART_NACK_CORRUPTED, UART_NACK_FLASH) all resolve to the identical host action ("resend this packet"), and two others (UART_NACK_ABORT, UART_NACK_OVERFLOW) bith resolve to "stop entirely" - a dict avoided writing the same handling logic three times over in an if/elif chain.

Retry function (retry()) is an empty no-op - since the loop's index only advances on a real ACK, "don't advance" is already the loop's natural behavior for any non-ACK response; the function exists only to be a valid dict entry. Abort function initially planned to return `return None` as its "stop" sentinel - caught before writing it that an empty-bodied Python function implicitly returns None too, meaning the retry function and the abort function would be indistinguishable by return value. Switched the abort sentinel to the string 'abort', a value nothing else in the flow could produce by accident.

Discovered mid-build that a `for i in range(total_chunks)` loop structurally cannot support "resend the same index" - `for` always advances its loop variable every pass, with no mechanism to hold it still. Converted to while j < total_chunks, incrementing `j` only inside the ACK branch.

First full draft of this loop accidentally kept all the Stage-2/Stage-3 chunk-building code (slicing, padding, checksum, packet assembly, `.append()`) sitting inside the same while body as the send/receive logic, reusing the same loop variable `i`/`j` for two conflicting purposes - "which packet to build next" and "which packet index to send/retry". This caused `packets` and `chunks` to grow unboundedly on every retry pass rather than being built once. 
Fix: separated the two loops entirely: a `for i in range(total_chunks)` that builds the complete packets list once, finished before any sending starts, followed by a separate `while j < total_chunks` that only ever reads `packets[j]`.

Host-side timeout-vs-NACK distinction: decided a device-silence timeout needs its own separate counter from the device's own internal retry counters, since the device's counters only exist and increment in response to bytes it actually receives - if the link or device is dead, the device has no idea a host is even trying to talk to it, so nothing on that side is counting anything. 
Chose 2 total attempts (1 initial + 1 retry) before giving up on silence specifically, reasoning that a second attempt has a real chance of recovering from a transient USB-serial hiccupt, but a third attempt after two consecutive silences adds nothing. Timeout counter resets on any response at all - ACK or NACK - since receiving anything at all proves the device is alive; it's specifically the "went completely silent" failure mode being guarded against, not general packet failure.

Several syntax corrections: Python has no `++`/`--` increment operators at all (timeout_counter++ and i++ both invalid - replaced with += 1), and confirmed int.from_bytes on a single byte gives an identical result regardless of the required byte-order argument ('little' vs 'big'), since there's nothing to reorder with only one byte.

*Stage 5 - sentinel packet and final confirmation:*
Sentinel confirmed to be genuinely 2 bytes only (Start_byte, Payload_len = 0) by re-checking the device's own case block - UART_PAYLOAD_LEN sets is_last = 1 and ACKs immediately on reading a zero length, without ever transitioning into the payload-reading state, so nothing else on the wire is expected or consumed for that packet.

Decided the sentinel confirmation should be a single-shot attempt with just a print statement on failure, not the full retry machinery built for real chunks - reasoned that by the time the sentinel is sent, every real chunk has already been successfully flashed; nothing left to corrupt, so the proportional amount of engineering here is much less than for the data-carrying chunks.

First draft called `int.from_bytes(ser.read(1))` directly, feeding the raw read result straight into the int conversion before checking whether it was empty - same emptiness-check-before-conversion issue already caught and fixed earlier in the timeout logic for real chunks. 
Fix: check and then convert - test `if not sentinel_response` first, only call `int.from_bytes` inside the non-empty branch. Also caught a syntax error from an incomplete comparison (`elif sentinel_response != :`) missing its right-hand operand - filled in with 0, maching UART_ACK_OK's real value.

*Final clean-up:*
I removed the `chunks` list entirely once confirmed it was write-only (appended to but never read anywhere in the finished script) and removed an unused fallback lambda in the `NACK_ACTIONS.get()` call, since the enum is closed at values 0-5, 0 is intercepted before the dict lookup ever runs, and 1-5 are all explicitly mapped - meaning `.get()` can never actually return the fallback on real hardware. 

**Application Image confusion:**
I initially misunderstood the entire point of the bootloader/UART transfer - I had assumption that the bootloader's own compiled binary was somehow "the chunks" being passed around, and that packets needed to be constructed by hand from nothing. 
Had to walk back to first principles:
the bootloader and the application are two entirely separate compiled programs, built from separate source trees, separate linker scripts, living at two different flash addresses (bootloader at 0x08000000/sector 0+1, application at 0x08008000/sector 2). The UART transfer's entire purpose is delivering a fresh copy of the application binary into flash at the application's address, without needing a debugger physically attached - the bootloader is the receiving/writing mechanism, not a payload.

I mistakenly ran the bootloader's own program.bin through the transfer at first - traced this by noticing the bootloader's own Makefile wrote to 0x08000000 (matching flash/flash-st targets and the linker script's ORIGIN), confirming that particular .bit was the bootloader itself, not an application payload, and definitely the wrong thing to send since it would try to overwrite the very code currently executing the transfer.

Took previously built (back to the beginning of my bare-metal journey) minimal LED-blink application project specifically as the payload: its own main.c, its own .ld file with ORIGIN = 0x08008000 instead of 0x08000000 (one-line change from the bootloader's linker script), and initially left LENGTH = 512K in that linker script unchanged - recognized this was too generous, since the application only legitimately owns Sector 2 (16KB), and a future application that actually approached that size would silently link fine while the bootloader's own `all_payload_bytes > 16384` runtime check would reject it at transfer time rather than the build catching the mistake earlier.
Fix: changed LENGTH to 16K to match the real sector boundary, so the linker itself would refuse to link an oversized image with a build-time error rather than deferring the failure to runtime.

**Bench test:**
**1. UART_ACK_START handshake bug at the 500ms erase stall:**
*Symptom*: every single script run - regardless of the .bin used - reported an immediate timeout waiting for the very first response byte, even the widened 500ms wait for the newly-added start-of-transfer signal.

Root cause: uart_chunk_receive_protocol()'s original first three lines were flash_erase(FLASH_SNB2), SysTick_Init(...), usart2_init() - it that order. 
flash_erase() calls flash_bsy_checking(), which spins until the sector erase physically completes - up to 500ms worst case for 16 KB sector erase at PSIZE=x32. During that entire window, usart2_init() had not run yet - USART2 was completely unclocked and unconfigured. Any byte arriving on the wire during that time was not buffered anywhere; it simply vanished, since the peripheral receiving it did not exist from the CPU's point of view.

*Fix, part 1:*
Reordered uart_chunk_receive_protocol() to call usart2_init() first, before anything else - confirmed safe since usart2_init() depends only on RCC/GPIOA/USART2 registers, and flash_erase() depends only on FLASH registers; the two touch completely independent peripherals with no ordering dependency between them.

*Fix, part 2:*
Even with USART2 clocked and configured before the erase starts, the erase itself still blocks the CPU for up to 500ms while flash_bsy_checking() spins. A byte arriving during that window would be received into DR by hardware (the peripheral genuinely is listening), but the CPU has no opportunity to read it out before a second byte could arrive and overrun/overwrite the first - since the protocol is fully polled, not interrupt-driven, and the CPU is busy-spinning somewhere else entirely.

Decided the correct fix wasn't a timing guess on the host side (waiting some arbitrary "long enough" delay before sending), but a real handshake: the device sends an explicit "ready now" signal to the host only once the erase has genuinely finished. 
Added a new enum value UART_ACK_START = 6 to UART_HostConfirmation_t, sent unconditionally right after flash_erase() returns (not before - the "safe to send" promise only becomes true once the erase is actually done). Confirmed a distinc value was the right call rather than reusing UART_ACK_OK - collapsing them would make "ready for chunk 0" signal indistinguishable from "chunk N successfully flashed" if ever logged or debugged later.

Deliberately did not add an error-check path around the erase step (no dedicated NACK for erase failure) - I have scoped it as out-of-scope for v1, consistent with the earlier decision to skip exhaustive fault coverage.

Host-side change: I have added a standalone, one-time wait for the UART_ACK_START byte before the main chunk-sending loop even starts, using a deliberately larger timeout (500ms, matching the erase's worst case) rather then reusing the 30ms per-chunk, since 30ms was sized for a completely different wait (post-chunk-transmission response time).

**2. False Lockup:**
*Symptom, after the UART_ACK_START fix was in place:* GDB sessions repeatedly showed me that the core is in a lockup state - `pc: 0xFFFFFFFE`, `msp: 0xFFFFFFFC` - and reading the vector table at `0x08000000` showed erased flash (`0xFFFFFFFF`) even immediately after a `load` command reported successful writes. `hardfault_dump` read all zeros, meaning `HardFault_Handler_C` has genuinely never executed even once - ruling out a real scenario that there was a fault inside a fault (double-fault scenario), since that would still have left the first fault's data written before things went wrong.

*Investigation:*
Confirmed STM32_Programmer_CLI's own verify path (via make flash) read back correct data immediately after writing - meaning real bytes really were landing in flash.
Yet the very next GDB attach, reading the identical addresses, showed erased flash again. Two tools disagreeing about the same physical memory - something was wrong with the debugging session. 

Killed the stale OpenOCD process entirely and started a completely fresh instance after `make flash` had already finished - the very first halt message from that fresh session showed a plausible, real `msp` value and `Handler HardFault` mode, in contrast to every prior garbage reading. 
Re-checking `hardfault_dump` right after a `load` (without an intervening reset) showed large nonsensical numbers - traced this to stale SRAM content from before Reset_Handler had run and zeroed .bss, not a genuine fault report; a reminder that RAM-resident state should never be trusted without a reset first.

A subsequent fresh halt, after a proper reset, finally showed a completely healthy signature: `pc: 0x080001ac` (matching the `load` command's own reported start address) and `msp: 0x20020000` (exactly SRAM_START + SRAM_SIZE, the correct default stack top). Re-reading the vector table in the same clean session showed correct, real values (0x20020000, 0x080001ad with the Thumb bit set) - confirming the firmware, the flash write, and the reordering fix had never been actually broken. Every earlier lockup/garbage reading had been an artifact of a debug session.


**Problems encountered:**
- (None today) etc

**Root cause at the register level:**
-

# 2026-09-08

**Morning:**
- Derived and implemented the error handing in the main() function.
- Built a breadboard circuit for the project. Tested it.
- Fully closed the UART chunk-receive protocol - sentinel acknowledgement.
- Started developing and implementing a host Python script.

**Evening**:
- Continued to developing and implementing the Python host script.

**Problems encountered:**
**1. Bench verification bug:**
Measured resistance across the button while unpowered - it gave a nonsensical 14.7kΩ reading (button open) instead of the expected open circuit (OL).
Why: 14.7 = 4.7 + 10 -> suspiciously exact for a coincidence.
The multimeter's own test current, pushed through the probes while unpowered, was finding an alternate path back through the 4.7kΩ pull-up and whatever else sits on that rail - measuring an unrelated combined circuit path instead of the switch actual open/closed state in isolation. Resistance measurement on a component still wired into a larger circuit is unreliable for exactly this reason.

Correct test: power the board, measure voltage (not resistance) directly across PB13's node and GND, in-circuit. Button open: 3.3V (pulled up cleanly, no path pulling down). Button pressed: 1.8mV (effectively zero, well within noise for shorted to GND).
This is the more faithful test overall, since it checks the exact electrical condition the firmware's GPIOB->IDR read actually depends on, under the real operating power condition, rather than an unpowered measurement vulnerable to picking up unrelated paths.

**What was done:**
**Python Host-Side Uploader Script (Part 1):**
Built from scratch.

*Stage 1 - serial port setup:*
Port /dev/ttyUSB0, baud 115200. First timeout value picked arbitrarily as 0.002s (matching the device's own 2ms inter-byte timeout), but that number answers a different question - the device's 2ms bounds the gap between bytes within a packet on the device side; the host's read() after sending a full packet has to wait through: full packet reception time, checksum computation, and - for a real chunk - a full flash_program() call (unlock, PSIZE set, 32-word write loop with per-word BSY poll).

Worked the actual budget from real numbers: 133 bytes at 115200 baud, 8-N-1 framing = 86.8 µs/byte * 133 = ~11.54ms for transmission alone. Flash programming: datasheet gives 16µs typ / 100µ max per ford at PSIZE = x32, 32 words = up to 3.2ms. Added 3ms generous margin for checksum/state-machine overhead, 1ms for the ACK byte to phisically clear the shift register and arrive. Total: ~20 ms, rounded up with 10ms safety margin -> 30ms final host-side per-chunk timeout.

Decided to hardcode this same 30ms for every chunk including the sentinel - reasoned that using the flash-inclusive timeout for the sentinel (which never calls flash_program) only means waiting a little longer than strictly necessary on that one path, a harmless direction to be wrong in.

*Step 2 - reading and chunking the .bin file:*
open("file.bin", "rb") + .read() to load the whole image into memory at once - no reason to stream incrementally given file size. Chunk count via ceiling-division using pure integer arithmetic: (len(content) + 128 - 1) // 128 - avoided math.ceil on a float division deliberately.

First chunking attempt used content.slice(...), which does not exist as a method on Python bytes objects - corrected to bracket-slice syntax content[i * 128 : i * 128 + 128]. 
Also caught a length-comparison bug: if new_chunk != 128 compares a bytes object to an int, which is always True regardless of actual length - needed len(new_chunk) != 128 instead. And the padding-count calculation was computing from len(content) % 128 (the whole file's remainder) rather than len(new_chunk) (the actual short slice in hand) - happened to produce the right number by coincidence on the true last chunk, but wasn't actually reasoning from the right variable. Fix: padding based on the actual slice length.

Final padding logic: last chunk, if short, gets += (128 - len(new_chunk)) * b'\xff' - padding with 0xFF is provably safe since erased flash is already all-1s (established earlier on the firstware side).

**Root cause at the register level:**
-

# 2026-09-07

**Morning:**
- Wrote a Linkedin post about the ORE/flash-erase discovery - why raw UART streaming is unsafe during flash erase (RXNE never cleared while flash is stalled -> Overrun Error -> protocol desync).
- Finished the jump sequence implementation.
- Started implementing the HardFault_Handler: grasped what should I do and why do I need to do it (theory part).

**Afternoon:**
- Implemented the HardFault_Handler.

**What was done:**
**1. HardFault Handler Implementation:**

*Naked entry stub:*
Assumed at first that ALL vector-table IRQ handlers had to avoid the naked attribute, based on a vague sense that vector table entries needed to be handled specifically. Traced through why that instinct was wrong: the actual deciding factor is not whether a function sits in the vector table, it is whether the handler needs raw pre-prologue access to hardware state and whether it needs a normal exception-return at all. USART2_IRQHandler is correctly not naked - it just reads SR/DR, does bookkeeping, and returns normally via the compiler's ordinary exception-return machinery. HardFault_Handler is different specifically because it needs to inspect the stacked frame before anything (including a compiled prologue) touches the stack, and because the bare-bones design never returns at all - it halts.

Wrote the naked stub: tests bit 2 of LR (EXC_RETURN) via tst lr, #4 and an ite eq conditional pair, selects MSP or PSP into r0 accordingly, tail-branches into a plain C function (HardFault_Handler_C) with that pointer as the argument.

*Capture destination:*
First attempt discarded everything - first pass at HardFault_Handler_C pulled all the right fields (faultStackedRegs[6] for PC, CFSR from its address) but cast every one of them to (void) and discarded them - nothing was actually written anywhere. Caught this by going back to the earlier conclusion that local variables have no guaranteed lifetime once sitting in the halt loop, especially at higher optimization levels - marking them volatile locally doesn't fix that, volatile only prevents the compiler eliminating a read/write, it does nothing to guarantee the storage location survives past the function's own frame.

Fix: built a proper global struct (static, not local) with fields for PC, R0-R3, R12, LR, xPSR, CFSR, HFSR, MMFAR, BFAR, plus explicit boolean validity flags (mmfar_valid, bfar_valid) and hfsr_forced, all marked volatile so the optimizer can never treat the writes as dead stores just because nothing in the C abstract machine reads them back.

**Problems encountered:**
**1. Register naming bug - MMAR vs MMFAR:**
Initially named a struct field MMAR, based on a table header in the reference doc.
Checked the actual descriptive paragraph in the same document and confirmed the correct name is MMFAR. Corrected the field.

**2. bkpt #0 hazard:**
Original halt-loop implementation included bkpt #0 before the infinite loop, intended to force a debugger break. Traced what BKPT actually does with no debugger attached (DHCSR's halting-debug-enable and monitor-debug-enable bits both clear, which is the normal state of any deployed board not connected to SWD): it generates a HardFault, not a silent no-op. Since this instruction would executre while already inside HardFault_Handler, at priority -1, with the original fault never having returned - this is exactly the "fault escalation with nowhere to go" condition that leads to Lockup, the same chain derived during the bootloader's SP-validation design. Removed bkpt #0 entirely - the bare while(1) already gives full debugger inspection capability (breakpoint on the loop line, or just halt manually) without ever risking Lockup on hardware with no debugger attached.

**Root cause at the register level:**
-

# 2026-09-06

**Morning:**
- Continued implementing and debugging the UART chunk-receive protocol in the bootloader project.
- Incorporated the retry logic and ACK/NACK to the host from the bootloader.

**Afternoon:**
- Finished implementing the UART chunk-receive protocol in the bootloader project.
- Developed (designed) the jump function (sequence).

**What was done:**
**Retry mechanism:**

**Bug 1:** 
On timeout, incremented a retry counter and reset the SysTick start time, but never reset chunk_state or payload_index back to the start of the packet. This meant the receiver just kept waiting for the exact same byte position it was already stuck on, up to 3 times, before aborting - not the "3 full chunk re-attempts" I'd actually designed.
Also: no NACK was ever sent on timeout, so the host had no signal a stall occurred.

Fix: added a did_retry_hit flag that, when set, resets chunk_state = UART_START_BYTE and payload_index = 0, sends a NACK, and loops back to wait for a completely fresh packet.

**Bug 2:**
After adding the did_retry_hit reset in UART_RECEPTION, the corresponding handling in UART_CHECKING set reception_state = UART_CHECKING (should have been UART_RECEPTION) before continuing - this meant the next outer_loop iteration landed straight back into UART_CHECKING, re-evaluating stale data from before the timeout, without ever going back to wait for a new byte. 

Fix: set reception_state = UART_RECEPTION in that branch instead.

**Bug 3:**
The checksum-corruption path (is_corrupted) had the identical missing-reset bug - set the flag, sent the NACK, but never reset reception_state back to UART_RECEPTION before continuing, causing it to loop forever re-checking the same stale packet and sending the same NACK repeatedly with no change to receive anything new.

**Bug 4:**
is_corrupted was a permament one-way flag, never cleared on a subsequent successful retry. If chunk 3 failed once, then succeeded on retry, and the transfer completed normally afterward, the function would still return UART_CORRUPTED at the end - even though the transfer actually succeeded. 
Same root pattern as the SER leftover bug in the flash routine: that was true once, read later as if still current.

Fix: cleared is_corrupted (via a corrupted_counter reset) the moment a chunk succeeds cleanly.

**Bug 5:**
Checksum failures had no bound at all - only the timeout path had a 3-strike budget. If the link was simply noisy and every retransmission of a chunk also failed its checksum, this would loop forever with no terminal state - an unbounded loop, exactly the "no bus hangs" criterion violation.

Fix: gave corruption its own independently bounded 3-strike counter, structurally mirroring the timeout retry logic.

**Bug 6:**
flash_program()'s FLASH_ERROR return was completely unhandled - no flag set, nothing. If a chunk's checksum passed but the actual flash write failed, and the transfer otherwise completed to the sentinel, the function would return UART_OK - the caller would believe the whole image was written correctly when one chunk had silently failed to program. 

Fix: added a dedicated error_counter with its own 3-strike bounded retry, sending UART_NACK_FLASH and looping back for a resend on transient failures, escalating to is_flash_error/break after 3 failures.

**Bug 7:**
Even after all retry paths were correctly bounded and reset, the flash-result success branch (FLASH_OK) never advanced reception_state back to UART_RECEPTION either. 
Trace: on a successful flash write, execution fell through to the bottom of UART_CHECKING with reception_state still stuck at UART_CHECKING - the next outer iteration would land straight back into UART_CHECKING and reprogram the exact same chunk at the exact same address indefinitely, never moving on to receive chunk 2. 

Fix: added the same reception_state = UART_RECEPTION; payload_index = 0; continue; pattern to the success branch as well.

**main() control flow - two-branch boot logic:**

*First pass:*
GPIO check happened, but the "stay in bootloader" branch was an empty else block - uart_chunk_receive_protocol() was never actually called anywhere in main(). Same for the SP-validation-failure case inside the jump branch - recognized in a comment but there was no code for it.

*What should happen in each branch:*
- For the "button held" branch: decided a successful reflash (UART_OK) should immediately attempt execute_user_application() - treating a successful flash as "try booting it now" rather than requiring a manual reset - for better user experience.
All four failure outcomes (overflow, retries, corrupted, flash-error) collapse to the same response: loop back and wait for another attempt, no special handling needed per-outcome, since uart_chunk_receive protocol() already re-erases the sector at its own entry point on every call regardless of why the previous attempt failed.

For the SP-validation-failure: initially unclear whether a second, separate handling was needed for UART_OK there. Traced the actual control flow and found it was already structurally correct without any extra code - logic_state is captured once before the loop and never changes, so on the branch where SP validation failed and uart_chunk_receive_protocol() got called, the next iteration of the outer while(1) naturally lands back in the same if(logic_state) branch and calls execute_user_application() again automatically. If the reflash succeeded, SP validation now passes and the jump happens; if it failed, SP validation fails again and the process repeats. No switch statement needed - the fixed value of logic_state across loop iterations gave the retry semantics for free.

The "button held" branch had no equivalent mechanism, since logic_state is permanently false in that branch and never triggers execute_user_application() on its own - required an explicit call added: 
if (uart_chunk_receive_protocol() == UART_OK) {
execute_user_application();
}

**Problems encountered:**
- **Bug: chunks_received 0ff-by-N across retries:**
Once every retry path was correctly resetting state and looping back to receive a fresh copy of the same chunk, a new bug surfaced: chunks_received was incremented unconditionally inside UART_END_BYTE - meaning a chunk that failed and got reset would increment the counter twice (once per attempt), even though only one of those attempts ever succeeded. This meant flash_program's address computation, which relies on chunks_received to determine which 128-byte slot in flash to write to, would drift forward by one slot for every retry anywhere in the transfer - silently overwriting the wrong flash addresses.

Fix: decremented chunks_received in every branch that causes a full chunk resend after the increment already happened - corrupted-checksum, flash-error, and overflow branches, all of which only execute after UART_END_BYTE had already run for that attempt.

One decrement was wrong, though: applying the same fix to the did_retry_hit (timeout) branch. Traced carefully: timeout fires from inside the byte-wait loop, which by construction always happens before UART_END_BYTE had run for that attempt - meaning the increment never happened in the first place for a timed-out attempt. Decrementing there would incorrectly subtract from a counter that was never incremented for that specific failure, causing the next successful chunk to land one slot too early, overwriting the previous chunk's already-correct data. Removed the decrement from that one branch specifically.

Applied the same "was an increment ever real for this attempt" check to the terminal is_retries about branch - concluded no decrement was needed there either, for two independent reasons: no increment ever happened (same structural reason as did_retry_hit, since is_retries also fires from inside the byte-wait loop before UART_END_BYTE), and the function is about to return and break out of the loop entirely regardless, so chunks_received's value is dead the instant the function returns.

- **Bug: 16 KB overflow boundary:**
Original check was all_payload_bytes >= 16384. 16384 bytes is exactly 128 full 128-byte chunks - the maximum legal image size that exactly fills Sector 2, a legitimate, correct-size transfer, not an overflow condition. The >= check would reject the 128th chunk - the one that exactly and correctly fills the sector - as an overflow error even though nothing illegal happened. Fixed to > 16384, which only trips on chunk 129 and beyond.

Decided that once overflow trips, the outer loop should break immediately (send UART_NACK_OVERFLOW, abort) rather than continuing to silently drain and discard incoming bytes - matches the same immediate-terminal treatment as retries-exhausted and corruption-exhausted, adn gives the host an actual signal instead of leaving it sending into silence.

- **The most significant late-stage bug - ACK missing on the success path:**
For a long stretch, the success path (checksum passes, flash_program succeeds) sent nothing back to the host at all. Given the entire protocol is built around the host blocking on a response before sending the next chunk, this meant a working transfer would just silently stall from the host's perspective after every single chunk. 

Fix: added the ACK send - but only after flash_program's actual return value confirms the write succeeded, not right after the checksum passes. Originally the ACK was being sent before flash_program ran at all, which meant the host could be told "success" while the flash write itself hadn't happened yet or has failed - checksum only proves the bytes arrived over UART intack, it says nothing about whether the write to flash succeeded.

*Sentinel ACK placement:*
Needed one final ACK after the sentinel packet arrives, so the host has positive proof the bootloader reached a clean end-of-transfer state (as opposed to trusting silently that everything worked). Placed the ACK inside UART_PAYLOAD_LEN, right where is_last gets set - not after the loop exits - because several other exit paths (retries exhausted, overflow, corruption exhausted) also cause the loop to end without the sentinel ever arriving, and an ACK placed after the loop would incorrectly fire on those paths too.

*Return type built:*
UART_ChunkReceive_ReturnTypes_t with UART_OK, UART_OVERFLOW_ABORT, UART_RETRIES_ABORT, UART_CORRUPTED, UART_FLASH_ERROR. Originally included a combined UART_OVERFLOW_RETRIES_ABORT state for when both overflow and retry-exhaustion could theoretically both be true - removed once overflow was changed to immediately break the loop, since after that change neither condition can survive to interact with the other in a later chunk.

**Root cause at the register level:**
-

# 2026-09-05

**Morning:**
- Learned about why does a bootloader exist and a usage of bootloaders in automotive industry.
- Finished developing (designing) the UART chunk-receive protocol.
- Designed the GPIO-pin check.

**Evening:**
- Implemented the GPIO-pin check.
- Mid-way implementing the UART chunk-receive protocol.

**Problems encountered:**
**1. Byte-to-word reconstruction:**
First attempt: `uint8_t array[4] = {payload[0..3]}; uint32_t word = *(uint32_t*)array;`

Two separate problems with this, both caught before writing it into the real function:
* Alignment isn't guaranteed by the language - uint8_t only requires 1-byte alignment, nothing forces a local array onto a 4-byte boundary, and Cortex-M4's unaligned-access behavior depends on the UNALIGN_TRP bit in SCB->CCR, which I had not checked.
* Strict-aliasing violation - reinterpreting a uint8_t[4] through a uint32t* is accessing memory through a pointer type that doesn't match its effective type. Undefined at the language level, independent of hardware, and exactly the calss of pointer conversion MISRA restricts.

Decided against memcpy() as well, on a personal consistency preference - I already do manual bit-shift reconstruction in other projects: word = payload[0] | (payload[1] << 8) | (payload[2] << 16) | (payload[3] << 24). Cortex-M4 is little-endian, so the byte that arrived first (payload[0]) naturally ends up as the LSB - no manual reordering needed, just correct shift positions.

**Bug: Address arithmetic bug:**
flash_program((FLASH_SECTOR2 * (32 * (chunks_received - 1))) + 1, ...) - multiplying an address by a chunk-derived number produces an arbitrary, meaningless value; addresses only make sense with offsets added, never multiplied.
Also noticed: 32 is the word count per chunk, not the byte count - using it directly as a byte offset would have silently computed an offset 4x too small, causing chunk 2 to overwrite chunk 1 instead of landing after it.

Fix: FLASH_SECTOR2 + 128 * (chunks_received - 1) - 128 bytes per chunk, added as an offset to the fixed base address, correctly landing each chunk sequentially.


**UART Chunk-Receive protocol design and implementation:**

*Packet layout:*
Start_byte(1) -> payload_len(1) -> payload[128] -> checksum (16-bit additive, big-endian: high byte, then low byte) -> end_byte (1). Total: 133 bytes per chunk.

Chose additive checksum over CRC deliberately - simpler arithmetic, acceptable blind spot (insensitive to byte reordering and certain paired bit-flips) for a short physical UART link with mostly single-bit/burst noise. Documented explicitly that this is a known limitation, not an oversight - CRC upgrade is legitimate future scope.

Payload_len kept as a meaningful field (not redundant with the fixed 128-byte wire size) - it tells the bootloader how many of the 128 bytes are real image data versus 0xFF padding on the final chunk. Padding with 0xFF up to a 4-byte multiple is provably safe: erased flash is all-1s, and writing 1-bits onto already-erased flash changes nothing electrically - confirmed against the manual's own note that changing bits from 1 -> 0 requires an erase, but writing 1 onto 1 requires nothing.

End_byte kept deliberately as a resync sanity check, and for future-proofing if payload size ever becomes dynamic instead of fixed.

*Sentinel packet:*
Payload_len = 0 signals end-of-transfer. Confirmed against my own state machine: UART_PAYLOAD_LEN case checks payload_len == 0, sets is_last = 1 immediately, never proceeds to read payload/checksum/end_byte for that packet - so the sentinel really is only 2 bytes on the wire (Start_byte + Payload_len = 0), not a full 133-byte packet with dummy filler.

*Reception mechanism:*
Polling loop, not interrupt-driven. Justified from the actual timing: the protocol is strictly half-duplex request/response (host sends chunk, waits, bootloader ACKs/NACKs, host sends next) - the bootloader has nothing else to do while waiting, so a blocking poll loop is simpler and just as correct as interrupts here.

*Inter-byte timeout derivation:*
Baud rate 115200, 8-N-1 framing = 10 bit-frames per byte = 86.8 µs per byte on the wire. Wanted roughly 5x margin over that (not too tight, not too loose) = ~434 µs.
But SysTick resolution is 1ms per tick, and a 1-tick countdown has a real hazard: if the start measurement lands one cycle before the tick boundary, the "1 tick" timeout can fire after almost no real time has elapsed at all. Minimum safe value is 2 ticks (2ms), guaranteeing at least 1 full tick of real margin regardless of phase alignment. 2ms against a required 434µs margin is actually a ~23x margin, not 5x - but the binding constraint became tick resolution, not the original margin target. No cost to this looseness in the happy path - timeout value only affects failure-detection latency, never throughput, since every real byte arrives well within 86.8µs and reloads the countdown long before it could expire.

Chose inter-byte timeout (resets on every byte arrival) over a whole-chunk fixed deadline - a whole-chunk deadline sized around the flash-timing budget would false-fail a slow-but-steady host (e.g. 128 bytes at 50ms gaps = 6.4s total, failing every chunk even on a healthy link). Inter-byte timeout only fires on a genuine stall, regardless of how slowly the rest of the chunk trickles in.

**GPIO Boot-Trigger:**

*Pin/resistor:*
PB13, chosen because it's unused by any other driver in the project. External pull-up used exclusively (consistent with never using internal PUPDR in any project) - originally planned 5kΩ, switched to 4.7kΩ once that's what was actually on hand (as I found out, 5kΩ is not even a standard resistor value). 4.7kΩ is the closer standard part anyway, and exact resistance does not actually matter for a clean digital logic read.

*Polarity decision:*
Button open -> pin reads 1 (via external pull-up to VDD) -> jump to application. Button held -> pin reads 0 (shorted to GND) -> stay in bootloader.
Chose this deliberately as the safer default: a dead battery, unpressed button, or normal power-up never accidentally strands the device in bootloader mode - deliberate action is required to enter the exceptional path, not the normal one.

*Debounce:*
Worked out the actual settle-time math rather than assuming a delay was needed. 
At 16MHz HSI, 1 cycle = 62.5ns. Worst case bounce settle time ~9ms = 144 000 cycles. But this number assumes the button press and MCU reset happen at the exact same instant, which they never do in practice - the user is holding the button down well before or during reset, contacts settle within the first few ms, and the user continues holding for hundreds of ms to seconds. By the time Reset_Handler finishes zeroing .bss, copying .data, and main() reaches the actual GPIO read (2-3 instructions), the button has already been in a steady settle state for far longer than the bounce window. No debounce delay needed - confirmed by tracing actual timescales rather than assuming a guard was required.

**Root cause at the register level:**
-

# 2026-09-04

**Morning:**
- Finished debugging the Flash program and erase functions.
- Implemented the Flash error checking function.
- Started design the UART chunk-receive protocol: chunk size, framing - what a single packet actually does need to contain.
- Learned about read and write directly from/to a specific hardware memory address (`*(uint32_t*)(addresses[i])`).

**Evening:**
- Continued to design the UART chunk-receive protocol. Almost done: there is still ongoing SysTick timeout derivation.

**Problems encountered:**

**Bug 1: sector number written to FLASH_CR without shifting:**
FLASH->CR |= sector_num; - cleared bits 6:3 for SNB right above this line, but then ORed sector_number straight in with no shift. A sector_num of 2 landed in bits 1:0, colliding with SER/MER bits instead of the actual SNB field.

Fix: pre-shift the sector values inside the enum itself instead of shifting at the call site - FLASH_SNB 2 = (2 << 3) etc. Bare |= now places the value correctly and the enum prevents anyone from passing an unshifted raw number by mistake.

**Bug 2: BSY not checked on function entry:**
Neither flash_program() nor flash_erase() checked BSY before touching FLASH_CR, only after. Traced through my actual call pattern: both functions poll BSY to 0 internally before returning, so entering either function fresh with BSY=1 isn't reachable as long as nothing else (no ISR) ever touches FLASH_CR concurrently. Confirmed the UART RX path never touches flash registers at all - single-writer architecture holds. BSY pre-check is legitimately dead code given this and was skipped.

**Bug 3: PSIZE never set inside flash_erase():**
flash_program() explicitly sets PSIZE = 10 (x32) every call. flash_erase() never touched PSIZE at all. FLASH_CR resets with PSIZE = 00 (x8) - it only becomes x32 once flash_program() has actually executed once. In my actual call order (erase Sector 2, then program it chunk by chunk), PSIZE was still 0 at the moment the very first erase set STRT. 16 KB sector erase at PSIZE = x8 is max 800ms - busts straight through the 500ms +  margin timeout I'd already derived for the host side.

Fix: added the PSIZE = 10 write inside flash_erase(), before STRT, so the 500ms budget (not 800ms) actually governs the timing.

**Bug 4: leftover SER bit not cleared after erase completed**
flash_program() correctly clears PG after the write loop. flash_erase() cleared STRT after BSY dropped but never cleared SER (bit 1) - the bit that activates sector-erase mode in the first place. After flash_erase() returns, SER is still 1 in FLASH_CR. The very next call is flash_program(), which sets PG=1 without SER ever being cleared.

Traced whether this is a live simultaneous-request hazard or just stale leftover state: the erase has already physically finished by the time the program call starts - SER=1 at that point is not a real "erase and program requested at the same time" situation, it's justa control register that was never correctly reset. PGSERR's actual trigger condition ("write access performed while control register not correctly configured") fits this exactly.

Fix: added FLASH->CR &= ~(1UL << 1U); to cear SER right after the STRT clear, before the function returns.

**Bug 5: error flags never checked after operations:**
Both flash_program() and flash_erase() polled BSY to 0 and returned - never read FLASH_SR for ony of the 5 unconditional error flags. Silent success/failure either way.

Resolved that error bits are guaranteed valid the instant BSY clears - no dependency on PG/STRT still being set - so the check belongs after PG/STRT are cleared, when no program or erase operation is still possible. Both functions now have typed return values (FLASH_OK/FLASH_ERROR) and call a shared flash_error_checking() function after clearing their respective control bits.

**Bug 6: flash_program's parameter shape mismatch**
flash_program(uint32_t * addresses, uint32_t * data, uint32_t len) assumed a caller would hand it a pre-built array of individual word addresses. In practice I only ever have one base address per chunk, with every subsequent word address entirely derivable (base, base + 4, base + 8 ...). There was no reason to force the caller to build an address array when the pattern is fully predictable.

Fix: changed signature to flash_program(uint32_t address_base, uint32_t data, uint32_t len), computing each word's target address inside the loop as address_base + (i * 4), case through volatile uint32_t to prevent the compiler from reordering or eliding the writes.

**Root cause at the register level:**
-

# 2026-09-03

**Morning:**
- Finished designing the bootloader.
- Implemented the FLASH register map struct, the address define macro and the useful Flash enums.
- Wrote a Linkedin post about the pre-work I have had before even touching the bootloader development.

**Evening:**
- Implemented the Program and Erase Flash functions and debugging them.

**What was done:**
**1. Bootloader design:**

*Partition finalized:*
Bootloader = Sector 0 + 1 (32 KB), application = sector 2 + starting at 0x08008000.

*Boot trigger:*
GPIO pin read at reset. RTC_BKPxR (backup registers, requiring DBP unlock in PWR_CR) deferred - unnecessary complexity for v1.

*Protocol and why raw streaming is unsafe:*
During flash erase or programming, instruction fetches from flash stall. Sector erase time - 16 KB sector max 500 ms. During that 500 ms window, the bootloader's own UART ISR code (sitting in flash) cannot be fetched. Incoming UART bytes arrive with nothing pulling them from DR. RXNE stays set. Next byte arrives before DR is read - RXNE still set when new data arrives in shift register. ORE (Overrun Error) asserts. The incoming byte is lost. Protocol desynchnorizes.

Fixed-chunk ACK/NACK protocol solves this perfectly: host sends one chunk, waits for ACK before the next. Host timeout must exceed max erase time + max program time with margin - a too-short host timeout causes retransmission into a deaf bootloader, ORE, desync.

*Flash unlock sequence:*
* Write KEY1 (0x45670123) and then KEY2 (0xCDEF89AB) to FLASH_KEYR.
* Check that LOCK bit (bit 31) of FLASH_CR reads 0 to confirm unlock. 
Any wrong key or wrong order re-locks and sets an error flag.

*Erase sequence:*
* Poll BSY (bit 16 FLASH_SR).
* Set SER (bit 1 FLASH_CR).
* Write SNB`[3:0]` (bits 6:3 FLASH_CR) with target sector number.
* Set STRT (bit 16 FLASH_CR).
* Poll BSY until clear.
* Check error flags.

*Program sequence:*
* Poll BSY.
* Set PG (bit 0 FLASH_CR).
* Set PSIZE = 10 (bit 9:8 FLASH_CR) = 32-bit parallelism - legal at VDD = 3.3V (minimum 2.7V).
* Write 32-bit word to target flash address.
* Poll BSY.
* Check error flags.
* Repeat for each word in chunk.
* After last word confirmed - clear PG.
* PG is held across the entire word-write loop - no window where a write happens with PG deasserted.

*5 unconditional bits of FLASH_SR error flags:*
WRPERR (bit 4), PGAERR (bit 5), PGPERR (bit 6), PGSERR (bit 7), RDERR (bit 8). All set regardless of interrupt enable state.

OPERR (bit 1) and EOP (bit 0) are gated by ERRIE and EOPIE respectively - excluded from the error-check list.

*Application validation before jump:*
SP range (0x20000000 - 0x2001FFFF) + alignment (bits 2:0 = 000) only. No image CRC.

*Jump sequence:* 
Validate SP -> MSR MSP word0 -> write SCB_VTOR to 0x08008000 ->branch to word1 (Reset_Handler address from vector table[1]).

**Problems encountered:**
- (None today) etc

**Root cause at the register level:**
-

# 2026-09-02

**Morning:**
- Learned about LDR and STR.
- Learned about MSP and PSP as well as their differences and PSP in RTOS.
- Theory is finally almost over (the last thing is SP and PC). The designing of the bootloader is next.

**Evening:**
- Learned about SP and PC.
- Started designing the bootloader.

**Problems encountered:**
- (None today) etc

**Root cause at the register level:**
-

# 2026-09-01

**Morning:**
- Finished the stack pointer validation.
- Learned the Stack Pointer Alignment.
- Learned about naked function attribute (`__attribute__((naked))`).
- Learned about the C function prologue and epilogue.
- Learned about the naked function vs normal C function.
- Started learning and deriving the Bare-bones HardFault handler (register dump on fault, halt).

**Evening:**
- Repeated the Full Descending stack model.
- Finished working on the bare-bones HardFult handler (re-read of the last derivations is needed).

**What was done:**
**1. Bare-Bones HardFault Handler:**

*What was studied:*
On exception entry, hardware auto-stacks 8 words to whichever stack was active: R0, R1, R2, R3, R12, LR, PC, xPSR in fixed order. The stacked PC is the faulting instruction address - the most useful diagnostic piece.

*Why a plain C function is not enough:*
A C function generates a compiler-produced prologue before the first line of user code runs - pushes R4-R11, may adjust SP for locals. By the time the C code's first line executes, SP has moved past the hardware-stacked frame. No register or variable in C scope automatically equals "the hardware-stacked frame".

*Correct architecture:*
Naked asm stub (GCC `__attribute__((naked))`) as the actual HardFault_Handler symbol. Naked instructs the compiler to emit zero prologue/epilogue - the first instruction executes with SP exactly where hardware left it.
The naked function must be written entirely in basic inline assembly. From there, a tail-call into a real C function passes the resolved frame pointer as an argument - separating raw hardware context capture (asm, environment fully controlled) from complex diagnostic C logic.

*MSP vs PSP resolution:*
On exception entry, LR is loaded with EXC_RETURN. Bit 2: 0 = exception taken from MSP, 1 = exception taken from PSP. Currently (no RTOS) only MSP exists - but the bit-2 check is one TST/branch in asm already being written by hand. 
Skipping it hardcodes it to "always MSP" - the moment FreeRTOS gives tasks their own PSP and one hits a fault, the handler reads the wrong stack frame silently. No fault, no indication, just wrong PC/LR/xPSR printed with no attribution trail. 

*Fault status registers:*
* CFSR at 0xE000ED28: MMFSR[7:0], BFSR[15:8], UFSR[31:16]. Some bits are write-1-to-clear - read and save immediately on entry.
* HFSR at 0xE000ED2C: bit 30 FORCED - set when a configurable-priority fault (BusFault, MemManage, etc) escalated to HardFault because it was disabled or lower priority. If FORCED = 1, CFSR must be read for the real cause - HFSR alone won't tell you.
* MMFAR at 0xE000ED34 and BFAR at 0xE000ED38: faulting data address. Only valid if MMARVALID/BFARVALID in CFSR is set.

*No interrupt masking needed in the handler:*
HardFault sits at priority -1 - only NMI (-2) and Reset can preempt it. Every configurable interrupt, including SysTick, cannot fire while inside HardFault_Handler. The captured data cannot be clobbered by another interrupt.

*Capture destination - fixed global struct:*
We cannot leave the frame pointer in a register and let GDB walk the stack if we are using -O2 compiler optimization: it produces liveness analysis, register allocation, and dead code elimination - all of this gives no guarantee the pointer survives in a predictable register once it is no longer needed for computation - especially once sitting in a halt loop where the compiler may see it as dead.
The solution for this is a named global struct, written once by the C handler before entering the halt loop. It is readable by GDB by fixed address regardless of optimization lever or of debug symbol resolution.

**Problems encountered:**
- (None today) etc

**Root cause at the register level:**
-

# 2026-08-31

**Morning:**
- Learned about the vector table relocation - SCB_VTOR register, why the application's vector table must be at a known offset. Designed it for the upcoming bootloader application.
- Started learning about the flash sector layouts for the upcoming bootloader application.

**Evening:**
- Finished learning about the flash sector layouts.
- Started working on stack pointer validation and why first word of application vector table must be a valid SRAM address before jumping.

**What was done:**
**1. SCB_VTOR - Vector Table Relocation**
*What was studied:*

SCB_VTOR lives at 0xE000ED08 (SCB base 0xE000ED00 + offset 0x08), reset value 0x00000000. TBLOFF field is bits [29:9] on STM32F411 - this is the vendor-specific value from PM0214, not the generic ARMv7-M doc which gives [31:7]. The difference exists because the F411 has ~98 total vector entries (82 external IRQs + 16 core exceptions), rounded up to 128 words = 512 bytes = 0x200 minimum alignment, which forces bits [8:0] to reserved-zero. The generic doc gives the formula; PM0214 gives the already-computed device-specific answer.

On exception entry, the NVIC performs a direct hardware memory read:`handler_address = *(VTOR + 4 * exception_number)`. No software dispatch, no checking - pure fixed-formula fetch. If VTOR points somewhere wrong, the CPU fetches garbage and jumps there with interrupts live.

*Without a bootloader - no need to write VTOR explicitly:*
At reset VTOR = 0x00000000. The boot alias (controller by BOOT pins) maps flash at 0x08000000 to also appear at 0x00000000 bit for bit. Word 0x00000000 = word 0x08000000 (`_estack`). Word 0x00000004 = word 0x08000004 (Reset_Handler). All subsequent NVIC lookups at VTOR + IRQn * 4 correctly resolve to the .isr_vector in flash. No explicit VTOR write needed - the alias makes the reset value functionally correct.

*With a bootloader - VTOR becomes load-bearing:*
If the bootloader lives at 0x08000000 and the application at 0x08008000, VTOR is still 0x00000000 (pointing at the bootloader's vector table via the alias) when the application starts running. If the application enables any interrupt without first writing VTOR to 0x08008000, the NVIC fetches the vector from the bootloader's table - not the application's.

Two failure modes depending on what the bootloader put in that slot:
* Bootloader has a Default_Handler (infinite loop `b Infinite_Loop`) for that IRQ: the application's interrupt flag is never cleared, the line stays asserted, the CPU re-enters the bootloader's Default_Handler endlessly. Main loop freezes, no HardFault raised, completely silent.
* Bootloader has a real handler for the same peripheral (e.g. USARTS for its own firmware update protocol): the CPU jumps to valid, correctly-aligned Thumb code - no fault at all. But it executes in the wrong context: reads DR/RDR (clearing RXNE the application was waiting on), may write bytes to the TX line with bootloader framing, may reprogram baud rate or parity bits, may corrupt application RAM if the linked maps overlap. No fault flag, no wrong PC visible in a debugger, just silent state corruption that manifests randomly elsewhere.

*Alignment check of 0x08008000:*
0x08008000 = 0b1000000000000100000000000000 ... bits [8:0] = 00000000. All zero - satisfies the reserved-zero requirement. Legal to load into TBLOFF.

*Lesson learned:*
VTOR much be written in the application's early startup, before any interrupt is unmasked, to the application's own vector table base. The ordering constraint: validate the application image first (while nothing is committed), then write VTOR, then unmask interrupts. If anything goes wrong after VTOR is written, reverting it while running on a potentially corrupted or mismatched stack is not safe - the window between the VTOR write and a correctly-running application is one where the system is in a partially-committed state.

**2. Flash Sector Layout - STM32F411 Partition Decision:**
*What was studied:*

Asymmetric sector layout:
* Sectors 0-3: 16 KB
* Sector 4: 64 KB
* Sectrs 5-7: 128 KB each

The layout is intentionally asymmetric - small sectors at the bottom give fine-grained boundary options for bootloader/config partitions. Flash erase is issued via FLASH_CR with SNB[3:0] selecting the sector. There is no sub-sector erase - minimum erase granularity is one full sector. This, not VTOR's 512-byte alignment, is the binding constraint on partition boundaries.

*Partition decision:*
* Bootloader: Sector 0 + Sector 1 = 32 KB. 32 KB gives room for a flash-write driver, CRC/checksum verification, and a minimal UART comms protocol without being cramped.
* Application: Sector 2 onward, starting at 0x08008000.

Both 0x08004000 and 0x08008000 land exactly on sector boundaries - neither is mid-sector. VTOR alignment (512 bytes, bits [8:0] = 0) is looser than what flash geometry already forces - it drops out as a non-issue.

*Self-update decision:*
Self-update capability (bootloader rewriting its own flash sector while running from it) is out of scope for v1. The bootloader is flash-once-via-SWD.
Consequence: no RAM-resident erase/program routine needed. If the bootloader ever issued a sector erase against its own sector while executing from it, the CPU would be fetching  instructions from flash mid-erase - not "risky", architecturally undefined. That's the same structural reason .data exists: code that must remain stable while flash is unstable must not be in flash at the moment. Deferred with explicit TODO in README.

**3. Stack Pointer Validation Before Application Jump:**
*What was studied:*

A bootloader jumping to an application is not a hardware reset. The CPU is already running. The hardware's automatic word-0/word-1 load (MSP from vector table[0], PC from vector table[1]) happened once at reset for the bootloader - it does not happen again. The bootloader must manually replicate that behavior: read the application's vector table word 0, load it into MSP explicitly (MSR MSP instruction), then branch to word 1 (Reset_Handler address).

*Why validate word 0 before trusting it:*

Word 0 is just data sitting in flash at the application's sector base. If the application was never flashed, the sector is is erased state - that means every bit 1, value 0xFFFFFFFF. If flashing was interrupted or used the wrong offset, it could be anything. The valid range for a legitimate `_estack` on this part: SRAM1 spans for 128 KB from 0x20000000 to 0x2001FFFF. Any value outside that window is invalid.

*Failure mode if the validation is skipped:*

MSR MSP with word0 = 0xFFFFFFFF: this is a core-register write, not a bus transaction. MSP is now 0xFFFFFFFF.

Branch to word1 (also 0xFFFFFFFF on an erased sector): CPU attempts instruction fetch from 0xFFFFFFFF - but no memory mapped there. Bus matrix returns a BusFault. BusFault is not separately enabled, so it escalates directly to HardFault.

HardFault entry on the other hand attempts auto-stacking: 8 registers pushed to MSP = 0xFFFFFFFF. Stack write targets 0xFFFFFFFF - 0x20 = 0xFFFFFFDR which is also unmapped. A fault during the stacking phase of another fault's entry with no valid stack = Lockup state. CPU halts instruction execution entirely. Only external reset or debugger intervention can recover it. There is no watchdog recovery, no software recovery.

Lockup cannot be classified as a hang - the difference between hangs and the Lockup state is that hangs are watchdog-recoverable, the Lockup is not. The "no bus hangs" done bach is not met without introducing the check.

*The check:*

* Range: word0 must fall within 0x20000000 - 0x2001FFFF
* Alignment: bits [2:0] must be 000 (8-byte alignment - matches what a standard ARM toolchain's `_estack` alsways produces, but it is stricter than the 4-byte architectural floor).

*Ordering:*

Validate word0 against SRAM range and alignment using a general-purpose register (MSP untouched, VTOR untouched). If check fails, then return false or abort - bootloader remains fully operational, recovery path (wait for new binary over UART, safe mode) available. Only after the check passes: MSR MSP word0 -> then write VTOR -> only then branch to word1.

The window between MSR MSP and a successful branch into working app code is a window where the CPU cannot survive any exception - any stack push of any kind during that window produces the Lockup state. Validation must be strictly before the instruction.

**Problems encountered:**
- (None today) etc

**Root cause at the register level:**
-

# 2026-08-30

**Morning:**
- Finished learning the LD linker script: stack model, .data/.bss copy semantics, alignment hazard mechanics, all understood at the register and byte levels.
- Learned about the Startup file and its sections.

**Evening:**

**Problems encountered:**
- (None today) etc

**Root cause at the register level:**
-

# 2026-08-29

**Morning:**
- Finished repetion of I2C and SPI with questions.
- Learned about the LD linker script. Next is understanding what is happening and being a bit more comfortable with all of this.

**Evening:**
- Continued to trying to grasp the GNU LD linker script.

**Problems encountered:**
- (None today) etc

**Root cause at the register level:**
-

# 2026-08-28

**Morning:**
- Measured once again, eliminated all possible reasons why the measurement results have significant excesses.
- Updated the UART driver: both the submodule and the local copies in the main repo.
- Wrote a LinkedIn post about the measurements of the Low Power modes project.

**Evening:**
- Repeated the I2C main information and stuck at some questions.

**Current measurement results:**
- Active: 7.1mA (predicted 3.6-4.8mA typ per RM0383 Table 24 - some excess likely from real peripheral usage beyound the "disabled" baseline row).
- Sleep: 3.4mA (clear drop from active, consistent with CPU-halt-only behavior).
- Stop: 2.7mA (predicted ~43µA typ - significant unexplained excess).
- Standby: 0.6-0.7 (predicted ~2.1-4µA typ - significant unexplained excess).

Investigated and ruled out as sole causes: external pull-up resistor (removed, no change), ST-Link connection (disconnected, not change), USART-USB adapter (disconnected, no change). Confirmed contributing factor: onboard PWR LED (4.7kΩ series resistor) draws ~0.3mA continuously regardless of MCU power state - accounts for a fraction of the gap but not all of it.
I ≈ (3.3V - V_LED_forward) / 4.7kΩ.
A typical LED forward voltage is roughly 1.8-2.2V (varies by color/type).
So I ≈ (3.3 - 2.0) / 4700 ≈ 1.3V / 4700Ω ≈ 0.28mA ≈ 0.3mA.
Remaining discrepancy source unidentified; not investigated further to avoid physically modifying/damaging the board.
All three modes confirmed functionally correct: relative current ordering (Active > Sleep > Stop > Standby) matches expected behavior, and wake mechanisms (SysTick, EXTI0, WKUP) all verified working via UART trace and reset-detection logic. 
The Done bar has been reached: the modes demonstrably work, current drops in the correct relative order, I understand why the absolute numbers do not match the datasheet.

**Problems encountered:**
- (None today) etc

**Root cause at the register level:**
-

# 2026-08-27

**Morning:**
- Checked my README.md for the Low-power modes project.
- Learned about fflush() and fflush(stdout) with my implementation of `_write()` that makes it an effective no-op.
- Learned about voltage regulator and low power voltage regulator.
- Learned about Hardware block diagrams and how read them.
- Learned about masked and non-masked interrupts.
- Remind myself about UART 8N1 configuration.
- Learned about the NVIC seeing the pending interrupt signal immediately upon unmasking IMR, even without a new edge occurring.
- Learned about CPSIE back-to-back with WFI is an explicitly supported, architecturally recognized sequence in ARM Cortex-M cores.

**Evening:**
- Started measuring the low power modes project: made a setup, tested the modes, started debugging.

**Problems encountered:**
- (None today) etc

**Root cause at the register level:**
-

# 2026-08-26

**Morning:**
- Ordered electrical tape and alligator clips for the Low Power measurements.
- Planned tomorrow's Low Power Mode measurement experiment.
- Completed the JOURNAL logs from 21.08 to 25.08.

**Evening:**
- Wrote a README.md for the Low-power modes project.

**Problems encountered:**
- (None today) etc

**Root cause at the register level:**
-

# 2026-08-25

**Morning:**
- Learned about POR/PDR (Power-On reset and Power-Down reset).
- Learned about the TXE vs TC USART race condition.
- Wrote a LinkedIn post about the PDDS bug in the Stanby mode branch implementation.

**Evening:**
- Tried to test measurements of Sleep, Stop and Standby. Realiazed the USB Current measurement is for min 10 mA, while the board in Active run is 5 mA. Do not have wire cutters and electrical tape either. Deferred for a bit.

**USB cable VBUS splice procedure for µA current measurement:**
- Cut only the red (VBUS) wire - leave GND, D+, D- untouched.
- Strip ~5mm from both new ends.
- Red probe to source/laptop side, black probe to board side, meter in series across the gap.
- For Active/Sleep: dial to A mA, red probe in left jack (FUSED 10A MAX).
- For Stop/Standby: dial to µA, red probe in right jack (VΩHz µA, 200mA MAX -fragile path).
- Switch jack and dial while board is powered down.
- Power up only after meter is correctly connected and correct range is selected.
- Let each reading settle 2-3 seconds before recording.

**Problems encountered:**
- (None today) etc

**Root cause at the register level:**
-

# 2026-08-24

**Morning:**
- Debugged the Sleep and Stop modes.

**Evening:**
- Debugged the UART timing TC vs TXE bug.
- Debugged the Standby mode. Fixed all the bugs. Now the program works.

**Measurement equipment plan established:**
- USB inline meter (10mA resolution): Active vs Sleep comparison. Sufficient to demonstrate visible drop; not capable of resolving µA-range currents.
- ANENG AN8009 in DC µA mode (99.99µA range, 0.01µA resolution), red probe in VΩHz µA jack (200mA MAX - fragile path), in series on cut VBUS red write: Stop and Standby measurement.
- Jack/dial pairing discipline: mA/A range -> left jack (FUSED 10A MAX); µA range -> right jack. Never mismatch. Always power down before switching jacks between measurement phases.

**Problems encountered:**
- (None today) etc

**Root cause at the register level:**
-

# 2026-08-23

**Morning:**
- Developed the Standby mode branch.
- Implemented the Standby mode branch.
- Fixed my own bugs in the implementation.

**Evening:**
- Built the breadboard circuit for the project. Tested it.

**Architectural derivation - Standby mode exit behavior:**
Standby mode powers down the entire voltage regulator, not just clocks. SRAM and register contents - including the stack pointer, global variables, and the entire execution context - are lost. On PA0 rising edge, the MCU does nit resume from the instruction after WFI(). It resets entirely, executing from the reset vector as if it had just powered on.

Consequence for the UART menu: "woke from Standby" is not a returning code path. It is a full re-init. The firmware needs to detect, at the very top of main() before any peripheral initialization, that the wakeup reason was Standby - not a cold power-on - and print the confirmation message accordingly.

The register that persists across Stanbdy is PWR_CSR. Bit 0 is WUF (Wakeup Flag) - set when a wakeup even occurred. It must be explicitly cleared by writing bit 2 (CWUF) in PWR_CR. If not cleared, WUF remains set and is indistinguishable from a fresh wakeup on every subsequent power-on.

SBF (Standby Flag, bit 1 in PWR_CSR) tells you specifically that the wakeup was from Standby rather than a regular reset. Check SBF at the top of main(), print the confirmation, then clear it via CSBF (bit 3 in PWR_CR) before proceeding with normal init.

**Problems encountered:**
- (None today) etc

**Root cause at the register level:**
-

# 2026-08-22

**Morning:**
- Fully implemented the Stop mode branch, fixed the bugs and derived every line of code.

**Evening:**
-

**Bugs encountered and fixed:**

1. SYST->CSR |= ~(1UL << 0U) - inverted mask with OR sets everything except bit 0
**Root cause:** ~(1UL << 0U) = 0xFFFFFFFE. OR-ing this into CSR sets TICKINT, CLKSOURCE, and every reserved bit to 1. Bit 0 (ENABLE) is completely untouched - counter keeps running. Not a disable at all.
**Fix:** SYST->CSR &= ~(1UL << 0U) - AND with inverted mask clears only bit 0.

**Architectural derivation - EXTI_PR/IMR/WFI ordering for Stop mode:**
- EXTI_PR is set by the edge-detect circuit independently of EXTI_IMR. Edge detect -> OR gate -> Pending Register. IMR sits in an AND gate downstream of PR, gating whether PR propagates to the NVIC - not whether PR gets set.
- Consequence: unmasking IMR while PR=1 (from a stale or bounce edge) causes the AND gate to immediately forward the pending signal to NVIC - even with no new edge occurring. This is a combinational, not edge-triggered, check.
- Correct register write order: SYSCFG_EXTICR1 -> EXTI_FTSR -> NVIC_ISER -> EXTI_IMR -> EXTI_PR clear -> `__WFI()`.
- IMR must be stable (unmasked) before the final PR clear, not after - otherwise unmasking IMR onto a still-dirty PR can fire the interrupt mid-configuration.
- PR clear must be the very last register write before WFI - minimizes the vulnerable window, but cannot close it to exactly zero in software. This is an inherent hardware race that can only be minimized, not eliminated.
- PRIMASK (cpsid i) is not the solution: it sits downstream of EXTI's edge-detect logic (core-level, not peripheral-level), so it cannot prevent PR from being set by hardware. Futhermore, WFI wakes on "a PRIMASK-masked interrupt becomes pending" - so a stale edge during a PRIMASK-protected window still causes immediate WFI return, making it worse that useless for this hazard.
- CPSIE I immediately before WFI is the correct pattern: CPSIE takes effect on the next instruction boundary, so CPSIE -> WFI is atomically safe - the wake condition becomes active exactly as WFI begins.

**Problems encountered:**
- The Stop entry sequence was so hard to grasp because of the races `__WFI` location :)

**Root cause at the register level:**
-

# 2026-08-21

**Morning:**
- Implemented the Sleep mode branch of the project. The debugging is next.

**Evening:**
- Ordered the USB current meter.
- Finished the Sleep mode branch.
- Designed the Stop mode branch.

**What was done:**
- Implemented and debugged Sleep mode on STM32F411. Designed the full architecture: SysTick-driven 1ms timebase as wake source, ring buffer for UART RXNE decoupling, inspect_byte() function shared between menu selection and Sleep loop exit check, exit_button pressed flag ownership assigned to ISR only.
- Designed Stop mode EXTI0 interrupt configuration sequence. Derived correct register write ordering and resolved the race window between EXTI_PR clear and WFI entry. Established measurement equipment plan: USB inline meter (10mA resolution) for Active/Sleep comparison, ANENG AN8009 in µA mode on cut VBUS wire for Stop/Standby.

**Bugs encountered and fixed:**

1. SCB->SCR |= ((0 << 4) | (0 << 2)) - OR-with zero is a silent no-op.
**Symptom:** SLEEPDEEP and SEVONPEND not actually being cleared.
**Root cause:** (0 << 4) | (0 << 2) evaluates to 0x00000000. OR-ing any register with 0 leaves all existing bits unchanged. If SLEEPDEEP had been set by a previous Stop mode entry, this line would silently fail to clear it, causing Sleep mode to accidentally behave like Stop.
**Fix:** SCB->SCR &= ~((1 << 4) | (1 << 2)) - RMW with inverted mask. SCB->SCR in an ordinary control register, not a write-1-to-set/clear register like NVIC ISER/ICER. It has no hardware protection against destructive RMW. Was harmless by coincidence (bits reset to 0 on boot, nothing else touched SCR yet), but latently broken for when Stop mode adds SLEEPDEEP=1.

2. SysTick_Init() inside the Sleep while loop - reinitializing SysTick every iteration
**Root cause:** CVR write-to-zero causes immediate reload and restart of countdown. With ENABLE already set from a previous init call, the counter restarts fresh every ~1ms, distorting the intended cadence.
**Fix:** Move SysTick_Init() above the while loop - initialize once, let it free-run.

3. exit_button_pressed never reset between Sleep entries
**Root cause:** Global flag set to 1 on exit, never cleared. Second call to process_sleep_mode() finds while (exit_button_pressed != 1) already true on entry - loop body never executes, Sleep mode never engages.
**Fix:** Reset exit_button_pressed = 0 at the top of process_sleep_mode() before the loop. No race: ISR can't fire before UART is active, and process_sleep_mode() is the sole reset writer.

**Problems encountered:**
- (None today) etc

**Root cause at the register level:**
-

# 2026-08-20

**Morning:**
- Finished learning theory about the low-power modes.
- Designed the three modes via USART menu program.

**Evening:**
- Started developing a Sleep mode entry sequencing.

**Problems encountered:**
- (None today) etc

**Root cause at the register level:**
-

# 2026-08-19

**Morning:**
- Finished extracting the drivers and projects and submodule them between each other and the main repo. 
- Fixed several Makefiles and tested them.
- Completed the JOURNAL logs about the repo architecture migration.

**Evening:**
- Fixed READMEs.md for the extracted drivers
- Started learning about the low power modes.

**Repo architecture migration:**
- Extracted Week 21 integration project into its own portfolio repo stm32-can-sensor-node, excluding build artifacts (.elf/.bin/compile_commands.json) from the extraction entirely rather than including-then-deleting.
- Re-linked embedded-journey itself: removed original driver folders, re-added all 13 as submodules at original paths, verified via two independent fresh git clone --recurse-submodules passes that every nested dependency (up to 3 levels deep) resolves correctly.

**Submodule pitfalls hit and resolved:**
- Stale submodule pointer: fixing an include path in a standalone driver repo and pushing does NOT automatically update parent repos that already submoduled it - parent still points at the old pinned commit. Hit this 3x (i2c -> systick staleness surfaced via uart's ring_buffer missing entirely in embedded-journey). Fix: cd <submodule>; git checkout main; git pull; cd ..; git add <submodule>; git commit to bump the pointer.
- git submodule update --remote --merge updates which commit a submodule points to but does not reliably auto-populate newly appearing nested submodules within that update - always follow with git submodule update --init --recursive to be safe.
- Directory-navigation mixup during batch cloning (cloned two repos as subfolders of an unrelated submodule instead of siblings).

**Makefile migration to submodule structure:**
- Old SHARED_CORE_DIR flat-path model broken by nested submodule folders (e.g. i2c.c now at periph/i2c/i2c.c, not periph/i2c.c).
- Duplicate-symbol trap identified: same driver's .c file physically exists in multiple nested submodule copies (systick.c appears under mcp2515/systick/, bmp280/systick/, bmp280/i2c/systick/, and top-level systick/ - all byte-identical). Compilling more than one copy into SRC causes multiple-definition linker errors. Fix: compile exactly one .c per unique driver regardless of how many nested copies exist; C's quote-include search (relative to including file's own directory) resolves nested header dependencies automatically with no extra -I flags needed.
- Rewrote and verified Makefiles for stm32-can-sensor-node, day-9-i2c-temperature-pressure-polling, day-11-can against new submodule paths - all three compile clean.
- Deferred: remaining historical day-X Makefiles left un-migrated - noted as intentional decision, not oversight.

**Problems encountered:**
- (None today) etc

**Root cause at the register level:**
-

# 2026-08-18

**Morning:**
- Finished rewriting the USART README.
- Completed the JOURNAL logs for 15.08, 16.08 and 17.08.
- Wrote a Linkedin post about the Integration Project.

**Evening:**
- Extracted all drivers into separate repos and started submodule everything.

**Repo architecture migration - driver extraction into standalone repos:**
- Extracted 13 drivers/utilities from monolitic embedded-journey into standalone repos using git filter-repo, preserving full commit history per driver (not squashed/flattened).
- Built dependency-layered submodule graph based on actual #include audit - caught i2c depending on systick, bmp280 depending on i2c + systick, mcp2515 depending on core + spi + systick.
- stm32f411-core (stm32f411.h, core_cm4.h) submoduled into every driver that needs register/NVIC definitions - single source of truth, no duplication.
- Discovered and fixed a git filter-repo --path-rename bug: trailing-colon-no-destination (oldpath:) silently drops single-file blobs instead o renaming them - only works correctly for directory-prefix renames (olddir/:). Fixed by specifying explicit destination filename (oldpath:newname).

**Problems encountered:**
- (None today) etc

**Root cause at the register level:**
-

# 2026-08-17

**Morning:**
- Build the breadboard circuit.
- Tested the USART DMA TX.
- Almost finished rewriting the USART README.

**Evening:**
-

**Program verification:**
1. tx_hit_counter == 1 after transfer. ISR fired exactly once, cleanly. Confirmed via GDB.
2. DMA1->S6NDTR == 0 after transfer. Hardware's own decremented count of remaining items confirms all 64 were moved. This is a stronger signal then terminal output.
3. minicom ASCII output displayed 0x20-0x3F printable range correctly (space through ?). Content correctness confirmed - byte order and completeness verified visually for the printable tail of the buffer.

**Cleanup after verification:**
1. raw_tx_buffer 0x30-0x3F population removed from uart.c - test scaffolding, not driver code.
2. tx_hit_counter retained as permanent instrumentation.
3. TODO comment left in DMA1_Stream6_IRQHandler marking the SR TC deferred path.

**Problems encountered:**
- (None today) etc

**Root cause at the register level:**
-

# 2026-08-16

**Morning:**
- Fully designed the DMA USART TX path: register inventory, write-order constraint, the TCIE/EN race condition, the TCIF6 vs SR-TC distinction, function boundary.
- Implemented the DMA TX initialization function and DMA1_Stream6_IRQHandler.

**Evening:**
- Developed the test bench main.c for USART DMA TX testing.

**Bugs encountered:**
1. DMA1_Stream6_IRQHandler re-entering indefinitely after the first TC fire.
**Symptom:** tx_hit_counter climbing continuously in GDB, DMA not stopping after 64 bytes.
**Root cause:** TCIF6 in HIFCR not cleared before ISR returned. HIFCR is a write-1-to-clear register. Because the flag was never cleared, the NVIC's pending bit re-latched from the still-asserted interrupt request line, and the ISR re-entered immediately on ever return. This is not recursive - the ISR returns fully to the NVIC before re-entering, so the stack does not grow. But it re-triggers at interrupt rate, functionally blocking main().
**Fix:** Direct wire DMA1->HIFCR = (1U << 21U) at the top of the ISR before any other logic. Not RMW - a read-modify-write on a write-1-to-clear register risks clearing flags that fired between the read and the write-back.

**Root cause at the register level:**
-

# 2026-08-15

**Morning:**
- Completed the JOURNAL logs for 12.08, 13.08 and 14.08.
- Wrote the README.md for BMP280 + I2C project.
- Wrote the README.md for the Integration Project.

**Evening:**
- Learned (reminded myself) basic informations about DMA. Started designing DMA in the UART driver to remove the CPU from serial transmission entirely.

**Design decisions:**
- DMA1 Stream 6 Channel 4 is the only valid hardware path for USART2_TX. The DMA controller's CHSEL arbitration logic only forwards peripheral requests to the stream when the channel number matches when the peripheral is actually driving. Selecting an arbitrary stream/channel combination means the DMA engine never receives a TXE request from USART2 and the transfer never starts - no error, just silence.

- S6PAR and S6M0AR:
1. S6PAR holds the fixed peripheral destination address - USART2->DR. Without S6PAR set, the stream has no target address and silently misdirects every write.
2. S6M0AR holds the source buffer address.
3. S6NDTR holds the transfer count. Set to 64. Hardware decrements this on each completed item and makes it read-only when EN = 1.

- Write order constraint:
1. CHSEL, DIR, MSIZE, PSIZE, MINC, PINC and related configuration fields are protected and writable only when EN=0. Once EN=1, the stream is a live AHB bus master arbitrating for bus access. Allowing CHSEL or direction to change mid-arbitration would leave the hardware in an undefined state - the DMA engine would not know which peripheral to service or which direction to move data.
Therefore the mandatory write order is: all S6CR configuration fields -> S6PAR -> S6M0AR -> S6NDTR -> TCIE -> NVIC enable -> EN=1 last.
PAR and M0AR have no mandatory ordering between themselves - the manual only requires both be set before EN=1.

- TCIE before EN:
1. TCIE is not hardware-locked by EN. It is technically writable before or after EN.
However, setting TCIE after EN = 1 creates a real missed-interrupt window. Between the EN=1 write and the subsequent TCIE write, the CPU executes at least one instruction.

- NVIC enable before EN:
NVIC enable must precede EN = 1 for the same reason as TCIE: the TC condition must not be able to assert before the CPU is listeting for it.

- Dead code:
1. usart2_init() contained a while (!(USART2->SR & (1<<6))) loop described as waiting for an idle frame. USART_SR reset value is 0x00C0 - TC (bit 6) is set at reset. This loop never blocks under any condition.

- TCIF6 vs SR TC:
1. DMA TCIF6 fires when the DMA engine finishes pushing the last byte into USART2->DR. This does not mean the last byte has physically left the wire - it may still be sitting in DR waiting to load into the shift register, or in the shift register actively clocking out.
2. USART SR TC (bit 6) fires when the shift register has fully transmitted the last bit and no new data is pending. This is the true "wire is silent" signal.
4. Conflating TCIF6 with SR TC would corrupt any downstream operation that requires bus silence - clock gating, low-power entry, half-duplex bus release.
3. Current week's Done bar has no such downstream consumer. SR TC path requires either a polling loop (defeats non-blocking architecture) or a separate USART TC interrupt path (out of scope for this week). So the decision: TCIF6 alone is sufficient for the done bar. SR TC deferred explicitly.

**Problems encountered:**
- (None today) etc

**Root cause at the register level:**
-

# 2026-08-14

**Morning:**
- Finished constructing the breadboard circuit.
- Tested the circuit with the multimeter.
- Tested the flashed program. Debugged it, fixed several bugs. Now it works.

**Evening:**
- Disintegrated the breadboard circuit.
- Wrote a Linkedin post about the debug process of the Integrated Project.
- Completed the JOURNAL log for 10.08.

**Final verification:**
- Several minutes continuous operation. Both candump and UART agreeing throughout.
- Values stable and physically plausible: ~26.27-26.29°C, ~1019.9-1020.1 hPa. Realistic sensor noise floor, not drift or corruption.
- Thermal stimulus test: thumb warmed the BMP280 chip, readings climbed smoothly in real time. Sensor responding to real physical stimulus, not producing static numbers.
- Zero occurrences of "The bus is off!" events. Zero "The MCP2515 experiences unhandled error condition!" events. Clean throughout.
- Two independent verification paths confirmed agreement: UART printf and Python/python-can decode.

**Problems encountered:**
- (None today) etc

**Root cause at the register level:**
-

# 2026-08-13

**Morning:**
- Finished integrating BMP280 driver to the CAN Integration Project.
- Almost finished constructing the breadboard circuit.

**Evening:**
-

**What was done - TXnIF handling:**
- Added explicit bit_modify clears for TX0IF/TX1IF in drain loop handler.
- Removed (1 << 2) | (1 << 3) mask from drain loop exit condition - mask-out-of-exit-condition trick now reserved exclusively for ERRIF/TXBO (flags that genuinely cannot be cleared). TX0IF/TX1IF receive real clears now, so no special-casing needed in exit condition.
- Exit condition: while (can_intf_val & ~((1 << 7) | (1 << 5))) - clean and honest.
- Added explicit parentheses to TX flag OR condition for MISRA-adjacent readability: (can_intf_val & MCP_CANINTF_TX0IF) || (can_intf_val & MCP_CANINTF_TX1IF).
- Mask math verified: MCP_CANINTF_TX0IF = (1 << 2) = 0000 0100, MCP_CANINTF_TX1IF = (1 << 3) = 0000 1000, ORed = 0000 1100 = 0x0C.

**Problems encountered:**
- (None today) etc

**Root cause at the register level:**
-

# 2026-08-12

**Morning:**
- Tested and debugged the error handling mechanism of the Integration project (TXBO, warnings etc). Fixed the bugs, now it works.

**Evening:**
- Started integrating the BMP280 and its state machine to the project.

**Fault injection test - TXBO/bus-off:**
**How fault was forced:**
- Deliberate CNF bit-timing mismatch between MCP2515 and CANable - two nodes disagreeing on bit boundaries causing sustained CAN error frames -> TEC climbing -> TXBO.
- Temporary UART debug prints added at can_bus_off and grace_active transition points to observe state machine in real time. Retained as permanent one-line logging after test confirmed.

**Observed sequence - verified against defined pass conditions:**
- TXBO confirmed set via EFLG read.
- can_bus_off = 1 within one 500ms tick.
- TX halted - no frames on candump during bus-off window.
- Fault removed (bit-timing restored).
- can_bus_off cleared within one 500ms tick + 10ms grace window.
- TX resumed on candump.

**Problems encountered:**
- (None today) etc

**Root cause at the register level:**
-

# 2026-08-11

**Morning:**
- Finished designing the error handling for the Integration project.
- Started implementing new TXBO branch in mcp2515_canintf_handler as well as new main() function. 

**Evening:**
- Finished implementing TXBO branch in mcp2515_canintf_handler.
- Finished the main() CAN errors branch.

**Problems encountered:**
- (None today) etc

**Root cause at the register level:**
-

# 2026-08-10

**Morning:**
- Started developing the Integration Project: CAN Sensor Node.
- Designing the bus-off handling.

**Evening:**
- Continued development of the Integration Project and the bus-off handling.

**What was done - ERRIF branch architecture:**
**Design decisions reasoned through before writing code:**
1. Stale vs. fresh EFLG read:
- Between first mcp2515_read(EFLG) and the final "anything unresolved?" check, real SPI transactions have executed (RX1OVR/RX0OVR bit_modify calls). EFLG is a live hardware-mirrored register - error conditions can change during that window independently of code.
- If a new EFLG big sets after the original read but before ERRIF is cleared, clearing ERRIF would produce a surprise: CANINTF still set, INT still asserted low, handler re-entering forever.
- Decision: re-read EFLG fresh before the final decision. Call it eflg_val_check. Stale data driving a stuck/not-stuck determination silently drifts from hardware reality.

2. can_bus_off vs. can_intf_stuck - mutual exclusivity:
- TXBO and warning bits (TXWAR, RXWAR, EWARN) are independent hardware bits reflecting independent counter thresholds. Both can be true simultaneously.
- if (TXB0) {...} else if (other bits) {...} would silently miss warning bits present alongside bus-off.
- Decision: check TXBO independently. Check "anything else present" independently on fresh read. Both flags can fire simultaneously - they represent different questions: "is bus-off specifically active" vs. "is there an unresolved condition outside implemented scope".
- can_intf_stuck mask excludes RX1OVR, RX0OVR, and TXBO - keeping it cleanly partitioned to genuinely untracked bits only.

3. Final ERRIF branch shape:
- Read eflg_val - handle RX1OVR, handle RX0OVR (bit_modify clear each).
- Re-read EFLG fresh -> eflg_val_check.
- If eflg_val_check & MCP_EFLG_TXBO -> can_bus_off = 1. Do not clear ERRIF.
- If eflg_val_check masked to exclude RX1OVR/RX0OVR/TXBO is nonzero -> can_int_stuck = 1. Do not clear ERRIF.
- If eflg_val_check masked to exclude RX1OVR/RX0OVR is zero -> clear ERRIF.

4. Drain loop fix:
- Exit condition changed from while (can_intf_val != 0) TO while (can_intf_val & ~(1 << 5)) - ERRIF (bit 5) excluded from loop continuation condition. Prevents drain loop from spinning forever when ERRIF is unresolvable (TXBO active, can_intf_stuck set).

5. 500ms tick block - CAN fault-handling state machine:
- Unconditional tick reset on every 500ms entry.
- can_intf_stuck logged via UART on each tick it remains set - visibility without recovery logic outside current scope.
- can_bus_off state machine: non-blocking, polled at 500ms tick. Re-reads EFLG to check TXBO recovery (128x11 bit-times passive recovery). Transitions through grace_active window (10ms) before resuming TX.
- TX send path gated on can_bus_off == 0. No frames dispatched during bus-off or grace window.

6. Volatile audit:
- can_bus_off, can_intf_stuck - written in mcp2515_canintf_handler called from main loop (not ISR). Read in 500ms tick block, also main loop. No cross-context boundary. volatile not required.
- can_int_flag - written by ISR, read by main loop. volatile required. Unchanged.

**Test plan defined before touching hardware:**
- Must force TXBO deliberately - bench topology (MCP2515 + CANable with candump)ACKs frames at protocol level. TEC never climbs naturally on a correctly wired bus. Must break something: disconnect CANable, remove termination, or mismatch CNF bit-timing. 
- UART debug prints added temporarily in can_bus_off / grace_active transition points to observe state machine in real time.
- Pass condition defined precisely: TXBO confirmed via EFLG read -> can_bus_off = 1 within one 500 ms tick -> no frames on candump during bus-off window -> fault removed -> can_bus_off clears within one 500ms tick + 10ms grace -> TX resumes on candump.

**Problems encountered:**
- (None today) etc

**Root cause at the register level:**
-

# 2026-08-09

**Morning:**
- Designed how to walk around the 4.7V issue since the circuit and all its components are ok. Connected the INT line from the MCP2515 to the level-shifter and connected it with the PB15 on the STM32.
- Tested the Interrupt program. Works wonderfully.
- Implemented two-stage length-aware buffer read, with header and payload properly separated and returned to the caller, because constant 13-byte read is not always optimal solution (especially when data payload is 1-2 out of 8 possible bytes). 
- Tested the Interrupt program with new buffer read mechanism. Works as expected.
- Completed the Journal logs from 01.08 to 09.08.

**Afternoon:**
- Wrote the MCP2515 README.md.

**Evening:**
- Wrote the test harness STM32 + TXS0108E + MCP2515 + CANable README.md.

**What was done - INT pin wiring resolution:**
- TXS0108E internal pull-ups confirmed from datasheet: "pull-up resistors have been conveniently integrated so that an external resistor is not needed". Both A-port and B-port have internal Rpua/Rpub to VCCA/VCCB respectively.
- Routed INT through unused TXS0108E HV channel. PB15 into matching LV channel. OE already tied high from original setup - internal pull-ups active.
- External 2.2 kOhms resistor taken out from the breadboard circuit since it is redundant.
- Static idle voltage on PB15 side: clean 3.3V confirmed.
- Note on TXS0108E pull-up mechanism: dynamic, not fixed. 4 kOhms when driving high (fast rising edge - one-shot accelerator), 40 kOhms when settled high (power saving).

**Length-aware RX buffer read:**
- Refactored mcp2515_read_rx_buffer() to two-stage read: header buffer [5] (SIDH, SIDL, EID8, EID0, DLC) and payload buffer [8] (data bytes, DLC-length only).
- Caller receives IDE and DLC information explicitly rather than it being discarded inside a fixed 13-byte read.

**Volatile analysis - can_int_rx0_header / can_int_rx0_payload / can_int_rx0_flag:**
- ISR sets can_int_flag -> main() drain-loop calls mcp2515_canintf_handler() -> mcp2515_read_rx_buffer() -> spi_transfer().
- can_int_rx0_header / can_int_rx0_payload written and read exclusively within main()'s sequential execution. ISR never touches them directly.
- volatile is not required on these variables. No producer/consumer relationship across interrupt boundaries. Compiler has no incentive to cache or reorder them incorrectly.
- can_int_flag correctly stays volatile - that is the actual cross-context handoff between ISR and main().

**Hardware verification - DLC = 2 test frame:**
- Sent: cansend can0 1F2#AABB
- can_int_rx0_header: {0x3E, 0x40, 0xDE, 0xA4, 0x02} - SIDH/SIDL correct for iD 0x1F2, EID bytes garbage (expected, standard frame), DLC = 2 correct.
- can_int_rx0_payload: {0xAA, 0xBB, 0x9C, 0x9D, ...} - first two bytes exact match. Bytes 2-7 stale from previous 8-byte test, unwritten this frame. Correctly scoped by DLC - any caller reading DLC & 0x0F bytes gets correct data, anything beyond is uninitialized-for-this-frame.

**Status: MCP2515 Interrupt-driven CAN driver - DONE.**

**Problems encountered:**
- (None today) etc

**Root cause at the register level:**
-

# 2026-08-08

**Morning:**
- Learned about why oldest frame survives during RX buffer overrun in CAN and the newest one discards.
- Learned about Active-Low/Active-High and Rising Edge/Falling Edge triggers.
- Implemented CAN ISR (EXTI15_15_IRQHandler) and mcp2515_canintf_handler that handles the dispatch mechanism.
- Adjusted main() for ISR.

**Afternoon and evening:**
- Added the INT line to the breadboard circuit.
- Noticed that INT line has 4.7V, instead of expected 3.3V pull-up idle state. Debugged it.

**Problems encountered:**
**Bug:** INT line reading 4.7V instead of expected 3.3V pull-up idle state
**Symptom:** Resistor leg A (connected to 3.3V rail) reads 3.3V correctly. Resistor leg B (shared row with PB15/INT wiring) reads 4.7V. STM32 PB15 pin isolated, nothing connected - reads 120mV floating (normal). No code flashed touching PB15. Pure electrical issue.

**Diagnosis process:**
- A passive resistor cannot generate voltage higher than what's on either leg. 4.7V on Leg B with 3.3V on Leg A -> something else actively feeding that row from a different wire.
- Ruled out STM32 pin - floats to 120mV when isolated, not the source.
- Rules out level shifter - INT was never wired to it.
- Remaining suspect: MCP2515 module INT pin itself.
- Test: physically unplugged wire from MCP2515 INT pin to breadboard row. Multimeter immediately dropped to 3.3V -> confirmed MCP2515 INT wire was the source.

**Further investigation - onboard pull-up hunt:**
- Suspected onboard pull-up resistor on INT to module's 5V VDD rail (common on Arduino-target breakout boards).
- Measured INT-to-VCC and INT-to-GND resistance directly at module header: both returned ~3.5 MOhms - identical readings to both rails.
- Conclusion: not a real discrete resistor. Multimeter test current finding nonlinear leakage path through chip's internal ESD clamp diodes/protection circuitry. A genuine 10 kOhms pull-up would read ~10 kOhms to VCC and opend to GND - identical high readings rule it out entirely.
- R3 resistor visible between VCC and INT is serving a different net entirely. Proximity on PCB was misleading.
- INT is a true open-drain, no onboard pull-up, high-impedance floading node when idle - consistent with datasheet description.

**Root cause of original 4.7V reading:**
- Floating high-Z node picking up capacitive/inductive coupling from adjacent 5V VCC trace on densely packed module PCB. Multimeter's own input loading made it appear artificially stable. Measurement artifact, not a driven voltage. Same class of artifact as the 120mV floating PB15 reading, different magnitude.

**Resolution:**
- After extensive investigation confirming no genuine electrical fault exists on the module, routing INT through the TXS0108E level shifter. Already proven infrastructure for CS/SCK/MOSI. Reuses validated path rather than debugging a new direct-wire path from scratch.
- Note: original plan was INT direct to PB15 (5V-tolerant FT pin, no shifter needed, same reasoning as MISO). Pragmatic decision to use shifter given time spent chasing floating-node artifact. Electrically either path is valid.

**Root cause at the register level:**
-

# 2026-08-07

**Morning:**
- Continued developing the CAN interrupts ISR.

**Evening:**
- Finished developing the CAN interrupts RX and ER. 
- Started implementing the CAN interrupts RX and ER: added SYSCFG and EXTI register maps, implemented mcp2515_init() for INT line configuration.
- Wrote a Linkedin post about RX0OVR and "oldest-frame-wins. newest-frame-drops".

**Problems encountered:**
- (None today) etc

**Root cause at the register level:**
-

# 2026-08-06

**Morning:**
- Learned about Acceptance Filters and Acceptance Masks in CAN RX.
- Learned about MAB (Message Assembly Buffer) in CAN RX.
- Started learning CAN Interrupts: the theory is done, the design/development and implementation are next.

**Evening:**
- Learned about EXTI.
- Learned about SYSCFG.
- Started designing the CAN Interrupt ISR.

**Problems encountered:**
- (None today) etc

**Root cause at the register level:**
-

# 2026-08-05

**Morning:**
- Implemented the RX path test harness for the CAN bus of STM32 + MCP2515 and the CANable. 
- Tested the RX path test harness. Works as intended.
- Designed and derived the EFLG error handling (RX0OVR) - deliberately forcing an error condition to prove the driver detects it.

**Evening:**
- Tested the EFLG error handling test harness.
- Derived the mechanism of OVR: the unread data frame is not overwritten with the newest one. If the RXB0 is full, the BUKT is not set, so the roll over is not allowed, the OVR bit sets and the newest data frame in the MAB (Message Assembly Buffer) is discarded. If the roll over is allowed to the RXB1, but it is also full, the data frame is discarded as well.

**What was done:**
- Sent frame from PC via cansend: ID = 0x1F2, payload = DEADBEEF (4 bytes).
- STM32 polled RX0IF (bit 0 of READ STATUS response) until frame arrived.
- Read RX buffer starting at MCP_Read_RXB0SIDH.
- Result:

```c
rx_frame_bytes = {0x3E, 0x40, 0xDC, 0x24, 0x04, 0xDE, 0xAD, 0xBE, 0xEF, ...}
```

**Verification byte-by-byte:**
- SIDH = 0x3E, SIDL = 0x40 -> decodes back to ID 0x1F2. Correct - matches cansend ID, frame not generated by STM32 itself.
- EID8/EID0 = 0xDC/0x24 - undefined bits for standard-ID frame. Same don't-care garbage reasoning as loopback test. Not a bug.
- DLC = 0x04 - correct. DEADBEEF = 4 bytes, cansend length-encodes automatically from hex string length.
- DE AD BE EF - exact payload match.

**Status: MCP2515 polling driver - DONE by project bar.**
Bidirectional frame exchange confirmed with independent node. Hand-derived bit timing. Hand-verified register sequences. No vendor HAL, no CAN library anywhete in the stack.

Happy path works. Defined error path handled (mode-switch timeout + LED). No races. No bus hangs. Bounded polls where it matters.

**What was done - EFLG RX0OVR:**
**Mechanism reasoned through before touching code:**
- RX0OVR requires two simultaneous conditions: valid message arrives for RXB0, AND RX0IF already set (buffer not yet read by MCU).
- BUKT bit in RXB0CTRL must be 0 (rollover disabled). If BUKT = 1, second frame rolls into RXB1 instead of triggering overflow. Default after reset: BUKT = 0 - no explicit write needed.
- Test method: poll RX0IF until first frame arrives, then deliberately skip mcp2515_read_rx_buffer. Hold there. Fire second cansend from Linux. Second frame lands on RXB0 while RX0IF still set -> overflow triggered.

**Hardware result:**
- EFLG read: 0b10000000 = bit 6 set = RX0OVR confirmed.
- rx_frame_bytes after reading RXB0: {0x3E, 0x40, 0xDE, 0xA4, 0x04, 0xDE, 0xAD, 0xBE, 0xEF} - first frame's payload DEADBEEF, not second frame's FEFDFEEF.

**Datasheet flowchart confirmed on hardware:**
- Overflow check happens before any write into RXB0. When second message finishes assembling in Message Assembly Buffer and finds RX0IF = 1 with BUKT = 0, MAB contents are discarded. RXB0 never touched - holds first frame untouched.
- Behavior: oldest-frame-wins, newest-frame-dropped. RXB0 contents remain valid, just old. Not silent corruption - the data is still the original frame, just stale.

**Status: EFLG RX0OVR - DONE.**

**Problems encountered:**
- (None today) etc

**Root cause at the register level:**
-

# 2026-08-04

**Morning:**
- Developed the Normal Operation mode change from the Loopback in the test harness.
- Derived the real CAN bus transaction between the STM32 + MCP2515 and the CANable node connected to my PC.
- Implemented the test harness including the error handling if the mode has not been set during 10 ms window before the timeout.

**Evening:**
- Tested the network of the STM + MCP2515 and the CANable node. Works perfectly. `can0  1F2   [5]  3F F1 B4 11 AA`
- Started implementing receiving path from the CANable to the STM32 + MCP2515: filters and masks.

**What was done - Normal mode transition:**
- mcp2515_bit_modify(CANCTRL1, 0xE0, 0x00) - mask covers bits 7:5 (REQOP), data = 0x00 (Normal mode). Leaves rest of CANCTRL undisturbed.
- Polled CANSTAT bits 7:5 (OPMOD) for 000 to confirm actual mode transition - write to CANCTRL, verify in CANSTAT. Same "write one register, verify in another" discipline as RESET->CANSTAT verification.

**Problems encountered:**
- (None today) etc

**Root cause at the register level:**
-

**Lesson learned:**
- Loopback mode never touches CANH/CANL - TX buffer route internally to RX buffers. CANable sees nothing in Loopback. Normal mode is the only mode where two independent nodes can communicate on a real bus.
- Two nodes on a CAN bus must agree on bit rate almost exactly. CNF registers set the MCP2515's timing. CANable's SocketCAN driver sets its own timing independently via bitrate 500000. Mismatch would cause bit-stuffing errors and garbled frames - not silence.
- kbit/s = kbps numerically, but SocketCAN takes raw bit/s integer: 500000, not 500 or 500k.

# 2026-08-03

**Morning:**
- Implemented the Loopback test harness: data frame construction, TX buffer loading, status polling, RX buffer reading, bytes comparison.
- Tested on the breadboard circuit, verified the results, fixed bugs.

**Evening:**
- Added the CANable analyzer adapter to the breadboard circuit: connected and tested.
- Designed and developed the Normal Operation mode test harness to test two-node CAN communication.

**Problems encountered:**
1. Bug 1: Polling loop executing exactly once regardless of RX status
**Root cause:**
- while (status_val & 0) - status_val & 0 evaluates to 0 for any value of status_val. Loop condition always false. Loop body executed exactly once then exited, regardless of whether RX0IF was actually set.

**Fix:** while (!(status_val & (1 << 0))) - isolates bit 0 (RX0IF), inverts it. Loop cycles while bit 0 is 0 (no interrupt pending), exits when RX0IF goes high.

2. Bug 2: RTS call passing enum value by value instead of by pointer
**Root cause:**
- mcp2515_rts(location, 1U) - function signature expects MCP_RTS_locations_t \*locations. Passed the enum value directly instead of its address.

**Fix:** mcp2515_rts(&location, 1U)

3. Bug 3: Byte-for-byte comparison across RX/TX buffer layouts - reserved bits mismatch
**Root cause:**
- RXBnDLC bits 5:4 (RB1/RB0) are "Reserved" - not "Unimplemented: Read as 0". No documented guarantee about their read-back value. TX side had those bits at 0 by construction. Naive byte-for-byte comparison could produce false mismatch on bits that have nothing to do with test success.
- RXBnSIDL bits 1:0 (EID[17:16]) also carry no guaranteed read-back value for standard-ID frames - verified empirically: consistent 0xDE, 0xA4 across all runs, deterministic but meaningless silicon-level state the CAN engine never touches.

**Fix:** Masked DLC comparison to only meaningful bits - bit 6 (RTR) and bits 3:0 (DLC count). Bits 7/5/4 excluded. DLC byte special-cased inside the comparison loop with explicit mask rather than uniform byte comparison.

**Final loopback result:**

```c 
rx_frame_bytes = {0x3E, 0x40, 0xDE, 0xA4, 0x05, 0x3F, 0xF1, 0xB4, 0x11, 0xAA}
```

- SIDH = 0x3E, SIDL = 0x40 - exact match for hand-derived ID 0x1F2 packing.
- DLC = 0x05, data bytes 0x3F/0xF1/0xB4/0x11/0xAA - exact round-trip match.

**Status: MCP2515 polling driver - DONE by project bar**
Reset, mode-switching via BIT_MODIFY, multi-byte auto-incrementing writes, frame construction, transmit request, status polling, and buffer retrieval with automatic flag-clear - all proven on real silicon.

**Next steps:**
- Exit Loopback mode into Normal mode. Test against CANable analyzer on real physical bus.
- Interrupt-driven path (CANINTE/INT pin) deferred to later phase.

**Empirical verification-  EID reserved bytes:**
- Ran multiple loopback iterations. rx_frame_bytes[2] and rx_frame_bytes[3] (EID8/EID0 positions) returned 0xDE and 0xA4 consistently acrosss every run.
- Consistent across runs = not noise, not leftover data, not anything the CAN engine touches for standard-ID frames. Most likely fixed silicon-level SRAM power-on state - the internal RX buffer bytes that correspond to extended ID fields simply never get written during a standard-ID frame reception.
- Theory confirmed empirically: don't accept "plausible explanation" for undefined behavior. Test it. Same value every run is a result. Random values every run is a different problem entirely.

**Root cause at the register level:**
-

# 2026-08-02

**Morning:**
- Built and tested with multimeter the breadboard circuit of the STM32F411, TXS0108E and MCP2515.

**Afternoon:**
- Implemented main.c test bench: reset -> configure bit timing -> switch operating mode. Each step independently verified by readback.

**Evening:**
- Derived loopback test plan: build a frame, load_tx_buffer, rts, then poll and retrieve: read_status loop with mask bit 0 (RX0IF), retrieving of the frame and clearing RX0IF, received byte comparison against what has been sent.
- Wrote a Linkedin post about the SPI + EEPROM project.
- Completed the 1st August Journal entry.

**What was done:**
- Built breadboard circuit: STM32F411 Black Pill + TXS0108E level shifter + MCP2515 CAN controller module.
- Rail split: right rails = 3.3V, left rails = 5V. TXS0108E straddles the separation row - VA (3.3V) side faces right rails, VB (5V) side faces left rails.
- Level shifter placed directly behind Black Pill to keep A-side hop short per capacitance budget.
- MCP2515 module sits off-board (male pins, not breadboard-mounted).

**First hardware bring-up test:**
- Sequence: SysTick_Init -> spi_init(SPI_BR_8) -> mcp2515_reset() [includes 2ms OST delay] -> mcp2515_read(0x0E, &rx_byte, 1U) -> breakpoint.
- Result: rx_byte = 0x80 = 10000000 binary. Exact predicted value.

**What 0x80 proves end-to-end:**
- GPIO/AF/MODER configuration for SPI1 correct.
- BR divider producing working clock.
- TXS0108E correctly translating SCK/MOSI/CS from 3.3V to 5V - if it weren't, MCP2515 would have never received a coherent RESET instruction.
- MISO direct FT-pin path correctly carrying 5V-driven data back to STM32.
- OST delay sufficient - too short would have caught device mid-reset and returned garbage.
- Instruction framing (opcode + address byte, correct tx_len/rx_skip) byte-accurate.
- MCP2515 genuinely landed in Configuration mode after reset as datasheet promised.

**Next step:**
- Write CNF1/CNF2/CNF3 (0x00/0x91/0x01) while in Configuration mode.
- Read back to confirm writes landed.

**Problems encountered:**

1. Bug 1: OR-ing mode bits without clearing existing REQOP field first
**Root cause:**
- CANCTRL_val |= MCP_Loopback_Mode - REQOP bits 7:5 already held 100 (Configuration mode). OR never clears bits, only sets them. 100 | 010 = 110 - neither Configuration nor Loopback. Wrong value written.
- Using the target value's bit pattern as if it were a bitmask - two different things. A mask says "which bits am I allowed to touch". A value signals "what do I write into them".

**Fix:** Clear bits 7:5 first with CANCTRL_val &= ~(0x7 << 5), then OR in the new mode value. Or use mcp2515_bit_modify() which separates mask and data by design.

2. Bug 2: Passing pre-read register snapshot as data argument to BIT_MODIFY
**Root cause:**
- mcp2515_bit_modify(CANCTRL1, mask, CANCTRL_val) - CANCTRL_val still held the old Configuration mode value. BIT_MODIFY writes the data argument's bits wherever mask = 1. Passing the old value told hardware "set these bits to what they already are". Nothing changed.

**Fix:** PASS MCP_Loopback_Mode directly as the data argument - already correctly positioned at bits 7:5 from its << 5 definition.

3. Bug 3: Incomplete mask missing bit 5 of REQOP field
**Root cause:**
- mask = (1 << 7) | MCP_Loopback_Mode. MCP_Loopback_Mode = (0x2 << 5) = 0100 0000 - only bit 6 set. Combined mask = 1100 0000 - bits 7 and 6 only. Bit 5 of REQOP never covered. Used the target value's bit pattern as the mask instead of deriving a proper 3-bit-wide field mask.

**Fix:** mask = (0x7 << 5) = 1110 0000 - covers all three REQOP bits regardless of what mode is being written.

**CAN frame construction - verified:**
- ID packing: SIDH = id >> 3, SIDL = (id & 0x7) << 5.
- DLC byte: RTR = 0 (data frame) DLC[3:0] = plain 4-bit byte count. 0000 0110 for 6 bytes.
- LOAD TX BUFFER streams continuously - same open-ended convention as WRITE instruction. ONe single mcp2515_load_tx_buffer() call, streaming full frame: {SIDH, SIDL, EID8, EID0, DLA, D0...Dn}.

**Root cause at the register level:**
-

# 2026-08-01

**Morning:**
- Revisited SPI CAN instruction codes.
- Implemented SPI instruction layer - thin wrappers around spi_transfer().
- Parameterized SPI init with customized BR value + enum with 7 available bit sequences for the BR.

**What was done:**
* Derived CAN bit-timing configuration for 500 kbit/s at F_OSC=8MHz.
* Final register values: CNF1=0x00, CNF2=0x91, CNF3=0X01. Sample point at 75%.
* Verified all constraints: PropSeg+PS1 >= PS2, PS2 > SJW, valid field ranges, correct encoding conventions checked individually.
* Identified CNF3 bit 7 (SOF) as tied to CLKEN/CANCTRL - don't-care/0 by default, not something to set manually.

**Electrical/physical layer - derived and documented:**
* TXS0108E level shifting on SCK/MOSI/CS. MISO direct via FT pin. OE tied to VA. Decoupling caps identified.
* Capacitance budget re-derived for actual shifter topology: 23pF, comfortably under 50pF ceiling.
* SPI clock budget: 2MHz, justified against real t_PD. BR divider correctly computed from APB2 clock (16MHz/8).

**SPI instruction layer (mcp2515.c/.h) - written, unverified on hardware:**
* All nine MCP2515 instructions framed correctly with proper tx_len/rx_skip patterns.
* const-correctness fixed.
* Self-documenting enums matching real datasheet semantics: RTS as bitmask, LOAD_TX as named buffer+offset pairs.
* Prototypes properly declared.

**Driver skeleton build order established:**
* SPI instruction layer - RESET, READ, WRITE, BIT MODIFY, READ STATUS, RTS opcodes. Thin wrappers around spi_transfer().
* Mode control - request Configuration mode via CANCTRL REQOP bits, poll CANSTAT until confirmed. Same request/poll pattern as bxCAN.
* Bit timing init - write CNF1/CNF2/CNF3 only while in Configuration mode.
* Return to Normal/Listen-only/Loopback mode - same request/poll pattern out of Configuration mode.

**Status: unverified**
Will validate against real silicon. CANable analyzer as independent verification instrument. "Done" not claimed until happy path confirmed on hardware.

**Afternoon:**
- Soldered 3 ordered TXS0108E with their header pins.

**Evening:**
- Started building breadboard circuit from Blackpill, TXS0108E level shifter and MCP2515.

**Problems encountered:**
- (None today) etc

**Root cause at the register level:**
-

**Lesson learned:**
- Deriving register values from first principles before building a breadboard circuit is legimate prep work. Claiming "done" before hardware confirms it is not.
- SPI clock rate should not be a guess - it is a budget derived from level shifter propagation delay, bus capacitance, and MCU APB2 clock. Every number needs a traceable reason.
- Parameterize SPI init function for clock rate so future devices on the same peripheral can pick their own rate without duplicating the init function.

# 2026-07-31

**Morning:**
- Calculated the CAN bit timing, the CNF1/CNF2/CNF3 derivation and their final hex values.
- Started implmenting MCP2515 driver: instruction codes.

**Evening:**
- Learned MCP2515 datasheet topics: Bit timing, Modes of Operation, SPI Interface. Enough of theory. Time to immerse myself into practice :) 

**Problems encountered:**
- MCP2515 instruction set: base opcodes + selector enums (RX buffer offset-encoded, TX buffer flat-named per table, RTS as bitmask) - caught two bugs: unassigned enum values defaulting to sequential int, and non-self-documening binary-pattern names.
- I definitely need to reread and fix my mental model of the intructions today evening :)

**Root cause at the register level:**
-

# 2026-07-30

**Morning:**
- Ordered MCP2515 and the level shifter.
- Learned about the level shifter and what they do.
- Remind myself the derivation of connectivity between STM32 3.3V and MCP2515 5V.
- Continued to learn about CAN bus.

**Evening:**
- Started learning about CAN bit timing and calculating it. 

**Problems encountered:**
- (None today) etc

**Root cause at the register level:**
-

# 2026-07-29

**Morning:**
- Started learning CAN bus.
- Realized the STM32F411 does not support CAN, so try to figure out how to get around it.

**Evening:**
- Derived the electrical/timing side of Level shifter + MCP2515 + STM32 SPI. Need to order the lever shifter and MCP.

**Problems encountered:**
- (None today) etc

**Root cause at the register level:**
-


# 2026-07-28

**Morning:**
- Learned and wrote 250-300 English words that have been collected from reading manuals and other sources.

**Evening:**
-

**Problems encountered:**
- (None today) etc

**Root cause at the register level:**
-

# 2026-07-27

**Morning:**
- Wrote an SPI driver README.

**Evening:**
- Finished a M95320 driver README.
- Finished the test harness for this project README.
- Wrote a LinkedIn post about verification of the fault paths.

**Problems encountered:**
- (None today) etc

**Root cause at the register level:**
-

# 2026-07-26

**Morning:**
- Soldered 4 M95320WT EEPROM with SOP-to-DIP adapters.
- Built an electrical circuit on the breadboard of the Blackpill, the EEPROM and two LEDs. Tested it.

**Afternoon:**
- Tested the circuit with a multimeter.
- Flashed and tested the program on bare-metal. It works.
- Tested the fault branch as well. Works.
- Enhanced the learning plan.

**Evening:**
- Wrote the descriptions of bugs and interesting moments happened during the SPI + M95320 drivers development.

**Test harness:**
- Not particularly a problem, but found out that the test harness in main loop did not have delays after the led_off, what made the LED immediately go back to the ON state. No visible toggle. After adding some delay after the led_off, there are distinguishable ON and OFF LED states.
- Tested the fault branch of the test harness by placing data_arr[0] = 0xF1 deliberatly before the first comparison between the read byte and the byte that was "written" to the EEPROM. As expected, the program went to the fault mode, the green LED silent completely, the red LED blinking infinitely.

**Root cause at the register level:**
- 

**Lesson learned:**
- You need to verify the test harness before and during its execution.
- Break the function/test harness deliberately to see if the parts of its are reachable and executing correctly.

# 2026-07-25

**Morning:**
- Enhanced EEPROM functions, implemented eeprom_write_byte function.
- Rewrote spi_transfer function.
- The M9520 EEPROM driver v.1.0 is done. main() is next.

**Evening:**
- Implemented the main(). Will solder the M9520 EEPROM tomorrow. Will test it, debug and complete in the Journal all bugs, fixes and interesting parts of the project.

**Problems encountered:**
1. Bug: WRITE_INSTRUCTION opcode collision with WRDI
**Symptom:** Silent write failure - data never changes, no error raised. WIP bit never goes high after eeprom_write_byte() call.

**Root cause:**
- WRITE_INSTRUCTION defined as 0x4 - same value as WRDI_INSTRUCTION. Correct WRITE opcode is 0x2.
- Every eeprom_write_byte() call transmitted Write Disable opcode instead of Write to Memory Array. EEPROM decoded it, reset WEL, entered deselect wait state. No write cycle triggered.
- WIP never goes high because WIP only asserts during WRITE or WRSR instructions - WRDI does not trigger it.

**Fix:** #define WRITE_INSTRUCTION 0x2

2. Bug: eeprom_read() address bytes pulled from uninitialized output buffer

**Root cause:**
- address parameter never referenced in function body. tx[1] and tx[2] populated from result - the output buffer - which contains uninitialized stack garbage at that point.
- EEPROM received two random stack bytes as  memory address. Per Table 4, those bits directly select which of the 4096 byte locations gets read. Random address read, not intended one.

**Fix:** tx[1] = address[0] (MSB - top nibble unused, lower nibble), tx[2] = address[1] (LSB - A7:A0).

**Lesson learned:**
- Always acknowledge compiler unused-parameter warnings.

3. Bug: eeprom_read() - response buffer offset corrupting read data

**Root cause:**
- spi_transfer(tx, result, len) called with len = total transfer length (instruction + 2 address bytes + N data bytes.
- result[0], result[1], result[2] overwritten with garbage bytes from MISO captured during instruction and address phase. MISO is high-impedance until address is fully clocked in.
- Real EEPROM data starts at byte 4 onward - lands at result[3..N+2], not result[0..N-1] as caller expects.

**Fix:** Restructure eeprom_read() as well as spi_transfer() to support partial array handling, introducing the variables like rx_skip to handle how many elements to skip before writing to the RX array etc.

4. Bug: Comma operator instead of && in loop condition.

```c
for (uint8_t i = 3, i_payload = 0; i < transfer_length, i_payload < len; i++, i_payload++)
```

**Root cause:**
- I believed that it is a perfectly compilerable piece of code since all three clauses of the for loop use commas because there are two tracking variables.
- I found out that the loop continuation is controlled only by the second part of it: i_payload < len. i < transfer_length is silently discarded.

**Fix:**
- Change the comma to the && operator: i < transfer_length && i_payload < len. In this case, both conditions are evaluated and the loop continues only if both condition parts are true.

**Lesson learned:**
- Silent failure (no error, no WIP, no crash) is the hardest class of bug.
- Always check compiler warnings.
- Never assume that comma and && are interchangable :)

# 2026-07-24

**Morning:**
- Read the EEPROM M95320 datasheet Instruction section to grasp what it allows to do before writing the EEPROM driver.

**Evening:**
- Started implementing M9520 EEPROM driver: eeprom_read, eeprom_write_enable and eeprom_wip_poll functions first versions.

**Problems encountered:**
- (None today) etc

**Root cause at the register level:**
-

**Lesson learned:**
-

# 2026-07-23

**Morning:**
- Developed and wrote spi_transfer function.
- Wrote a Linkedin post about NVIC priorities.

**Evening:**
-

**Problems encountered:**
- (None today) etc

**Root cause at the register level:**
-

**Lesson learned:**
-


# 2026-07-22

**Morning:**
- Wrote a `spi_init` function.
- Started to learn about GPIO OSPEEDR and breadboard's parasitic capacitance calculations.

**Evening:**
- Finished the spi_init function.
- Continued developing the SPI + EEPROM project: designed spi1_transfer function. 

**Problems encountered:**
- Definitely I need to read the Instructions section of the M95320 EEPROM to grasp it :)

**Root cause at the register level:**
-

**Lesson learned:**
-

# 2026-07-21

**Morning:**
- Finished learning theory about SPI: CMOS with NMOS and PMOS, full-duplex vs half-duplex, SPI's transmit functionality, push-pull (SPI) vs open-drain (I2C).

**Evening:**
- Started developing the SPI + EEPROM M95320-W project: added SPI struct and addresses to the stm32f411.h, started developing the program logic.

**Problems encountered:**
- (None today) etc

**Root cause at the register level:**
-

**Lesson learned:**
- SPI is fast, but is ineffective for long-distance communications.

# 2026-07-20

**Morning:**
- Started learning SPI: Serial Peripheral Interface.

**Evening:**
- Continued learning about SPI: its modes, the lines, the status register flags, its pros and cons.

**Problems encountered:**
- (None today) etc

**Root cause at the register level:**
-

**Lesson learned:**
-

# 2026-07-19

**Morning:**
- Added the bug descriptions to the Journal logs.
- Wrote a Linkedin post about I2C + BMP280 Interrupt-Driven project.
- Cleaned a bit my Linkedin profile.

**Afternoon:**
- Wrote a README for I2C driver.

**Evening:**
- Wrote a README for BMP280 driver.

**Problems encountered:**
- (None today) etc

**Root cause at the register level:**
-

**Lesson learned:**
-

# 2026-07-18

**Morning:**
- Final UART and race ISR_EV bugs found and fixed.
- Tested the interrupt-driven I2C + BMP280 program. It works.

**Afternoon:**
- Started completing the JOURNAL entries with the debug info.

**Problems encountered:**
1. Bug: Stale DR read captured as fake data[0] - repeated-start BTF reentry corrupting RX buffer.

**Symptom:** `raw_calib[0] == 0x88` (== `BMP280_REG_CALIB_START`), `raw_adc[0] == 0xF7` (= `BMP280_REG_PRESS_MSB`). Both independent burst reads: byte index 0 of received buffer exactly equals the register address byte transmitted in the write phase, not real sensor data. Systemic to all N>=3 `I2C_TX_RX` reads.

**Root cause at the register level:**
- In the TX_RX write-phase BTF branch, ITBUFEN is enabled and `hi2c.phase` is flipped to I2C_TX_RX_READ - but `hi2c.state` is never written. State remains at whatever it was holding entering the branch.
- BTF is a level flag. The repeated START condition doesn't clear BTF intantaneously - START takes real bus time to generate. ITBUFEN is already open.
- ISR re-enters immediately. Guard checks `state` - state was never transitioned to anything the guard rejects. Guard passes.
- Now inside the ISR with `phase == I2C_TX_RX_READ`, `RxLength >= 3`, `index == 0` - no tail-end index matches. Falls through to the mid-burst fallback `else` branch.
- Fallback reads DR into `pRxBuffPtr[0]`. But no real SB/ADDR/RXNE event has occurred yet - DR still physically holds the register address byte from the write phase. Fake byte captured as data[0].
- All subsequent bytes shift by one position. 24-byte calibratiion burst produces 24 bytes but starting from the wrong point - first real sensor byte lands at index 1, last real byte never captured.

**Secondary bug identified:**
- `I2C_Master_Transmit_Receive` still contains `hi2c.state = I2C_STATE_TX_ADDR` written before `CR1 |= START` - the same premature-state-write bug already fixed in `I2C_Master_Transmit` with `I2C_STATE_START_PENDING`. Fix was never propagated to this function. Classic example of fixing bug in one function without auditing structurally identical functions elsewhere.

**Fix - repeated-start reentry:**
- Transition `hi2c.state = I2C_STATE_START_PENDING` inside the write-phase->read-phase BTF branch, immediately after enabling ITBUFEN and writing the repeated START. This gives the ISR guard a state it rejects on reentry - same mechanism that protected the initial START from phantom SB handling.
- The repeated-START is electrically identical to the initial START: a request sent to hardware, waiting for genuine SB confirmation. `I2C_STATE_START_PENDING` is semantically correct for both.

**Fix - premature state write in `I2C_Master_Transmit_Receive`:**
- Replace `hi2c.state = I2C_STATE_TX_ADDR` with `hi2c.state = I2C_STATE_START_PENDING`, written before `CR1 |= START`, matching the corrected pattern in `I2C_Master_Transmit`.

**Deferred - structural note for future:**
- The repeated-start implementation in this driver has an inherent window between write-phase BTF handling and genuine SB confirmation where the ISR guard must correctly reject reentry via state rather than phase.
Since the BTF flag is cleared by hardware once START or STOP condition is detected on the bus and in I2C_TX_RX case we are not explicitly clearing the BTF, but just issuing the REPEATED START after the ISR exit, the BTF flag is still set.
Since the BTF is still set when the ISR exits, the pending interrupt flag in NVIC has not been cleared, causing immediate re-entry.
The ISR immediately re-enters itself and hits the BTF once again for the same stale BTF flag.
The EV ISR guard checks hi2c.state == I2C_STATE_START_PENDING at entry and discards all re-entries while the repeated START is pending on the bus (observed in GDB: races on approximately 9 of every 19 repeated-start cycles).
The I2C_Master_* functions that issue START have I2C_PollHardwareBusy that takes up to 4 ms of time, so there are almost no races at all.
The ISR issuing START has no time-buffer at all.
The issue is just frequent, but cosmetic - no side effects if the guard is present.

- Marked in code comments for the future examination and resolving.

**Lesson learned:**
- Fixing a bug in one function does not fix it in structurally identical functions. Always audit siblings after any structural fix.
- A phase transition without a corresponding state transition leaves the ISR guard blind. State and phase must move together at every architectural boundary - not just at transaction start and end, but at every mid-transaction pivot point that changes what the ISR is allowed to do next.
- DR holds its last written value until something reads or overwrites it. Any premature DR read - before a genuine hardware even confirms real data has arrived - captures stale contents, not sensor data. Hardware does not clear DR between write phase and read phase of a repeated-start transaction.

**Status: v3 interrupt-driven I2C driver - DONE by project bar.**
Happy path works. No bus hangs. No race conditions in current architecture. Defined error conditions handled.

# 2026-07-17

**Morning:**
- Continued debugging.

**Evening:**
- Continued debugging and chasing bugs: fixed Master_Transmit bug, found couples more. The full BMP + I2C program still does not work yet.

**Problems encountered:**
1. Bug: BTF->STOP branch firing twice per transaction - double STOP write corrupting next transaction's START.

**Symptom:** Program hangs after the first successful execution. UART prints calibration line once, then stalls. Second transaction's ADDR never arrives despite START being written.

**Root cause at the register level:**
- BTF is a level flag. It stays asserted until the physical STOP condition completes on the bus - not until CR1 STOP bit is written by firmware. Writing `CR1 |= (1 << 9)` takes zero CPU cycles; generating the actual STOP condition on SCL/SDA takes real bus time.
- `I2C_STATE_FINISHING` was not in the ISR guard's exlude list. ITEVFEN still enabled. ISR returned after writing STOP, BTF still physically asserted, NVIC immediately re-triggered the same handler.
- Second entry: `state == FINISHING`, `mode/index/TxLength` unchanged - same branch ran again, OR-ing `CR1 |= (1 << 9)` onto a STOP bit still mid-generation on the wire.
- Re-asserting STOP while the first STOP is still electrically resolving corrupyed the bus state. Next transaction's START landed on the top of an unresolved STOP condition - SB/ADDR sequence never produced a valid result.
- Fourth distinct race found during this session, all the same structural shape: guard exclude-list missing a state that the ISR can legitimately re-enter with state but matching conditions.

**Fix:**
- Added `I2C_STATE_FINISHING` to the ISR guard exclude list. Handler now returns immediately if state is `ERROR`, `IDLE`, `DONE`, or `FINISHING` - before taking any SR1 snapshot or entering any dispatch branch.

**Architectural note - exclude-list vs include-list:**
- Exclude-list requires a new entry every timea state is added or touched. Demostrated three times over in one session.
- Include-list (reject unless state is one of the few states where ISR has legitimate work: `TX_ADDR`, `RX_ADDR`, `START_PENDING`) is structurally safer - doesn't depend on remembering to update it after every state addition. Conversion deferred but noted.

**Validation:**
- Sustained clean UART output across multiple Init->ReadCalibration->Measuring cycles. No stall. No hang.

**Lesson learned:**
- Register writes that generate bus events are not instantaneous - this was already in the journal from the polling driver. The interrupt-driven driver re-learned the same lesson: STOP written to CR1 != STOP completed on wire. Any flag gated on STOP completion stays asserted until the wire confirms it.
- An ISR guard exclude-list has a known failure mode: every new state is a potential gap. If the project ever grows beyond the current state count, convert to include-list.
- Four bugs found this session, all the same shape - unguarded ISR re-entry under a flag that outlives the write that should have resolved it. The pattern is now fully internalized.

# 2026-07-16

**Morning:**
- Continued debugging. Started using bisection method by testing separate parts of the program. The BMP280_Poll is the problem. I2C driver is healthy.

**Evening:**
- Found several bugs, fixed them. Narrowed everything to just one function that breaks and one I2C part: pure transmit.

**Problems encountered:**
1. Bug: Intermittent TX_ADDR/index = 0 hang - root cause still open, systematic bisection in progress

**Symptom:** Intermittent hang with `hi2c.state == I2C_STATE_TX_ADDR`, `index == 0`, clean SR1, idle bus, no ER activity. Surfaces after variable time - sometimes seconds, sometimes minutes. Nine hypotheses tested and ruled out in one session.

**Bisection methodology:** Stripped the BMP280 layer entirely. Wrote a minimal test harness: tight loop calling `I2C_Master_Transmit_Receive` directly with the exact parameters as `BMP280_Measuring` - `send_length = 1`, `receive_length = 1`, status register `0xF3`, address `0x76`. `I2C_Process()` called inside the wait spin to advance state machine to DONE. UART counter printed each completed transaction.

**Result:** 24,000+ back-to-back N=1 transactions with zero gap, no gating logic, no `request_status` dance - zero hangs.

**Conclusion:**
- Bug does not live in i2c.c or the ISR chain independently.
- A more hostile timing pattern that `BMP280_Measuring` ever produces failed to reproduce the hang - the bug depends on something specific to the BMP280 state machine's interaction with the I2C driver.
- Scope narrowed: `bmp280.c` state machine logic - `request_status` gating, tick capture, measurement self-loop timeout, or the gaps between state transitions - is now the only remaining suspect.

**Next step:** Bisect the BMP280 layer itself. Remove pieces of `BMP280_Poll` incrementally to isolate which state transition or timing pattern is the actual trigger.

**Lesson learned:**
- When stuck after many failed hypotheses, bisection beats instrumentation. Simplify the system, not the observation.
- "It ran fine for a bit" is not a result. Cycle count is a result. 24,201 is a result.
- Clearing a suspect is as valuable as finding the bug. Nine ruled-out hypotheses plus one clean bisection result now bound the problem to a specific layer - that's not failure, that's the debugging process working.

2. Bug: TX BTF firing early - identical livelock shape as RX N>=3 bug, TX mode variant.

**Symptom:** Program hangs mid-transmission. Breakpoint on printf stops hitting. CPU captured is ISR re-entry storm. Secondary symptom observed earlier: mostly correct UART output with one scrambled fragment - same root cause, different timing: CPU spending almost all time trapped in re-entering ISR, occasionally letting main limp forward long enough to corrupt one printf mid-flight.

**Root cause at the register level:**
- In TX mode, BTF fires when the shift register has drained the last byte out onto the wire AND DR has not been refilled with the next byte yet - both registers empty simultaneously.
- For a 2-byte transfer at 16 MHz Sm-mode, the peripheral drains DR-then-shift-register faster than firmware refills DR via TXE. BTF fires at index == 1 (one byte early) before TXE gets a change to supply the second byte. This is apparently the normal timing outcome for this bus speed, not a rare race.
- BTF handler's `I2C_TX` case only had one condition: `index == TxLength`. At `index == 1` with `TxLength == 2`, no branch matched. No `else`. BTF flag never cleared. ISR re-entered immediately. Livelock.
- Identical bug shape to RX N>=3 mid-burst BTF - mutually exclusive dispatcher, one flag serviced per entry, no fallback for "flag asserted but firmware bookkeeping hasn't caught up".

**Fix:**
- Added `else` branch to `I2C_TX` BTF case: write next byte to DR (hi2c.Instance->DR = hi2c.pTxBuffPtr[hi2c.index++]), which both clears BTF and continues the the transmission.
- Before writing, check `index == TxLength - 1` - if this is the last byte, disable ITBUFEN first. Without this, a subsequent spurious TXE entry would fire after the last byte is written, since ITBUFEN would still be open.
- Sequence for 2-byte transfer confirmed correct: entry 1 - TXE writes byte 0 (`index 0->1`); entry 2 - BTF fires again (`index == TxLength`), original branch issues STOP, sets `I2C_STATE_FINISHING`; `I2C_Process()` calls `I2C_PollStopConfirmation`, reaches DONE.
- Fix generalizes correctly to any TxLength - fallback handles any mid-burst BTF, tail logic remains in the original branch.

**Validation:**
- Confirmed via GDB single-step: entry 1 TXE, entry 2 BTF fallback, entry 3 BTF STOP - exactly as designed.
- Stress test: repeated `I2C_Master_Transmit` alone, thousands of cycles, no hangs.
- Folded back into full `WriteCtrlMeas->Measuring` alternating test, then full `BMP280_Poll` cycle - confirmed stable.

**Lesson learned:**
- BTF in TX mode is not a "last byte" signal - it's a "both registers empty" signal. It can fire at any point where firmware falls one byte behind the peripheral. Never assume it only asserts at the end.
- The same dispatcher design flaw (mutually exclusive `if/else if`, no fallback when no branch matches) produces the identical livelock in both RX and TX paths. One architectural assumption - "this flag only asserts when I expect it to" - caused two separate bugs. Hardware does not respect firmware's timing assumptions.
- Scrambled UART output is not always a buffer or printf bug. If the CPU is spending 99% of its time trapped in an ISR storm, any printf that straddles the livelock onset will produce corrupted output. Blame the ISR before blaming the print.

# 2026-07-15

**Morning:**
- Debug continuation: found out the NVIC Priority bug. Fixed it.

**Evening:**
- Tested the program after the NVIC Prioriry fix - did not work.
- Continued debugging.

**Problems encountered:**
1. Bug: EV and ER interrupts both sitting at priority 0 - preemption model never existed in hardware.

**Symptom:** Entire documented architectural premise - "EV priority 38, ER priority 39, EV can preempt ER" - was never true in hardware. Those numbers were vector table positions, not execution priorities. At identical priority 0, neither handler can preempt the other. Once either starts running, it runs to completion regardless of what else becomes pending.

**Root cause at the register level:**
- Priorities were never explicitly set via `NVIC->IPR[]`. Both EV and ER defaulted to priority 0 after power-on reset.
- Vector table position determines dispatch order when both interrupts are simultaneously pending and neither is running - it has nothing to do with preemption. Preemption is controlled exclusively by `NVIC->IPR[]` values.
- At identical priority, if ER runs and holds a `CPSID I` critical section, everything is masked for the entire handler body - no priority-based partial masking to fall back on.

**Fix:**
- Set priorities explicitly via `NVIC->IPR[]`:
    - EV = priority 5 (higher, can preempt ER)
    - ER = priority 6 (lower)
- Shift value: `5U << 4` and `6 << 4` - STM32F4 implements 4 priority bits in the top nibble of each IPR byte, bottom nibble unused.
- Verified `NVIC->IPR` is declared as a byte array in the header (`IP[240]`), so `IPR[31]` and `IPR[32` correctly address IRQ 31 and IRQ 32 directly. Word-packed headers (`uint32_t[60])` would require `IPR[n/4]` indexing - wrong register entirely if confused.

**Lesson learned:**
- Vector table position != execution priority. Never confuse IRQ number with pereemption level.
- Default priority after reset is 0 for all interrupts - highest possible. If your architecture requires one interrupt to preempt another, you must set priorities explicitly. Assuming the hardware matches your design document is not verification.
- Always confirm NVIC->IPR array type in your header before writing priority values - byte array vs word-packed array produce completely different register targets for the same index.

# 2026-07-14

**Morning:**
- Continued debugging. Now there is a bus hung during Measuring phase: SB is fired, ADD phase never happens.

**Evening:**
- Continued debugging. Fount out the bug when during RX both BTF and RXNE are set mid-read since the firmware is not keeping up with the hardware.

**Problems encountered:**
1. Bug: ISR livelock - BTF firing mid-burst with no handler match
**Symptom:** EV handler re-entering itself hundreds of times per second. GDB shows CPU stuck at handler entry (`PC: 0x08000480`), never returning to main loop. SR1 = `0x44` - both BTF (bit 2) and RXNE (bit 6) set simultaneously. `hi2c.state == I2C_STATE_RX_ADDR`, `hi2c.index == 0`, `hi2c.RxLength == 24` (calibration burst read).

**Root cause at the register level:**
- ISR dispatcher is a strict `if / else if` chain - one branch per entry. BTF branch runs first, RXNE is never examined in the same entry.
- BTF handler for `RxLength >= 3` only has two cases: `index == RxLength - 3` and `index == RxLength - 2`. Neither matched at `index == 0`.
- No match -> switch falls through -> no DR read -> BTF and RXNE never cleared -> ISR returns with flags still asserted -> hardware immediately re-triggers the handler -> infinite livelock.
- Root assumption that was wrong: "BTF only ever asserts at the two tail-end bytes". That's a firmware assumption, not a hardware guarantee. BTF asserts wheneveer DR and the shift register both hold valid data - at any index - if firmware falls behind for any reason (debugger halt, priority contention, anything).

**Fix:**
- Added a third `else` arm inside the `RxLength >= 3` BTF case for mid-burst BTF: read DR into `pRxBuffPtr[hi2c.index]`, increment `index`, touch nothing else. No STOP, no ACK manipulation - just drain one byte and exit. Hardware moves shift register contents into DR, RXNE re-asserts, existing RXNE handler picks up the byte normally on the next entry.
- N = 2 (POS path) is immune - ACK already cleared and NACK committed before ADDR is released, so the second byte is NACKed by construction. No analogous fallback needed there.

**Lesson learned:**
- Hardware does not respect firmware's assumptions about when flags assert. BTF is a physical condition - DR and shift register both full - not a protocol-layer concept tied to "end of burst". Any mid-burst delay can trigger it.
- A dispatcher that takes exactly one branch per entry and does nothing when no branch matches is not safe - it silently converts an unrecognized flag combination into an infinite livelock with no visible symptom except "program stopped making progress".
- Always ask: if this branch matches but does nothing useful, does it at least clear the condition that triggered it? If not, the ISR will immediately re-enter.

# 2026-07-13

**Morning:**
- Started debugging.

**Evening:**
- Continued debugging.

**Problems encountered:**
- Debugging sucks. I love it though, because it sucks and it is hard.

1. GDB showing `OVR` flag set in SR1 and `hi2c.state == I2C_STATE_TX_ADDR` immediately at the first EV handler breakpoint after `load`. Spent time chasing OVR as a real bug.

**Root cause:**
- `load` in GDB/OpenOCD only rewrites flash contents. SRAM, CPU registers, and I2C peripheral registers are completely untouched. The previous debug session left the I2C peripheral in a broken half-transacted state and `hi2c` struct in SRAM with state values. `load` has no knowledge of any of that.

**Fix:**
- `monitor reset halt` before any debug session, not just `load`. That triggers a genuine core reset - re-runs startup code, zeroes `.bss`, reinitializes the peripheral registers from a known-clean state.

**Lesson learned:**
- `load` != reset. Never trust register values or global struct state after a bare `load` following a previously crashed or buggy session. Always reset before diagnosing. Chasing ghost state is the fastest way to waste debugging hours.

2. `I2C_PollHardwareBusy` had no timeout - a bare `while(1)` that spins forever if BUSY never clears. Entire interrupt-driven architecture collapses into a blocking spin at this one point.

**Root cause at the register level:**
- BUSY bit in SR2 stays asserted if the previous transaction's STOP condition didn't fully complete electricaly before the next transaction fired. PollHardwareBusy had no escape path - no timeout, no error reporting, no yield.

**Fix:**
- Added 4 ms timeout (not 3 ms - start tick can land one cycle before SysTick underflow, so one extra tick margin is required to guarantee minimum real wall-clock time).
- On timeout: write `error_code = I2C_ERROR_BERR` first, then assert SWRST (`CR1 bit 15`), then write `state = I2C_STATE_ERROR` last. Ordering matches the real BERR producer in `I2C_ER_IRQHandler` - the main loop's `I2C_Process` BERR branch assumes SWRST is already 1 when it sees that error code.
- Critical section (`CPSID I / CPSIE I`) wraps only the three writes - not the polling loop. Masking interrupts for the whole loop would mask SysTick, freezing the tick counter and making the timeout condition never true - an unconditional infinite loop with extra steps.
- NVIC ICPR clear not needed here - that clears a pendin EV interrupt latched mid-ISR. This path runs in main-loop context, no ISR was in flight.

**Lesson learned:**
- A single blocking helper can silently invalidate an entire non-blocking architecture. Every polling loop needs an exit condition that doesn't depend on hardware behaving correctly.
- Timeout budget must account for SysTick phase alignment, not just the nominal interval.
- Reusing an existing error code (`I2C_ERROR_BERR`) means inheriting all assumptions that code carries elsewhere. Match the full invariant - including SWRST state - or give it its own code.

# 2026-07-12

**Morning and afternoon:**
- Finished implementing BMP280 state-machine.
- Refactored busy-wait BMP280 functions to non-blocking.
- Adjusted the main loop to new BMP280 reality.
- Debugged the BMP280 driver.

**Evening:**
- Started debugging the I2C driver.

**Problems encountered:**
- Thought that even if the status-read transaction completes, the register `Status` of BMP280, bit 3 of it, is 0 (sensor genuinely finished converting - a legitimate success), but by coincidence this is also the poll cycle where SysTick_GetTick() - hbmp->measure_start_tick has just crossed the 15ms mark, the timeout is fired. But then realized that the timeout should only apply when the measurement is still ongoing, since the bit 3 is already telling decisively whether the sensor finished and there is no scenario where a completed measurement should also be judged late.
- BMP280_Init firing the same transaction repeatedly on every poll cycle instead of waiting for the result.

**Root cause at the register level:**
- Missing `hbmp->request_status = BMP280_REQUEST_FIRED` after the transaction was dispatched. The fired-flag guard at the top of the function never triggered, so every call to BMP280_Poll() fired a fresh I2C transaction directly into a busy bus.

**Lesson learned:**
- In a non-blocking state machine, firing a transaction and marking it as fired are not optional partners. If you dispatch without setting the flag, the next poll cycle has no memory that anything is in flight.

# 2026-07-11

**Morning:**
- Finished implementing Interrupt-Driven main loop with its error handling paths.
- Developed the state-machine for BMP280.c.

**Afternoon:**
- Started implementing the state-machine and refactoring the existing functions of the BMP280 driver.

**Evening:**
- Wrote a Linkedin post about ITBUFEN and my bug from yesterday.

**Problems encountered:**
- I thought the BMP280 driver would not require much changes. It seems I was wrong. State-machine + functions changes + polls :)

**Root cause at the register level:**
-

**Lesson learned:**
- Interrupts are hard. You will spend much more time designing the program than actually writing it :)
- I am using a state machine that depends on one I2C transaction per state. BMP280_TriggerMeasurements function had two I2C transactions. I have spent maybe more than an hour trying to grasp what do I need to do with that. 
I started to wrap the I2C transactions in different IFs, placed the I2C_STATE_DONE polling busy-wait loop after the first transaction. 
Only then I understand that I can split them in two functions and introduce another state to safely handle the interrupt-driven transactions.

# 2026-07-10

**Morning:**
- Finished implementing I2C_EV_IRQHandler.
- Debugged and fixed I2C_EV_IRQHandler.

**Evening:**
- Implemented interrupt-driven I2C_Master_Transmit and main loop (almost).

**Problems encountered:**
- Honestly, interrupts did not make much sense to me. But I've started grasping that topic. It is hard, but I love it!

**Root cause at the register level:**
-

**Lesson learned:**
- ITBUFEN does not change what SR1 reports. TXE and RXNE are set in SR1 by the shift-register/DR hardware logic regardless of ITBUFEN's value - that biy only controls whether the NVIC interrupt line gets pulsed for TXE/RXNE. So my attempt to use `(sr1_snapshot & (1 << 2) && ((cr2_snapshot & (1 << 10)) == 0))` to distinguish whether TXE/RXNE or BTF is really the cause of interrupt was not successful. 
So I removed the ITBUFEN check and just placed the BTF branch before the RXNE/TXE to prioritize the BTF when both it and the RXNE/TXE are set.
- STOP completion is not something the ISR can confirm in the same entry it writes the STOP bit - there is no "STOP was physically sent" interrupt, it has to be polled separately (SysTick-fenced timeout, checking hardware state).

# 2026-07-09:

**Morning:**
- Started implementing I2C_EV_IRQHandler and its state machines. I'm not quite sure what I am doing but it is ok :)

**Evening:**
- Continued implementing I2C_EV_IRQHandler: RxE and BTF state machines.

**Problems encountered:**
- (None today) etc

**Root cause at the register level:**
-

**Lesson learned:**
-

# 2026-07-08

**Morning:**
- Implemented GPIO Clock-banging sequence to drag the stuck peripheral through an infinite lock with SDA line held low.
- Implemented bit-banging STOP-issuing.
- Implemented a distiction between BERR recovery sequence and ARLO/AF recoveries. Since the BERR is a superset of ARLO and AF (if the bus has all three errors, handling BERR with SWRST clears all evidence of ARLO/AF and provides the ultimate recovery by reseting the peripheral and reinitializing it), we should handle BERR if available or if there is no BERR, ARLO/AF.
- Implemented the branching inside AF recovery sequence: if there are both ARLO/AF, then the MCU has lost its "controller status", so it is now a target. Targets perform "STOP conditions" by pulling off the lines letting them float. So the STOP issuing in the AF recovery is a redundant one if the MCU is a target.
- Fixed read-modify-write error flags clearing (hi2c.Instance->SR1 &= ~(1 << 9)). If hardware sets some other bit to SR1 in the handful of cycles between the read and the write-baco of one of those two RMW statements and the bit comes after the CPU has read the state of the SR1, but before it has written it modified back, CPU does not know that there is a new bit and that it should reread the register. It just modifies the old register value and writes it to the SR1. So the new bit is gone.
The solution: hi2c.Instance->SR1 = ~((1 << 13) | (1 << 9) | (1 << 5)). A single write to the SR1: bits 5 and 13 are reserved bits, writing 0 or 1 to them does nothing, but according to spect-compliance/MISRA hygiene we should write to them only their reset values (0x0000). 
Also bits 7, 6, 4 to 0 are read-only, so writing 1 to them does nothing. Other bits are write-0-to-clear, writing 1 to them has no harm whatsoever.


**Evening:**
- Started designing and developing the AF and ARLO main loop error branches with SWRST as a fallback path.

**Problems encountered:**
- (None today) etc

**Root cause at the register level:**
-

**Lesson learned:**
-

# 2026-07-07

**Morning:**
- Finished designing the I2C_ERR_IRQHandler. Started implementing the Handler.

**Evening:**
- Implemented I2C_Reinit() function.
- Added Interrupt enablement to both I2C_Init and Reinit.
- Created the first skeleton of I2C1_EV_IRQHandler.
- Almost finished implementing the main loop ERROR branching with explicit I2C_BERR branch that handles the GPIO Clock-Banging.

**Problems encountered:**
- (None)

**Root cause at the register level:**
-

**Lesson learned:**
- BSRR register in GPIO: it allows to change the state of individual pins atomically (in a single CPU instruction cycle) without using a read-modify-write operation (ODR mechanics).
- NVIC's Write-1-to-clear ICPR (Interrupt Clear-Pending Register) and ICER (Interrupt Clear-Enable Register): a direct write assignment instead of a read-modify-write (|=) operation.

# 2026-07-06

**Morning:**
- Continued designing the I2C ER_IRQHandler: BERR recovery that requires SWRST, NVIC_ClearPendingIRQ (for possible EV_IRQHandler interrupt), GPIO_IDR to check during the I2C reset phase if the SCL and SDA pins are high or low (if high, then the bus is free, because the external pull-up resistors pulled the line high).

**Evening:**
- Designed the Clock-bang recovery sequence (manual toggling of SCL line through GPIO) to drag the external sensor out of the forever locked state when it holds the SDA LOW.

**Problems encountered:**
- It is not a problem, but I did not know that there are so many things you need to think about when designing an IRQ handler :)

**Root cause at the register level:**
- SWRST (Bit 15 in CR1) should be 1 during the Clock-banging recovery sequence to preven a chaotic and unpredicable internal state of I2C after returning to MODER AF.

**Lesson learned:**
- Bit-banging and Clock-banging recovery sequence.


# 2026-07-05

**Morning:**
- Reread the whole design implementation conversation with Claude who acts like a strict tutor who only guides me and makes me think about everything myself, with no answers or code snippets from its side.

**Afternoon:**
- Implemented struct handler.
- Started developing ISR handlers EV and ERR and their timing issues. EV (priority 38) can interrupt ERR handler (priority 39) mid-write, so ordering rule index-then-state does not work.

**Evening:**
- Wrote a LinkedIn post about Normal-to-Normal memory accesses are not guaranteed to arrive in order.

**Problems encountered:**
- Too many interrupt problems. I am tired of them xD
- Still have difficulties understanding e.g. I2C_EV interrupt that can interrupt I2C_ERR handler because of higher interrupt priority. But I am fighting.

**Root cause at the register level:**
-

**Lesson learned:**
- The transitioning from the wait busy polling to the interrupt-driven architecture - need to think about many things: timing, contexts, possible interruptions of other ISRs etc.
- Two I2C interrupts handlers with different priorities create interrupt mid-write problem.

# 2026-07-04

**Morning:**
- Finished developing the I2C thread-safety and receive sequencing for the Interrupt-Driven Architecture.
- Developed Transmit and Receive transaction types in Interrupt-Driver Architecture.
- Started developing the Master_Transmit_Receive's repeated-start handoff - the point where ISR is running in TX-phase and has to pivot into RX-phase without returning to the main loop in between.

**Evening:**
- Finished developing the Master_Transmit_Receive's repeated-start handoff.

**Problems encountered:**
- (None today) etc

**Root cause at the register level:**
-

**Lesson learned:**
- Memory regions, types and attributes: memory system ordering of memory. It is fascinating that even Normal-to-Normal accesses are not guaranteed to be in order.
- DMB vs DSB: DMB ensures that ongoing memory transactions completely before  subsequent memory transactions, meanwhile DSB ensures that ongoing memory transactions complete before subsequent instructions execute. Their gigantic architectural costs difference: DMB takes roughly 1-2 CPU cycles on M4, DSB can take from 4 to 20+ CPU cycles depending on the bus congestion. For the time-critical ISRs, it is enormous difference and a gamechanger.
- Guaranteed minimum time: to guarantee that a least one full millisecond of real wall-clock time has physically elapsed, regardless of how badly the snapshot aligns with the clock phase (is was made 1 CPU cycle before underflow - the real time of 62.5 ns, or immediately after the reload - the real time 1 ms), the best solution is to always budget a minimum tick count of 2.

Guaranteed Minimum Time = (Budgeted Ticks - 1) * Tick Period.

So if the budget is 2 ticks: the worst-case is (2 - 1) * 1 ms = 1 ms minimum guaranteed wait.
- Within a single ISR execution, there is no way it can interrupt itself. For the I2C Event IRQ Handler at this point of the program development, there is no second reader that can observe an incomplete state update, the main loop is frozen, so no danger is around. 
Also noted: there is a hazard posibility in the future code expansion: when we add DMA, the DMA countroller could read phase independently of the ISR, so that 1-2 cpu clock cycle window between the index update and the phase update could bring problems. For now there is no current race, but preserved ordering discipline is case a second bus master is introduced.
- Ordering discipline: index-then-state - introduced because the main loop could be caught mid-read by an ISR firing at an arbitrary instant.

# 2026-07-03

**Morning:**
-

**Evening:**
-

**Problems encountered:**
- (None today) etc

**Root cause at the register level:**
- 

**Lesson learned:**
-

# 2026-07-02

**Morning:**
- Continued to develop the Interrupt-Driven Architecture for I2C driver.

**Evening:**
- Continue developing and tracing possible race conditions, parts of code that requires critical sections and interrupt prioriries of ISR.

**Problems encountered:**
- (None today) etc

**Root cause at the register level:**
-

**Lesson learned:**
- Interrupts are hard. You cannot guarantee that everything would happen just like you predicted, because you never know when one interrupt would stretch a bit and then would be interrupted by the interrupt with higher priority (lower number = higher priority). 

# 2026-07-01

**Morning:**
- Finished debugging the I2C BMP280 Temperature Pressure Readings program. Fixed the last remaining problem. Now it works, printing the readings in human-readable format over UART with 115200 baud rate.
- Wrote a LinkedIn post about RXNE vs BTF for the final byte in N >= 3 receive in I2C.

**Evening:**
- Started developing the Interrupt-Driven Architecture for the I2C BMP280 Temperature and Pressure Readings project.

**Bugs encountered:**
1. Back-to-back I2C transactions failing due to STOP not completing before next START.
**Symptom:** CDB stalls at line 282 in I2C_PollHardwareBusy immediately after entering I2C_Master_Transmit during BMP280_TriggerMeasurements execution. The function spins forever on SR2 BUSY bit never clearing. Minicom silent because no measurement has been triggered and made.

**Root cause:** 
1.Software: After successfully finishing the calibration data issuing over the lines and its reconstruction, the CPU initialized the UART driver and entered the TriggerMeasurements function. The bus was still BUSY. After receiving the last N-1 byte during the calibration data receiving, the function did not wait for the BUSY condition being detected by the hardware. It exited immediately.

2. Electrical: After STOP is generated, BUSY clears only when SDA and SCL both return to their HIGH state. On my breadboard, I have 4.7 kOhms external resistors and 10 kOhms external resistor on the BMP280 chip. The rise time of an open-drain line is goverened by RC - the pull-up resistance times the bus capacitance. The resistance in parallel equals (10 kOhms * 4.7 kOhms) / (10 kOhms + 4.7 kOhms) = approximately 3.2 kOhms. 
RC = 3.2 kOhms * 100 * 10^(-12) = 0.32 microseconds = 320 ns. 1 CPU's cycles = 1 / 16 000 000 = 62.5 nanoseconds.

So 320 nanoseconds / 62.5 nanoseconds = approximately 5 CPU clock cycles until both the lines are HIGH.

**Fix:** After the last N-1 byte has been read from the DR, I added the loop while (I2C->CR1 & (1 << 9)) to wait until STOP bit in CR1 is cleared by hardware that means that the STOP is detected and the lines have returned to idle. Only then return from the HAL function.

**Lesson learned:**
- Register writes that generate bus events are not instantaneous. The gap between software writing a control bit and the physical electrical consequence completing is governed by bus physics, not CPU speed. Any function that generates STOP must confirm STOP completion before returning - otherwise the next transaction races against an electrically busy bus.
- Interrupt-Driven Architecture is hard to grasp and implement. But it is wonderful, because it sucks. So that's why I need to do it :)

# 2026-06-30

**Morning and evening:**
- Debugging of the I2C Temperature and Pressure readings.

**My thoughts about debugging:**
- Too much hung poll loops xD 
- Too much moments in which nanoseconds and microseconds made a difference.
- Now it breaks on BMP280_TriggerMeasurements function.

**Bugs encountered:**
1. CSB/SDO floating pins causing erratic bus behavior

Not specifically a bug because I fixed it before even flashing the program to the BlackPill. But simultaneously if I did not find out that I need to connect the CSB to 3.3V rail to get I2C mode and the SDO to GND to get the address 0x76, then I would have had the BMP280 chil that acts for some time like I2C chip, then like SPI chip, or even better: the I2C transactions would have ended with errors due to the fact, that no chip whatsoever has the address 0x76 (if at the moment the BMP280 had its SDO high, so the address 0x77).

In my mental model, I somehow omitted it and only debug session allowed me to fully grasp that if the BMP280 has 6 pins, all 6 of them are in use.

2. RXNE vs BTF for the final byte in N >= 3 receive.
**Symptom:** GDB stuck at the line 241: I2C_PollHardwareFlags called in I2C_Master_Transmit_Receive function during BMP280_Calibration.
RXNE never fires. Minicom silent since BMP280_Calibration is a part of BMP280_Init that should complete before UART2 initialization, so UART2 had never had an ocassion to initialiaze.

**Root cause:** RXNE signals that a byte has been transferred from the shift register into DR - but for the final byte, the master issues NACK, which tells the slave to stop driving SDA after the 8th bit, so the 9th clock pulse produces no valid data transition, the shift register never completes a transfer, and RXNE never asserts.

**Hardware consequence:** SCL is held low by the peripheral's clock stretching mechanism while the master polls indefinitely - the bus freezes.

**Fix:** For the final two bytes of an N >= 3 receive, BTF must replace RXNE - BTF fires when both DR and the shift register are simultaneously full, which happens before the ACK/NACK decision is made, giving software the deterministic window to clear ACK, read DR, set STOP, and read the final byte directly from DR without any further polling.

3. ACK clear timing relative to shift register state
**Symptom:** The CDB stalls at the BTF poll for byte N-2, not even reaching the DR read. The minicom still silent because UART has never been initialized yet.

**Root cause:** After the fix of the bug 2, the ACK bit clearing stays immediately after the main loop 0...N-3 exits - immediately after reading DR for byte N-3 (the last byte handled by the RXNE loop).
The I2C needs 90 microseconds for the byte (8 bits + 1 ACK/NACK). The CPU executes a single instruction in 62.5 nanoseconds. Between the last byte reading of the byte N-3 and the ACK clearing elapse 2-4 CPU cycles. 4 CPU cycles = 250 ns.
During that 250 ns the I2C pulled over the lines: 250 ns / 10 000 ns per bit = 0.025 bit (2.5% of the first bit out of 9). It means that ACK clearing arrives essentially at the very start of that byte's transfer, not after it. It is too early.
Clearing ACK here causes the master to NACK byte N-2 itself, not byte N-1 as intended.

**Fix:** The reference manual for STM32F411 presents a general sequence for N > 2 byte reception, from N-2 data reception:
• Wait until BTF = 1 (data N-2 in DR, data N-1 in shift register, SCL stretched low until data N-2 is read)
• Set ACK low
• Read data N-2
• Wait until BTF = 1 (data N-1 in DR, data N in shift register, SCL stretched low until a data N-1 is read)
• Set STOP high
• Read data N-1 and N.

For my receive transmission (0...N-2) for bytes N-2 and N-1 it simplifies to:
• BTF wait
• ACK clear 
• DR read (byte N-2) 
• STOP
• DR read (byte N-1).

**Lesson learned:**
- Debugging is hard. Maybe it is the most time-consuming activity in embedded. You need to trace down what does not work. And it sucks :) Love it :)
- CSB and SDO must be connected to VCC/GND depending on what configuration you need. With these pins floating, the bus behaves erratically and unpredictably.
- The ACK/NACK decision for a byte is made at the transition point - the moment that byte moves from the shift register into DR (freeing the shift register for the next incoming byte). That's when the 9th clock pulse fires and the hardware samples whatever value is currently in the ACK bit. This is also why the 0 to N-3 loop never needed to think about ACK explicitly - it defaults to 1 (set during init), and every byte transitions shift-register-to-DR with ACK=1 automatically, requesting the next byte.

# 2026-06-29

**Morning:**
- Implemented BMP280 Init function.
- Developed and implemented a testing loop inside main.c.
- Fixed all the linking issues before the flashing to the BlackPill. 

**Evening:**
- Dismantled the previous circuit on the breadboard.
- Constructed a new circuit for th project testing:  BlackPill's B6 (SCL) connected to row 42, B7 (SDA) connected to row 43. The BMP280 sits on rows 40-45 (40 - VCC, 41 - GND, 42 - SCL, 43 - SDA, 44 -CSB, 45 - SDO)). before SDA and SCL wires on rows 42 and 43 (before the BMP280) there are two resistors 4.7K ohms connected SCL to 3.3v power rail and SDA to 3.3v power rail. CSB connected to 3.3V because it is I2C, SDO is connected to GND rail because the address is 0x76.
The UART-USB adapter has 4 pins (VCC, GND, TXD, RXD). GND is connected to GND rail. TXD is connected to PA3 (RX2) breadboard row. RXD is connected to PA2 (TXD) breadboard row. VCC is not connected because the adapter connected by USB.

**Problems encountered:**
- uint8_t etc. appeared undefined after assemlying the entire program. Changed the compiler in "c_cpp_properties.json" from "clang" to "arm-none-eabi". A trivial issue, but it was suprisingly to me that `uint8_t` etc can be undefined :)
- Other errors during compilation process. Fixed all of them by including missing header files or standard libraries.

**Root cause at the register level:**
-

**Lesson learned:**
- `<inttypes.h>` and portability solution to a potential cross-compilation problem: PRId32 and PRIu32.
- Linking stage may be even trickier that the process of writing the program.

# 2026-06-28

**Morning:**
- Wrote the JOURNAL entry for 27.06.
- Implemented BMP280 Calibration function.
- Developed and implemented SysTick reusable driver to use it in the BMP driver functions (BMP280 Trigger Measurements function).

**Evening:**
- Implemented BMP280 Trigger Measurements function.
- Implemented BMP280 Read Measurements function.
- Implemented BMP280 Temperature and Pressure Compensate functions, alongside with the high-level BMP280 Calculate Data function that manages the Compensate calculations.

**Problems encountered:**
- Variable-Length Arrays: did not know that the C standard strictly forbids initializing a VLA at the moment of declarion.
- Forgot for a moment that in C arrays are initialized using curly braces {}, not square brackets :)

**Root cause at the register level:**
-

**Lesson learned:**
- BMP280 Driver: the necessesity of timeout handling if the status register is not changing to the "Measurement done!" state.
- Variable-Length Arrays and how to use them. Runtime length variable are not allowed to use with the VLA (uint8_t size = 2), so I needed to use compile-time constant (const uint32_t size = 2).
- Reminded myself how to initialize the arrays. It is trivial, but even that is forgottable a bit from time to time in a midst of new informations. 

# 2026-06-27

**Morning:**
- Implemented the header file bmp280.h.
- Started developing the driver file bmp280.c with Claude as my strict tutor who does not give me code but navigate me and lets me find answers myself.

**Evening:**
- Analyzed how to create embedded posts on Linkedin, how often (twice a week), how much time should I spend for a one post (10-20 minutes). I do not need to become a content maker, I have totally different goal. I just need to be consequent in posting twice a week about interesting things in my projects or about things I found hard to understand and grasp.

**Problems encountered:**
- I'm still not get used to the fact that I cannot just write registers from memory map to manipulate the BMP registers :) Because all I can do using it is to manipulate the Blackpils registers, not the external peripheral's one.

**Root cause at the register level:**
- BMP280 is an external chip. I have direct access only to the STM32F411 BlackPill. With BMP280 I should manipulate through that BlackPill and I2C protocol communication.

**Lesson learned:**
- Every communication, even a simple polling of a bit inside a particular register, in BMP280 requires I2C transaction. It is heavy xD

# 2026-06-26

**Morning:**
- Refactored all polling loops in the I2C driver by making it a separate function, optimizing all register reads to single-write and preventing the POS and ACK from clearing and re-enabling during Write trasactions.
- Developed a timeout SysTick mechanism via function pointer to provide abstraction to hook up different types of counters. SysTick timer is set for the next verstion, when I am going to move my poll loops to interrupt-driven solution.

**Evening:**
- Discovered that I need to take snapshots of what I am doing and use them in my upcoming Linkedin posts.
- Fixed lack of PE disenablement in I2C_init to prevent setting the I2C register bits with possibly ON PE bit after SWRST recovery etc.
- Explicitly cleared PUPDR register bits in I2C_init to make sure they are unset.
- Started developing the architecture of the BMP280 driver.

**Problems encountered:**
- 

**Root cause at the register level:**
-

**Lesson learned:**
- Single-Write vs. Read-Modify-Read. For the register like SR1/SR2 with its Write-0-to-Clear protection. Single-Write is wonderful.
- PE bit should be cleared explicitly in the top of the init function, not just be assumed to zeroed out after reboot etc.

# 2026-06-25

**Morning:**
- Implemented 2-byte receive I2C function with POS.
- Simplified "dummy" readings in order to clear the flags: if the register is read in a poll, there is no additional redundant read etc.

**Evening:**
- Rewrote polling functions to achive better unification and reusability.

**Problems encountered:**
- I am clearing the POS bit and re-enable the ACK bti unconditionally in the errror return ways. I guess I need to clear the POS only if it is set and re-enable the ACK only when it disabled.

**Lesson learned:**
- POS=1 shifts the ACK/NACK control point from RxNE (current byte in DR) to BTF (next byte in shift register). This is what makes it possible to NACK byte 2 while still receiving byte 1, without the CPU missing the timing window.

# 2026-06-24

**Morning:**
- Implemented I2C_Master_Transmit_Receive function.

**Evening:**
- Started debugging the driver. Encountered the POS bit in CR1.

**Problems encountered:**
- Realized that for 2 byte transaction, I need to involve the POS bit and its mechanics.

**Lesson learned:**
- The POS bit in CR1. Honestly, I did not know that it is cost-effective to handle separately not only one-byte receive transaction, but also two-byte receiving transaction.

# 2026-06-23

**Morning:**
- Finished I2C_Master_Transmit and implemented I2C_Master_Read functions.

**Evening:**
- Developed the I2C_Master_Write_Read (Master_Transmit_Receive) function. Implementation is next.

**Lesson learned:**
- I2C functions development.

# 2026-06-22

**Morning:**
- Implemented I2C initialization function.

**Evening:**
- Enhanced the init function.
- Started implementing Master_Transmit function.

**Problems encountered:**
- Difficulty to grasp how the I2C files and BMP280 files are connected since we are not writing the register of BMP280 like we are doing it with the STM32.

**Lesson learned:**
- I2C Registers.

# 2026-06-21

**Morning:**
- Finished developing the I2C Thermometer and Barometer Readings project.
- Started implementing the I2C driver.

**Evening:**
- Reread all the implementation process and details.

**Problems encountered:**
- Too much information :) It is awesome

**Lesson learned:**
- BMP280 transactions.

# 2026-06-20

**Morning:**
- Understood the mechanism behind SCL and SDA lines.

**Morning and evening**:
- Continued developing the I2C Thermometer and Barometer Readings project.

**Problems encountered:**
- (None today) etc

**Lesson learned:**
-

# 2026-06-19

**Morning and evening:**
- Continuing the development of the I2C Thermometer and Barometer Readings: timing and BMP280 registers.

**Problems encountered:**
- Well, it is not a problem, but it is hard. I love it :)

**Lesson learned:**
- BMP280 Bosch datasheets.

# 2026-06-18

**Morning:**
- Wrote the I2C type definition struct to my custom stm32f411 header file.
- Started developing the I2C Temperature and pressure project.

**Evening:**
- Continued the project development.
- Understood and calculated CCR and TRISE.

**Lesson learned:**
- I2C CCR and TRISE - timing registers.

# 2026-06-17

**Morning:**
- Soldered all new arrived chips.

**Evening:**
- Started developing the BMP280 Temperature and pressure reading project.

**Lesson learned:**
- BMP280.

# 2026-06-16

**Morning and evening:**
- Learned info about I2C: basic theory, MOSFET, edge cases, buses, logic analyzers, bit loop etc.
- Learned basic inforation about Half-duplex.

**Problems encountered:**
- A lot of information :) It is awesome, but a bit hard xD

**Lesson learned:**
- I2C.
- Buses.
- Half-duplex.

# 2026-06-15

**Morning:**
- Wrote a README.md for the ADC+DMA Sampling project.

**Evening:**
- Reread the README.md, fixed typos.
- Added the JOURNAL logs 08.06 - 15.06.

**Problems encountered:**
- I do not remember exactly what have I done a week ago lmao

**Lesson learned:**
- I need to write the Logs every day, not once a week, because I do not remember exactly e.g. what problems I had 6 days ago etc.

# 2026-06-13 & 2026-06-14

**All day** 
- Program revision. Logic understanding.
- Debugging on the breadboard with the Black Pill and a potentiometer.
- Some fixes intergration.

**Problems encountered:**
- The project has grown more than I expected :) Very many hidden details to know and notice. But it is how it is.

**Lesson learned:**
- Hardware bare-metal debugging.

# 2026-06-12

**Morning:**
- Finally finished the IRQ handlers. The project is basically done.

# 2026-06-11

**Morning:**
- Impemented ISRs (Interrupt Service Routine handlers) for the DMA1 and DMA2.

# 2026-06-10

**Morning:**
- Made the UART2 reusable driver more modular, developed ISR for DMA2_Stream0 with the Claude.

**Evening:**
- Implemented the DMA2 interrupt function and started writing the main loop.

# 2026-06-09

**Morning:**
- Continued implementing initialization functions in ADC+DMA Sampling project.

**Evening:**
- Finished ADC_init function.

# 2026-06-08

**Morning:**
- Started implementing the ADC+DMA Sampling projects: reread all architectural details and started implementing clock enabling mechanism.

**Evening:**
- Wrote the Clock initialization function

**Lesson learned:**
- ADC+DMA architectural details.

# 2026-06-07

**Morning:**
- Finished the potentiometer sampling project development with Claude as my strict tutor (that does not give me any code, just challenges me) - 9 hours in total.

**Evening:**
- Updated the Bought electronics list.
- Updated the JOURNAL adding logs 04.06 - 07.06.

**Problems encountered:**
- In general, no problems. But this development architecture session shows me that in automotive embedded writing code is the easiest part :) It is awesome!

**Lesson learned:**
- Architectural development.
- ADC + DMA.

# 2026-06-06

**Morning:**
- Learned theory about both the ADC and DMA.
- Started development of the potentiometer sampling project using the Claude Pro as my strict tutor who navigates and challenges me.
- Implemented the DMA and ADC typedef structs in my core header file.

**Problems encountered:**
- This project requires quite many registers and much knowledge. I like it :)

**Lesson learned:**
- ADC.
- DMA.

# 2026-06-05

**Morning:**
- Wrote READMEs.md for the Input Capture (project and reusable driver).

**Evening:**
- Bought necessary components for upcoming topics (I2C, SPI, ADC+DMA etc).
- Bought Claude Pro subscription.

**Problems encountered:**
- Realized I do not have a potentiometer for the ADC+DMA Sample project.

# 2026-06-04

**Morning:**
- Added a 104 (100 nF) ceramic capacitor in order to create RC filter to filter out mechanical switch bounces.
- Tested the circuit with a multimeter.
- Tested the program.
- Learned basic information about the retargeting system-layer functions.
- Made up the logs in the JOURNAL, describing all the events/details from the last 4 days.

**Evening:**
- Creating the reusable drivers structure with all completed drivers.
- Wrote READMEs.md for the PWM (project and reusable driver).

**Problems encountered:**
- None

**Lesson learned:**
- RC filters.

# 2026-06-03

**Morning:**
- Fixed UART.c due to the changes in the .h file.
- Redirected standard C print functions directly to mycustom UART driver hardware (or so I thought).
- Assembled the electrical circuit with a tactile push button, the Blackpill, 10K Ohms resistor, an UART-to-USB adapter.
- Started to debug the program via ST-LINK.

**Evening:**
- Continued debugging.
- Simplified the TIM3_IRQHandler.
- Moved Update/Interrupt enablement to the end of the Input Capture init function.
- Wrote `_write` function to override a weak and empty toolchain stub.
- The program has been flushed and works correctly -> I still need to filter mechanical switch bounces.

**Problems encountered:**
- Well, the debug sessions were not pleasant.
- My misunderstanding of toolchain stubs and where I should enable Capture/Compare Interrupt and Update Interrupt (DIER) bits caused me several hard hours :)

**Lesson learned:**
- Embedded debugging (ST-LINK).
- Retargeting system-layer functions like `_write`.

# 2026-06-02

**Morning:**
- Integrated NVIC to the Input Capture.

**Evening:**
- Integrated UART to the Input Capture.
- Redefined UART.h as a driver file.

**Problems encountered:**
- Forgot to enable NVIC interrupts.

**Lesson learned:**
- Custom libraries integration.

# 2026-06-01

**Morning:**
- Implemented the basic functionality of input capture
- Developed and implemented input button timestamps capture.

**Evening:**
- Developed the input capture interrupt test function.
- Started implementing the NVIC configuration struct.
- Learned offset calculation and the basics of hex math.

**Problems encountered:**
- Ambiguity of offsets: i did not know why and how they are calculated.

**Lesson learned:**
- NVIC register map.
- Offset calculation.
- HEX math.


# 2026-05-31 

**Morning:**
- Finished the PWM LED Dimmer.

**Evening:**
- Learned basic information about Input Capture and why do I need.

**Problems encountered:**
- Understanding of hardware mapping structs vs configuration handles;

**Lesson learned:**
- TIM hardware registers.


# 2026-05-30

**Morning:**
- Finished reading and fixing typos in the READMEs.md.
- Defined the hardware mapping structs for the LED Dimmer

**Evening:**
- Continued to work on the LED Dimmer

**Problems encountered:**
- None

**Lesson learned:**
- Basic aspects of PWM (Pulse Width Modulation).

# 2026-05-28, 2026-05-29

- I had been writing READMEs.md for my newest projects.

**Problems encountered:**
- Documentation is hard. It is brutal. But there is no way to omit it.

**Lesson learned:**
- Docs suck. But you still need to write them.


# 2026-05-27

**Morning:**
- Figured out that the LED is working perfectly at my breadboard since the circuit supplies between 1.3 mA and 5.9 mA to the LED. The LEDs in the kit I bought are rated all the way up to 20 mA for absolute maximum brightness, so running it at 1.3 mA - 5.9 mA means I am operating it in its power-saving indicator range.
- Debugged and tested IWDG library in combination with LED, ring buffer and UART libraries. 

**Evening:**
-

**Problems encountered:**
- (None today) etc

**Lesson learned:**
-

# 2026-05-26

**Morning:**
- Learned basics about IWDG (Independent Watchdog).
- Implemented a reusable IWDG library.

**Evening:**
- Tested and debugged UART polling transmitter with an USART-to-USB adapter.
- Started to test and debug UART interrupts project, encountered some problems with LEDs (half-bright).

**Problems encountered:**
- An LED brightly lights only at the top. Spent several hours to figure out what caused it.

**Lesson learned:**
- IWDG.
- Testing and debugging of UART.

# 2026-05-25

**Morning:**
- Finished UART interrupts.
- Implemented handling of ORE and FE errors.
- Implemented an atomic critical section in main to prevent race conditions.
- Implemented fully reusable architecture independent LED library.

**Evening:**
- Learned basics of the assembly startup file.

**Problems encountered:**
- It was quite hard to grasp all that race conditions stuff. But once understood, it started to make sense.

**Lesson learned:**
- ORE and FE error flags.
- Atomic critical sections and race conditions.
- Hardware abstraction layers.
- Startup files .s.

# 2026-05-24

**Morning:**
- Learn basic information about circular/ring buffers.
- Developed, implemented and tested an architecture-independent ring buffer in C.

**Evening:**
- Learned the foundation theory of UART Receivers;
- Decoded the ARM Cortex-M4 Core Architecture (mapped out the NVIC_ISERx) bit-assignment structure;
- Integrated an Interrupt-Driven UART Driver.

**Problems encountered:**
- Too compressed manuals (e.g. for the ARM Cortex-M4). I realised that you need to decode what is in it, because not everything is written explicitly.

**Lesson learned:**
- Ring/circular buffers;
- UART Receiver;
- ARM Cortext-M4 NVIC.

# 2026-05-23

**Morning:**
- Learned the basics of UART communication (Baud rate, frames, how data travels without a clock wire).
- Wrote a bare-metal program to configure USART2 on the Black Pill for transmitting data at 115200 baud.

**Evening:**
- Wanted to print an output of UART transmission to an OLED display, started writing the functionality to do so, but decided to hit pause on that to the moment I would learn I2C.

**Problems encountered:**
- STLINK/V2 does not have RX/TX ports (virtual COM port). Cannot test my UART transmit without it or an adapter. Ordered one.
- I2C is way more complex than UART/USART.

**Lesson learned:**
- Go next with OLED screens for the UART transmit when the time comes during the I2C topic (several topics from now).
- UART is a quite powerful protocol.

# 2026-05-22

**Morning:**
- Mastered the theory behind SysTick interrupts and ARM core exception vector handling (TICKINT and SysTick_Handler);
- Rewrote a busy-wait timer in the Button-Controlled LED Blink program with a non-blocking background hardware timer heartbeat (1 ms tick rate);
- Created an LED Blink program that toggles the LED every 10 button presses using edge detection and non-blocking timer driven by interrupts.

**Evening:**
-

**Problems encountered:**
- Non-blocking timers is a hard topic to understand, but I took my time to grasp its fundamentals.

**Lesson learned:**
- SysTick Interrupts;
- Static variables.


## 2026-05-21

**Morning:**
- Wrote a README.md for the Button-Controlled LED Blink project;
- Analyzed my overall progress;
- Reviewed remaining tasks in 24-month plan
- Started learning SysTick (polling)

**Evening:**
- Rewrote a busy-wait timer in the LED Blink program with a busy-wait countdown timer using SysTick. Now my delay function is more reliable and professional.

**Problems encountered:**
- it was quite hard to grasp the concept of SysTick internal hardware decrementing of the current value register (SYST_CVR). Leaving empty `while` loops feels weird at first.

**Lesson learned:**
- Documentation is hard to write and boring to structurize, but it is as important as code

## 2026-05-20

**Morning:**
- Button controlled LED blink working on hardware
- Integrated button debouncer to the project
- Fixed split power rail issue

**Evening:**
- Wrote the README.md for LED Blink Bare Metal program;
- Started writting the README.md for Button-Controlled LED Blink

**Probles encountered:**
- Pull-up resistor not connected to powered rail
- Button not connected to grounded rail

**Lesson learned:**
- Breadboard power and ground rails are split; must connect top and bottom.


### Past is to be added
 
