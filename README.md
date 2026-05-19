# Zephyr RTOS Skeleton for STM32L496RGT6

English | [简体中文](README.zh-CN.md)

This repository is a small but complete Zephyr RTOS demo for a custom
STM32L496RGT6 minimum-system board. It is designed to show more than a bare
`while (1)` loop: the application uses Zephyr threads, a message queue, a timer,
a work queue, devicetree-based board description, and standard GPIO/ADC/I2C/UART
drivers.

The demo is intentionally compact so it can be used as a starting point for a
real STM32L496 Zephyr application.

## What It Demonstrates

- Custom Zephyr board support kept inside the application repository.
- LED blinking on a dedicated thread.
- Periodic ADC sampling on a dedicated thread.
- I2C 7-bit address scanning triggered by a Zephyr timer.
- I2C scan execution through a Zephyr work queue.
- Event delivery through `k_msgq`.
- Centralized UART console output from a logger thread.
- Minimal STM32L496RGT6 board bring-up with GPIO, USART1, ADC1, I2C1, and SWD.

## Hardware

This demo targets a custom STM32L496RGT6 board.

Board name:

```text
my_stm32l496_board
```

Netlist-derived connections:

| Function | MCU Pin / Peripheral | Notes |
| --- | --- | --- |
| MCU | STM32L496RGT6, LQFP-64 | 1 MB flash, 320 KB RAM total |
| LED | PC13 | Active low |
| UART console TX | PA9 / USART1_TX | 115200 8N1 |
| UART console RX | PA10 / USART1_RX | 115200 8N1 |
| ADC input | PA2 / ADC1_IN7 | Input range: 0 V to 3.3 V |
| I2C1 SCL | PB8 | External pull-up required |
| I2C1 SDA | PB9 | External pull-up required |
| SWDIO | PA13 | ST-LINK |
| SWCLK | PA14 | ST-LINK |
| NRST | NRST | Recommended for flashing/debugging |
| HSE | PH0/PH1, 8 MHz | Present, documented, not required for first bring-up |
| LSE | PC14/PC15, 32.768 kHz | Present, documented, not required for first bring-up |

The current board configuration uses HSI plus PLL for the system clock. HSE/LSE
are intentionally not required for the first firmware bring-up.

## Software Architecture

Runtime data flow:

```text
LED thread ─┐
ADC thread ─┼─> k_msgq ─> logger thread ─> UART console
I2C work  ──┘
    ↑
k_timer
```

Source layout:

```text
src/
├── main.c              Application startup
├── app_config.h        Demo timing, stack size, and thread priority
├── app_events.c/.h     Shared k_msgq event channel
├── app_led.c/.h        LED GPIO init and blink thread
├── app_adc.c/.h        ADC init and sampling thread
├── app_i2c_scan.c/.h   k_timer + k_work based I2C scanner
└── app_logger.c/.h     Logger thread consuming events from k_msgq
```

Board support lives in:

```text
boards/arm/my_stm32l496_board/
```

The application `CMakeLists.txt` sets:

```cmake
set(BOARD_ROOT ${CMAKE_CURRENT_SOURCE_DIR})
```

This keeps the custom board definition portable with the repository. You can move
or clone this project to another directory as long as `ZEPHYR_BASE` points to a
valid Zephyr installation.

## Requirements

On Windows, install and prepare:

- Python 3.12 or a compatible Python version supported by your Zephyr release
- Git
- CMake
- Ninja
- Zephyr SDK with `arm-zephyr-eabi`
- STM32CubeProgrammer for ST-LINK flashing
- A Zephyr workspace initialized with `west`

This repository contains the application and custom board definition. It does
not vendor the full Zephyr source tree, Zephyr SDK, or Python virtual
environment.

## Build

Activate your Zephyr Python environment and set `ZEPHYR_BASE`:

```powershell
cd C:\zephyr
.\.venv\Scripts\Activate.ps1
$env:ZEPHYR_BASE = "C:\zephyr\zephyrproject\zephyr"
```

Build with west:

```powershell
cd C:\zephyr\stm32l496-demo
west build -p always -b my_stm32l496_board .
```

