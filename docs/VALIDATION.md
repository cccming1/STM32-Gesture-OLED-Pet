# Validation record — 2026-12-18

## Firmware build

Complete build using the STM32CubeIDE bundled Arm GCC 13.3, Cortex-M3/STM32F103xE, gnu11, -O0, -Wall -Wextra -Werror. All 23 C/assembly sources compile and link. ELF, HEX and BIN are generated.

| text | data | bss |
|---:|---:|---:|
| 32388 | 92 | 4276 |

Sizes are bytes from arm-none-eabi-size. The target has 512 KB Flash and 64 KB RAM. Clock setup remains internal HSI at 8 MHz. The included CubeIDE metadata was prepared for import; validation used the same compiler directly, not GUI automation.

## Host regression tests

Built with host cc, AddressSanitizer and UndefinedBehaviorSanitizer:

- Pet control: frame gating, horizontal limits, loss-of-hand stop, ignored directional actions, WAVE confirmation, one-shot event consumption, cooldown/rearming and HAL tick wrap.
- OLED: actual I2C command/data page writes, identical-frame skipping, clipping and sprite bounds, and complete redraw after an injected transfer failure.
- Sensor: startup register sequence, coordinate masks, presence thresholds, clearing failed samples, gesture flags and startup timeout.

The OLED test exports a simulated display image. docs/sprites.png is an atlas generated from the bundled bitmaps; docs/pet-preview.png is rendered from actual OLED command/data traffic in the test. Neither is a photograph of hardware.

## Hardware scope

The project is extracted from an earlier OLED gesture-pet implementation. The separate entry point, refactored startup and full standalone firmware have not been flashed again. Verify module power, I2C wiring/pull-ups, IDs, left/right direction, hand-loss behavior, WAVE timing and visible animation on the board. Mock tests do not establish physical sensor compatibility or response time.
