# Architecture and tuning

## Module responsibilities

| Module | Responsibility |
|---|---|
| `Core/Src/main.c` | 8 MHz HSI clock, I2C1/I2C2/USART1 initialization, application hooks |
| `Core/Src/app.c` | Startup logs, sensor/display startup, polling and action consumption |
| `Core/Src/hand.c` | Gesture-module setup, coordinate/presence decoding and gesture flags |
| `Core/Src/pet.c` | Smoothed movement, WAVE collection/cooldown, sprite selection and one-shot events |
| `Core/Src/oled.c` | SSD1306 initialization, original bitmap assets, clipping and dirty-column writes |

The application consumes `Pet_TakeAction()` exactly once per loop and logs WAVE events. This API returns and clears a single pending event; it is not a persistent queue.

## Sensor input

I2C1 uses address 0x73. Startup waits up to approximately two seconds for an acknowledgement, selects bank 0, reads ID registers 0x00/0x01, then preserves the working register writes:

```text
EF = 01    select bank 1
72 = 01    enable module
EF = 00    select bank 0
41 = FF    enable direction flags
42 = 01    enable WAVE flag
```

Position data comes from bank 0 registers 0xAC..0xB8. X/Y use 13-bit fields; object size uses 12 bits. Presence requires size 8..900, brightness at least 5, and no-object count at most 8. Failed position reads return a zeroed sample; they do not create a valid hand position. Gesture flags come from 0x43/0x44.

## Animation timing

Current values in pet.h and pet.c:

| Setting | Value |
|---|---:|
| Input X range | 512..3584 |
| Horizontal sprite offset | -32..32 pixels |
| Target update interval | 200 ms |
| Position filter divisor | 5 |
| Target deadband | 4 pixels |
| Hand-loss timeout | 250 ms |
| Frame update gate | 40 ms |
| Running stride phase | 100 ms |
| Gesture collection minimum | 800 ms |
| Gesture maximum collection window | 1000 ms |
| Quiet interval for rearming | 1050 ms |
| Action cooldown parameter | 1000 ms |
| Busy/tail animation duration | 1200 ms |

Only the WAVE bit starts collection. A quiet-completion condition or the maximum window confirms the action; with the current values, the maximum window can be reached before the quiet interval. Direction flags can extend the observed raw-input activity but do not initiate an action themselves. A new action requires busy/cooldown completion and rearming after quiet input.

The Y input is intentionally ignored. Running uses a small built-in vertical gait; that is animation, not vertical hand following. Tune PET_MIRROR_X and the X range from actual HAND logs if orientation or calibration differs.

These are software thresholds, not measured latency or frame-rate guarantees. Blocking 100 kHz I2C transfers and serial logging affect observed animation speed.

## OLED transfers

Two 8 x 128 byte arrays hold the current and last successful frames. Only changed column spans are transmitted for each page. Identical frame requests skip transmission. Any failed command/data write invalidates the cache, causing a complete refresh on the next draw. Coordinates and sprite indices are bounded before rendering.

The standalone extraction removes unused environmental display pages, unrelated peripherals and old wrapper functions. The original pet motion state machine and 12 sprite bitmaps are preserved. Sensor startup and flag reads have been moved into hand.c; app.c replaces the earlier integrated main loop.
