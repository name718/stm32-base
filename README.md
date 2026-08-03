# STM32F103C8T6 纯寄存器模块化基础工程

这是一套专为追求极致执行效率和代码掌控力的开发者设计的 **Bare-Metal (裸机) 纯寄存器** 工程模板。完全摒弃了臃肿的 ST HAL 库，采用层次极其清晰的目录架构，是作为未来各类业务项目派生 (Fork) 的绝佳通用基础仓库。

## 📁 极其优雅的目录架构

项目按应用层、中间件、驱动层和第三方依赖分层：

```text
├── build/                         # 编译输出（git 忽略）
├── docs/                          # 原理图、芯片资料和驱动说明
│   └── drivers/
├── scripts/                       # 编译、烧录、监听和依赖获取脚本
├── src/                           # 项目源码
│   ├── app/                       # 应用入口和业务逻辑
│   ├── middleware/log/            # 调试日志组件
│   └── driver/
│       ├── hal/                   # 驱动公共头文件
│       └── platform/stm32f1/      # STM32F1 寄存器级实现和设备驱动
├── lib/                           # CMSIS、STM32 HAL 等第三方代码
│   ├── cmsis/
│   └── stm32_hal_driver/
├── startup/                       # 启动汇编文件和链接脚本
├── cmake/                         # CMake 工具链配置
├── CMakeLists.txt
└── README.md
```

## 🛠️ 开发环境与依赖

本项目专为 Mac (及 Linux) 环境下的命令行/现代编辑器（如 Zed, VSCode）流派设计：

- `arm-none-eabi-gcc`：ARM 交叉编译工具链
- `cmake` & `ninja`：现代构建系统
- `stlink`：烧录与调试工具 (`brew install stlink`)
- `tio`：现代化的串口监听工具 (`brew install tio`)

## 🚀 编译与烧录

所有的高频操作都已经为你封装成了傻瓜式的 Shell 脚本，存放在 `scripts/` 目录下。

### 1. 编译代码

```bash
./scripts/build.sh
```

> **纯寄存器的威力**：由于没有任何 HAL 库的拖累，编译会在 0.1 秒内完成，且最终的 Flash 占用被极致压缩至不到 4KB！

### 2. 烧录固件

用四根杜邦线 (3.3V, GND, SWDIO, SWCLK) 连接 ST-Link 与开发板，然后运行：

```bash
./scripts/flash.sh
```

> **⚠️ 常见避坑指南**：如果你看到 `Failed to enter SWD mode`，通常是因为芯片内上一次错误的代码锁死了引脚。**解决绝招**：按住板子上的 `RESET` 键不放，敲下回车运行命令，在命令开始执行的瞬间松开 `RESET` 键。

## 📡 串口调试 (CH340)

我们在代码中巧妙地重写了 `_write`，使得你可以直接在代码中通过 `debug_println("变量值：%d", val);` 直接往电脑打印日志，并且自带**纯净文件名和行号**追踪。

### 1. 硬件接线 (CH340 模块)

请拔掉 CH340 上的 3.3V/5V 供电线（ST-Link 已经供电了，防止烧毁！），只接 3 根线：

- **GND** -> 核心板 **GND**
- **RXD** -> 核心板 **PA9** (TX)
- **TXD** -> 核心板 **PA10** (RX)

### 2. 查看日志

不需要你去手敲一长串命令，直接运行为你准备好的监听脚本：

```bash
./scripts/monitor.sh
```

该脚本会自动扫描 Mac 上的 `/dev/cu.usbserial-*` 并以 **115200** 波特率连接。

> **退出监听方式**：依次按下 `Ctrl + T`，松开后再按 `q`。