You can also build directly with CMake and Ninja:

```powershell
cd C:\zephyr\stm32l496-demo
cmake -B build -GNinja -DBOARD=my_stm32l496_board .
cmake --build build
```

## VS Code CMake Tools

This repository includes a local VS Code CMake Tools configuration:

```text
.vscode/settings.json
```

It passes the Zephyr-specific arguments that plain CMake Tools does not know by
default:

```json
{
  "cmake.configureArgs": [
    "-DBOARD=my_stm32l496_board",
    "-DZEPHYR_TOOLCHAIN_VARIANT=zephyr",
    "-DPython3_EXECUTABLE=C:/zephyr/.venv/Scripts/python.exe"
  ],
  "cmake.buildDirectory": "${workspaceFolder}/build",
  "cmake.generator": "Ninja",
  "cmake.configureEnvironment": {
    "ZEPHYR_BASE": "C:/zephyr/zephyrproject/zephyr"
  }
}
```

Two common configuration errors:

- Missing `-DBOARD=my_stm32l496_board` causes `BOARD is not being defined`.
- Using the wrong Python causes `ModuleNotFoundError: No module named
  'jsonschema'` when Zephyr runs `scripts/list_boards.py`.

If you change these settings after a failed configure, run:

```text
CMake: Delete Cache and Reconfigure
```

The paths in `.vscode/settings.json` are machine-local. Update `ZEPHYR_BASE` and
`Python3_EXECUTABLE` if your Zephyr workspace is not under `C:\zephyr`.

## Flash

Connect ST-LINK to SWDIO, SWCLK, GND, target voltage sense, and NRST if
available.

```powershell
west flash
```

Equivalent CMake/Ninja target after a successful configure:

```powershell
cmake --build build --target flash
```

## Serial Console

UART settings:

- 115200 baud
- 8 data bits
- no parity
- 1 stop bit

Using Python miniterm:

```powershell
pip install pyserial
python -m serial.tools.miniterm COMx 115200
```

Replace `COMx` with the real serial port connected to PA9/PA10 through a
USB-UART adapter.

Expected output:

```text
STM32L496 Zephyr RTOS demo start
Features: threads, message queue, timer, work queue, GPIO, ADC, I2C
[logger] I2C scan done, found 0 device(s)
[logger] blink counter = 0
[logger] ADC PA2/ADC1_IN7 raw = 1234, 994 mV
[logger] blink counter = 1
```

Actual ADC values and I2C scan results depend on your hardware wiring.

## Porting Notes

If you use another STM32L496 board, review these files first:

- `boards/arm/my_stm32l496_board/my_stm32l496_board.dts`
- `boards/arm/my_stm32l496_board/my_stm32l496_board_defconfig`
- `src/app_config.h`

Do not blindly flash this board image to unrelated hardware. At minimum, verify:

- Exact MCU part number
- Flash and RAM size
- LED polarity and pin
- UART console peripheral and pins
- ADC input pin
- I2C pins and pull-ups
- Clock source
- SWD wiring and boot mode

## Common Issues

- `my_stm32l496_board` cannot be found: build from this repository root or make
  sure `BOARD_ROOT` still points to the project directory.
- `ZEPHYR_BASE` is not found: set it to your local Zephyr source directory.
- `dtc.exe` fails with an MSYS signal pipe error in restricted shells: run the
  build command in a normal PowerShell session.
- LED does not blink: verify PC13 wiring and active-low LED polarity.
- No serial output: verify USART1 PA9/PA10 wiring and crossed TX/RX connection to
  the USB-UART adapter.
- ADC reads 0 or full scale: verify PA2 is not floating, over-voltage, or driven
  outside 0 V to 3.3 V.
- I2C scan finds nothing: verify PB8/PB9 pull-ups, shared ground, device power,
  and the target device address.
- Flashing fails: check STM32CubeProgrammer CLI, ST-LINK driver, target power,
  BOOT0 state, and SWD wiring.

## License

This project is licensed under the MIT License. See [LICENSE](LICENSE).
