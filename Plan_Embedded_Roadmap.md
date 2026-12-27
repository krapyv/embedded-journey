# Embedded Roadmap: Remaining Plan

**Goal:** junior automotive embedded job in Poland, then Germany
**Board:** STM32F411 until the end
**Updated:** 27 December 2026

Dates use the real pace so far, about two calendar weeks per plan week. Treat them as rough.

---

## Part 1: Must-haves

| Week | Topic | Project | Roughly |
|---|---|---|---|
| 5 (now) | Stack usage, overflow detection, runtime stats | Task monitor | until 3 Jan |
| 6 | LIN | Master + slave on two UARTs | January |
| 7 | FreeRTOS integration | **RTOS CAN sensor hub** | end of January |
| 8 | Layered code, READMEs, simple CI, first AUTOSAR evening | CAN node in 4 layers | early February |
| 9 | ISO-TP | **ISO-TP library** | late February |
| 10-11 | UDS: sessions, data, security, DTCs, error codes | **UDS server** | March |
| 12 | OBD-II, only 2-3 days | Small OBD-II simulator | around 1 April |
| 13 | DBC files, CAN tools, CAN FD concepts | DBC + decoder | April |
| 14-15 | Flashing over CAN | **UDS bootloader (flagship)** | until mid-May |
| 16-17 | MISRA basics, static analysis, unit tests | Tests and CI for ISO-TP and UDS | until mid-June |
| 18-19 | AUTOSAR Classic | Mini AUTOSAR-style CAN stack | until mid-July |
| 20 | ISO 26262, ASPICE, V-model | Requirements-to-tests table | end of July |

---

## Part 2: While applying and interviewing

| Week | Topic | Project |
|---|---|---|
| 21-24 | C++ basics | Small C++ driver layer |
| 25 | CAN on Linux in C, basic threads | Linux CAN tool with the CANable |
| 26 | How AURIX differs from STM32 | One page of notes |
| 27 | Spare | Whatever interviews show is missing |
| 28-30 | Interview practice, portfolio site | Mock interviews |
| 31-33 | Buffer | Only if needed |

At this pace, Part 2 could run to the end of 2027. That's fine: Part 1 is what gets you hired, and Part 2 can stop the day you sign a contract.

---

## Alongside the plan

- **Now:** 20-minute theory reviews when there is energy, and one project explained aloud each week.
- **Early February:** once the RTOS hub is done, write the CV and send the first one or two applications.
- **From 1 April at the latest:** regular applications.

---

## Next steps

1. Week 5: stack usage.
2. Next week: survey of 10 more automotive postings, one evening.
3. After the survey: update the full plan (`Plan_Embedded_v3.md`).
