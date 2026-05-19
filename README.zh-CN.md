# STM32L496RGT6 Zephyr RTOS 应用骨架

[English](README.md) | 简体中文

这是一个面向自制 STM32L496RGT6 最小系统板的 Zephyr RTOS 示例工程。它不是只在
`while (1)` 里闪灯，而是刻意展示 Zephyr 应用的基本组织方式：线程、消息队列、
定时器、工作队列、devicetree 板级描述，以及 GPIO/ADC/I2C/UART 标准驱动。

这个工程保持小而完整，适合作为 STM32L496 上手 Zephyr 的起点，也适合继续扩展成
真实项目的应用骨架。

## 这个 Demo 展示什么

- 自定义 Zephyr board 放在应用仓库内部，方便随项目移动。
- LED 闪烁由独立线程负责。
- ADC 周期采样由独立线程负责。
- I2C 7-bit 地址扫描由 Zephyr 定时器周期触发。
- I2C 扫描运行在 Zephyr work queue 中，避免在定时器回调里做慢操作。
- 各功能模块通过 `k_msgq` 投递事件。
- 串口输出集中在 logger 线程中，避免多个线程直接抢着打印。
- 最小 STM32L496RGT6 板级支持：GPIO、USART1、ADC1、I2C1、SWD。

## 硬件连接

目标板是自制 STM32L496RGT6 最小系统板。

board 名称：

```text
my_stm32l496_board
```

根据网表整理出的连接关系：

| 功能 | MCU 引脚 / 外设 | 说明 |
| --- | --- | --- |
| MCU | STM32L496RGT6, LQFP-64 | 1 MB Flash，320 KB 总 RAM |
| LED | PC13 | 低电平点亮 |
| UART 控制台 TX | PA9 / USART1_TX | 115200 8N1 |
| UART 控制台 RX | PA10 / USART1_RX | 115200 8N1 |
| ADC 输入 | PA2 / ADC1_IN7 | 输入范围 0 V 到 3.3 V |
| I2C1 SCL | PB8 | 需要外部上拉 |
| I2C1 SDA | PB9 | 需要外部上拉 |
| SWDIO | PA13 | ST-LINK |
| SWCLK | PA14 | ST-LINK |
| NRST | NRST | 建议连接，方便下载和调试 |
| HSE | PH0/PH1，8 MHz | 板上存在，当前首版 bring-up 不依赖 |
| LSE | PC14/PC15，32.768 kHz | 板上存在，当前首版 bring-up 不依赖 |

当前 board 配置使用 HSI + PLL 作为系统时钟。HSE/LSE 已根据网表记录，但为了降低
首次点亮难度，暂时不强依赖外部晶振。

## 软件结构

运行时数据流：

```text
LED线程 ─┐
ADC线程 ─┼─> k_msgq ─> logger线程 ─> UART串口输出
I2C工作 ─┘
   ↑
k_timer
```

源码结构：

```text
src/
├── main.c              应用启动入口
├── app_config.h        周期、栈大小、线程优先级配置
├── app_events.c/.h     基于 k_msgq 的事件通道
├── app_led.c/.h        LED GPIO 初始化和闪烁线程
├── app_adc.c/.h        ADC 初始化和周期采样线程
├── app_i2c_scan.c/.h   基于 k_timer + k_work 的 I2C 扫描器
└── app_logger.c/.h     logger 线程，从消息队列取事件并打印
```

自定义 board 文件在：

```text
boards/arm/my_stm32l496_board/
```

工程的 `CMakeLists.txt` 中设置了：

```cmake
set(BOARD_ROOT ${CMAKE_CURRENT_SOURCE_DIR})
```

所以自定义 board 会跟着这个仓库移动。只要 `ZEPHYR_BASE` 指向有效的 Zephyr 源码
目录，这个项目可以放在电脑上的其它位置，也可以克隆到同事电脑上构建。

## 环境要求

Windows 下建议准备：

- Python 3.12，或你的 Zephyr 版本支持的 Python 版本
- Git
- CMake
- Ninja
- Zephyr SDK，并安装 `arm-zephyr-eabi`
- STM32CubeProgrammer，用于 ST-LINK 下载
- 已通过 `west` 初始化好的 Zephyr workspace

