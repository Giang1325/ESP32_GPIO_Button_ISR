# ESP32 GPIO Button Interrupt (ESP-IDF)

Interrupt-driven push-button handling on the ESP32 using **ESP-IDF v6.1**,
with software debouncing and a small reusable `button` module that supports
multiple buttons through a callback table.

## Features

- GPIO falling-edge interrupts (buttons are active-low with internal pull-ups)
- IRAM-safe ISR (`IRAM_ATTR` + `ESP_INTR_FLAG_IRAM`) that only sets a flag
- Software debounce: wait until the pin has been quiet for 30 ms, then re-read
  the level, which rejects both press bounce and release bounce
- Reusable `button` module: one shared ISR, a static table of buttons
  (no dynamic allocation), and a per-button callback
- Callbacks run in task context, so they can safely log or do slow work

## Hardware

| Component | Connection |
|---|---|
| ESP32 DevKit (ESP32-WROOM-32, chip rev v3.1) | USB to PC |
| Button A | GPIO4 ↔ GND |
| Button B | GPIO18 ↔ GND |

No external resistors are needed: the internal pull-ups are enabled in firmware.

## Project structure

```
main/
├── main.c      # application: registers buttons and their callbacks
├── button.h    # public API of the button module
└── button.c    # ISR, button table, debounce logic
```

## How it works

```
Button press
   │  falling edge
   ▼
GPIO ISR service (ESP-IDF) ──► button_isr(arg = &table[i])
                                  │ record timestamp, set flag
                                  ▼
Main task loop ──► button_poll()
                     │ for each button with a flag:
                     │   quiet for ≥ 30 ms?  ── no ──► check again next loop
                     │   yes → clear flag → pin still LOW?
                     │                         ├─ yes → call callback(gpio)
                     │                         └─ no  → release bounce, ignore
```

Design notes:

- **ISR does almost nothing.** No `printf`, no `malloc`, no blocking calls.
  All real work happens in the task.
- **`volatile` is not atomic.** The edge timestamp is stored as `uint32_t`
  so reads and writes are single, atomic operations on the 32-bit CPU.
  Unsigned subtraction keeps time differences correct across wrap-around.
- **Read order matters.** `button_poll()` reads the edge timestamp before the
  current time, so `now - last` can never underflow if an edge arrives
  in between.

## Test results

| Test | Result |
|---|---|
| Polling without `vTaskDelay` | Task watchdog triggered on CPU 0 (IDLE0 starved) |
| Interrupt without debounce, 10 presses | 12 counts; the 2 extra came ~130–150 ms after a press, i.e. release bounce |
| Interrupt with debounce, 10 presses | 10 counts |
| Two buttons, 5 presses each, and pressing B while holding A | works as expectation |

## Known limitations / next steps

- The button task polls every 10 ms; a FreeRTOS semaphore or task notification
  would wake the task immediately.
- No long-press or double-click detection yet.