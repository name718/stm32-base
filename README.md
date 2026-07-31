# STM32 裸机 CMake 项目开发指南 (STM32F103C8T6)

这是一个专为 STM32 (基于 ARM Cortex-M3) 设计的现代化、**脱离 CubeMX** 的纯 Bare-Metal (裸机) 项目模板。通过直接集成 ST 官方 HAL 库，并结合 CMake 与 Ninja，为你提供极致干净、高效的开发体验，同时对 Zed, VS Code, CLion 等现代编辑器具备完美的语言服务器 (LSP) 跳转支持。

---

## 📂 项目结构最佳实践

本项目采用了业界公认的 C/C++ 嵌入式工程结构，彻底实现了“第三方驱动”与“业务逻辑”的物理隔离：

```text
.
├── CMakeLists.txt        # 核心 CMake 构建脚本 (已配置好 C8T6 编译宏及库链接)
├── compile_commands.json # (自动生成) 编译数据库，用于 Zed / VS Code 完美解析头文件跳转
├── cmake/
│   └── toolchain.cmake   # ARM GCC 交叉编译工具链配置
├── Drivers/              # (官方库隔离区) 存放 ST 官方 HAL 库和 CMSIS 内核文件，请勿随意修改！
│   ├── CMSIS/            # ARM Cortex-M 核心头文件及 STM32F1 寄存器定义
│   └── STM32_HAL_Driver/ # 官方 HAL 库源码
├── include/              # (业务头文件区) 存放你自己写的 .h 文件及 hal_conf
├── src/                  # (业务源码区) 存放 main.c, 中断处理逻辑及业务 .c 文件
├── startup/              # GCC 汇编启动文件 (已内置 startup_stm32f103xb.s)
├── linker/               # MCU 链接脚本 (已分配 64KB Flash, 20KB RAM)
└── scripts/              # 自动化构建与烧录脚本
```

---

## 🛠 开发环境准备 (macOS)

在第一次开发前，请确保你已经安装了必要的交叉编译工具链和烧录软件：

```bash
# 安装 CMake 构建系统、Ninja 极速编译器以及 ST-Link 烧录工具
brew install cmake ninja stlink openocd

# 安装 ARM Cortex-M 裸机交叉编译器 (arm-none-eabi-gcc)
brew install --cask gcc-arm-embedded
```

*(注意：如果你在 Zed 编辑器中发现 `<stdint.h>` 等标准库标红，可以在 Zed 的 `settings.json` 中配置 clangd 增加参数：`"--query-driver=**/*arm-none-eabi*"`)*

---

## 👨‍💻 日常开发工作流 (三步走)

### 第一步：编写代码 ✍️
所有的业务逻辑都应该写在 `src/` 和 `include/` 目录下。
> **Tips:** 我们的 CMakeLists 配置了 `file(GLOB_RECURSE ...)` 自动扫描。这意味着你在 `src/` 里新建任何 `.c` 文件，都不需要手动修改 CMake 配置，系统会自动识别并参与编译！

### 第二步：一键极速编译 🔨
在终端（或编辑器自带的 Terminal）中，确保在项目根目录，运行：
```bash
./scripts/build.sh
```
脚本会自动调用 CMake 和 Ninja 开启多核极速编译。编译成功后，终端会打印出 RAM 和 FLASH 的内存占用情况。你的固件会被输出到自动生成的 `build/` 文件夹下（例如 `stm32_base_project.bin`）。

### 第三步：硬件接线与一键烧录 ⚡️
准备一个 **ST-Link V2** 烧录器，采用 **SWD 接口** 与你的 STM32F103C8T6 核心板连接。接线标准如下（只需要 4 根线）：

| ST-Link 引脚 | STM32 核心板引脚 |
| :--- | :--- |
| **3.3V** | **3.3V** (千万别接 5V，以免烧毁芯片) |
| **GND** | **GND** |
| **SWDIO** | **DIO** (或 SWDIO) |
| **SWCLK** | **CLK** (或 SWCLK) |

将 ST-Link 插入 Mac 的 USB 接口后，运行烧录脚本：
```bash
./scripts/flash.sh
```
该脚本会自动调用 `st-flash`，擦除旧程序，并将你刚刚编译好的固件刷写到起始地址 `0x08000000` 并自动复位运行。

---

## 📝 进阶说明

- **更改项目名称**：如果你想修改输出的固件名字，请去 `CMakeLists.txt` 的第一行修改 `project(xxx)`，并同步修改 `scripts/flash.sh` 中的 `TARGET_NAME` 变量。
- **引入第三方库**：如果要引入 FreeRTOS 或者屏幕驱动，建议在根目录新建 `Middlewares/` 或 `components/` 文件夹，并在 `CMakeLists.txt` 中通过 `include_directories` 和 `file(GLOB ...)` 将它们包含进来。