这个仓库只包含应用代码和自定义 board 定义，不包含完整 Zephyr 源码、Zephyr SDK
和 Python 虚拟环境。

## 编译

先激活 Zephyr Python 环境，并设置 `ZEPHYR_BASE`：

```powershell
cd C:\zephyr
.\.venv\Scripts\Activate.ps1
$env:ZEPHYR_BASE = "C:\zephyr\zephyrproject\zephyr"
```

使用 west 编译：

```powershell
cd C:\zephyr\stm32l496-demo
west build -p always -b my_stm32l496_board .
```

也可以直接使用 CMake 和 Ninja：

```powershell
cd C:\zephyr\stm32l496-demo
cmake -B build -GNinja -DBOARD=my_stm32l496_board .
cmake --build build
```

## VS Code CMake Tools

本仓库包含一个本地 VS Code CMake Tools 配置：

```text
.vscode/settings.json
```

它会补上普通 CMake Tools 默认不知道的 Zephyr 参数：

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

两个常见配置错误：

- 缺少 `-DBOARD=my_stm32l496_board` 会报 `BOARD is not being defined`。
- CMake 使用了错误的 Python，会在 Zephyr 执行 `scripts/list_boards.py` 时
  报 `ModuleNotFoundError: No module named 'jsonschema'`。

如果你是在一次失败配置之后修改了这些设置，请在 VS Code 里执行：

```text
CMake: Delete Cache and Reconfigure
```

`.vscode/settings.json` 里的路径是本机路径。如果你的 Zephyr workspace 不在
`C:\zephyr`，需要同步修改 `ZEPHYR_BASE` 和 `Python3_EXECUTABLE`。

## 下载

将 ST-LINK 连接到 SWDIO、SWCLK、GND、目标板电压检测脚，建议同时连接 NRST。

```powershell
west flash
```

如果已经完成 CMake 配置，也可以使用：

```powershell
cmake --build build --target flash
```

## 串口查看

串口参数：

- 波特率 115200
- 8 个数据位
- 无校验
- 1 个停止位

使用 Python miniterm：

```powershell
pip install pyserial
python -m serial.tools.miniterm COMx 115200
```

把 `COMx` 替换成实际连接到 PA9/PA10 的 USB-UART 串口号。

预期输出类似：

```text
STM32L496 Zephyr RTOS demo start
Features: threads, message queue, timer, work queue, GPIO, ADC, I2C
[logger] I2C scan done, found 0 device(s)
[logger] blink counter = 0
[logger] ADC PA2/ADC1_IN7 raw = 1234, 994 mV
[logger] blink counter = 1
```

ADC 数值和 I2C 扫描结果取决于你的实际硬件连接。

## 移植到其它 STM32L496 板

如果你使用的不是这块自制 STM32L496RGT6 板，优先检查这些文件：

- `boards/arm/my_stm32l496_board/my_stm32l496_board.dts`
- `boards/arm/my_stm32l496_board/my_stm32l496_board_defconfig`
- `src/app_config.h`

不要把这个固件直接烧录到无关硬件。至少确认：

- 准确 MCU 型号
- Flash 和 RAM 容量
- LED 引脚和有效电平
- UART 控制台外设和引脚
- ADC 输入引脚
- I2C 引脚和上拉
- 时钟来源
- SWD 接线和 BOOT0 状态

## 常见问题

- 找不到 `my_stm32l496_board`：请从本仓库根目录编译，或确认 `BOARD_ROOT` 指向项目目录。
- 找不到 `ZEPHYR_BASE`：请把它设置为本机 Zephyr 源码目录。
- `dtc.exe` 报 MSYS signal pipe 相关错误：在普通 PowerShell 中重新运行构建命令。
- LED 不闪：检查 PC13 接线和低电平点亮假设。
- 没有串口输出：检查 USART1 PA9/PA10 接线，USB-UART 的 TX/RX 需要交叉连接。
- ADC 一直是 0 或满量程：检查 PA2 是否悬空、过压，或输入超出 0 V 到 3.3 V。
- I2C 扫描不到设备：检查 PB8/PB9 上拉、共地、目标设备供电和地址。
- 下载失败：检查 STM32CubeProgrammer CLI、ST-LINK 驱动、目标板供电、BOOT0 状态和 SWD 接线。

## 许可证

本项目使用 MIT License。详见 [LICENSE](LICENSE)。
