# STM32 Gesture OLED Pet

An animated OLED pet that follows horizontal hand movement and wags its tail after a WAVE gesture. Built for the ALIENTEK Elite STM32F103ZET6 board, a 128 x 64 SSD1306-compatible I2C OLED, and the existing 0x73 gesture module.

![OLED pet sprite atlas](docs/sprites.png)

Sprite atlas generated from the bundled bitmap data, not a photograph of hardware. The original pet artwork is preserved: idle, blink, two tail poses, four running poses facing right, and four facing left.

## Features

- Smoothed horizontal hand following; removing the hand stops movement.
- WAVE-only tail animation with a collection window, cooldown and one-shot action event.
- Idle blinking, running frames and dirty-column OLED updates.
- Modular application, sensor, animation and display code.
- English documentation, comments and serial logs.

UP/DOWN/rotation flags are diagnostic input. They do not trigger jumping, crouching or other independent actions. Reaching a target does not automatically start tail wagging.

## Hardware and wiring

| Peripheral | STM32 connection | Configuration |
|---|---|---|
| Gesture module SCL / SDA | PB6 / PB7, I2C1 | 100 kHz, 7-bit address 0x73 |
| OLED SCL / SDA | PB10 / PB11, I2C2 | 100 kHz, 7-bit address 0x3C |
| PC serial TX / RX | PA9 / PA10, USART1 | 115200 baud, 8N1, no flow control |
| Debug | PA13 / PA14 | SWD |
| Ground | Common GND | Shared by board and modules |

Use each module's specified supply and 3.3 V-compatible I2C/UART logic. Check onboard pull-ups and module labels before powering up. PB10/PB11 belong exclusively to the OLED in this project; disconnect other devices driving these pins. The board's USB_UART bridge can provide PC logs. USB_UART and ST-Link/SWD serve different purposes.

The gesture module was called MS7620 in the original working setup, with expected ID bytes `20 76`. Its exact chip/carrier revision has not been independently identified. This project preserves that module's existing bank-enable sequence; it is not a universal initialization package for every bare PAJ7620-family sensor. Startup logs the ID rather than accepting a product name as proof of compatibility.

The OLED driver targets SSD1306-style 128 x 64 page addressing. Other panel sizes or SH1106-style column offsets may require changes.

## Build and flash

### STM32CubeIDE

1. File → Import → General → Existing Projects into Workspace.
2. Select this repository directory. The project is named `Gesture_OLED_Pet`.
3. Refresh, clean and build, then flash the ELF with ST-Link/SWD.

The supplied source builds directly; Generate Code is optional. If regenerating from `Gesture_OLED_Pet.ioc`, retain `App_Init()` and `App_Update()` in main.c USER CODE sections. Application code stays in its own modules. The project uses internal HSI at 8 MHz without PLL, matching the earlier OLED implementation.

### Command line

Install Python 3 and an Arm GNU toolchain with newlib-nano (`nano.specs`). On macOS the script can use the complete toolchain bundled with STM32CubeIDE. Set `ARM_GCC` to select a compiler explicitly.

```sh
make
make test
```

Build outputs:

- `build/Gesture_OLED_Pet.elf`
- `build/Gesture_OLED_Pet.hex`
- `build/Gesture_OLED_Pet.bin` — load at `0x08000000`

Host regression tests require `cc` with AddressSanitizer and UndefinedBehaviorSanitizer. They use only the Python standard library and the C compiler. The firmware has no runtime dependency on a PC, Bluetooth module, TFT display, external font or other application project.

## Operation

Open the PC serial port at 115200 8N1, then reset the board. Expected startup messages include:

```text
OLED I2C2 0x3C: status=0
GESTURE I2C1 0x73: status=0 ID=20 76
Pet ready: horizontal follow and WAVE tail animation
```

Move a hand horizontally over the gesture sensor. Observe the `HAND` coordinates and presence status if direction or tracking needs tuning. Wave to trigger the tail animation and one `ACTION: WAVE` log. Removing the hand stops movement after the tracking timeout. No servo or other mechanical actuator is controlled.

If gesture startup fails, the display animation can still run; check the module and reset to retry. Display errors are rate-limited in the logs and later draws retry. Detailed behavior and tuning are described in [ARCHITECTURE.md](docs/ARCHITECTURE.md).

## Validation

The extracted firmware passes complete GCC compilation/linking with warnings treated as errors. Host tests cover animation gating, tracking limits, hand-loss stopping, WAVE timing and tick wrap; actual OLED page writes and cache recovery; and sensor register setup/decoding/failure paths. See [VALIDATION.md](docs/VALIDATION.md).

The control and sprite data come from the earlier OLED implementation. This standalone extraction has not been flashed to the physical board again, so electrical behavior and sensor calibration still require an on-board check.

## License

Original demonstration code and bitmap assets are covered by the root MIT license. ST HAL/CMSIS and generated support files retain their original licenses. See [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).
