# 🖱️ USB HID 设备驱动DEMO

<div align="center">

![C](https://img.shields.io/badge/C-A8B9CC?style=for-the-badge&logo=c&logoColor=white)
![C++20](https://img.shields.io/badge/C%2B%2B20-00599C?style=for-the-badge&logo=cplusplus&logoColor=white)
![libusb](https://img.shields.io/badge/libusb-1.0-green?style=for-the-badge)
![Platform](https://img.shields.io/badge/Platform-aarch64%20Linux-blue?style=for-the-badge)

**一个基于 libusb 的轻量级 USB HID 设备（键盘、鼠标）驱动库，支持 C/C++ 双接口**

</div>

---

## ✨ 功能特性

- 🔌 **自动设备发现** - 根据 USB HID 协议自动扫描和识别键盘/鼠标设备
- 🖱️ **鼠标支持** - 读取鼠标按键状态、X/Y 移动量、滚轮滚动
- ⌨️ **键盘支持** - 捕获键盘按键输入，支持按键映射
- 🔄 **线程安全** - 使用互斥锁保护共享数据，确保多线程环境下的安全访问
- 📝 **灵活的日志系统** - 多级日志输出（DEBUG/INFO/WARN/ERROR），支持颜色、时间戳
- 🚀 **C++20 封装** - 提供现代 C++ 封装类，支持 RAII 和 `std::optional`
- 🔧 **交叉编译** - 支持 `aarch64-linux-gnu` 交叉编译，适用于嵌入式 Linux 设备

---

## 📁 项目结构

```
libusb/
├── Inc/                          # C 头文件
│   ├── usb_device_find.h         # USB 设备发现接口
│   ├── usb_keyboard_host.h       # 键盘驱动 C 接口
│   ├── usb_keyboard_map.h        # 键盘扫描码映射表
│   ├── usb_mouse_host.h          # 鼠标驱动 C 接口
│   └── util_log.h                # 日志系统
├── Incpp/                        # C++ 头文件
│   ├── usb_keyboard_wrapper.hpp  # 键盘 C++ 封装类
│   └── usb_mouse_wrapper.hpp     # 鼠标 C++ 封装类
├── Src/                          # C 源文件
│   ├── main.c                    # 程序入口
│   ├── usb_device_find.c         # USB 设备发现实现
│   ├── usb_keyboard_host.c       # 键盘驱动实现
│   ├── usb_mouse_host.c          # 鼠标驱动实现
│   └── util_log.c                # 日志系统实现
├── Srcpp/                        # C++ 源文件
│   ├── main.cpp                  # C++ 主程序逻辑
│   ├── usb_keyboard_wrapper.cpp  # 键盘封装类实现
│   └── usb_mouse_wrapper.cpp     # 鼠标封装类实现
├── Obj/                          # 编译输出目录
├── Makefile                      # 构建脚本
└── remote.mk                     # 远程部署脚本
```

---

## 🔧 依赖项

| 依赖库 | 版本 | 描述 |
|--------|------|------|
| **libusb** | 1.0+ | USB 设备访问库 |
| **pthread** | - | POSIX 线程库 |

提醒：依赖库需要自行交叉编译到/opt/aarch64-libs/目录下，详情见Makefile构建方式

### 编译器要求

- **GCC/G++**: 支持 C++20 标准
- **交叉编译器**: `aarch64-linux-gnu-gcc` / `aarch64-linux-gnu-g++`

---

## 🚀 快速开始

### 编译项目

```bash
# 编译
make

# 编译并远程部署
make deploy

# 编译远程部署并运行（通常行不通，需要root权限运行程序）
make run

# 仅上传 (不编译)
make upload:

# 仅运行
make run_only:

# 清理
make clean
```

### 运行示例

```bash
# 将编译产物部署到目标设备后运行,操控USB设备需要root权限
sudo ./usb_demo
```

---

## 📖 API 文档

### C 接口 (鼠标)

```c
#include "usb_mouse_host.h"

// 初始化鼠标驱动
bool UsbMouse_Init(UsbMouse_Info_t *info);

// 查找鼠标设备（返回设备数量）
int UsbMouse_Find(UsbMouse_Info_t *info);

// 启动鼠标监听
bool UsbMouse_Start(UsbMouse_Info_t *info, int interface_index);

// 获取鼠标状态
bool UsbMouse_GetStatus(UsbMouse_Info_t *info, mouse_data *data);

// 退出并释放资源
void UsbMouse_Exit(UsbMouse_Info_t *info);
```

### C 接口 (键盘)

```c
#include "usb_keyboard_host.h"

// 初始化键盘驱动
bool UsbKeyboard_Init(UsbKeyboard_Info_t *info);

// 查找键盘设备（返回设备数量）
int UsbKeyboard_Find(UsbKeyboard_Info_t *info);

// 启动键盘监听
bool UsbKeyboard_Start(UsbKeyboard_Info_t *info, int interface_index);

// 获取按键字符
int UsbKeyboard_GetChar(UsbKeyboard_Info_t *info, char *buff, int buff_length, char *res);

// 退出并释放资源
void UsbKeyboard_Exit(UsbKeyboard_Info_t *info);
```

### C++ 封装类

```cpp
#include "usb_mouse_wrapper.hpp"
#include "usb_keyboard_wrapper.hpp"

// ===== 鼠标 =====
UsbMouseWrapper mouse;

if (mouse.find_mouse()) {
    mouse.start_mouse(0);  // 启动第一个鼠标设备
    
    // 获取鼠标状态（返回 std::optional）
    auto status = mouse.get_mouse_status();
    if (status.has_value()) {
        printf("按钮: 0x%02x, X: %d, Y: %d, 滚轮: %d\n",
               status->buttons,
               status->x_move,
               status->y_move,
               status->wheel_move);
    }
}

// ===== 键盘 =====
UsbKeyboardWrapper keyboard;

if (keyboard.find_keyboard()) {
    keyboard.start_keyboard(0);  // 启动第一个键盘设备
    
    // 获取按键缓冲区
    std::string keys = keyboard.get_key_buffer();
    if (!keys.empty()) {
        printf("输入: %s\n", keys.c_str());
    }
}
```

---

## 📝 日志系统

本项目内置了一个功能丰富的日志系统：

```c
#include "util_log.h"

// 日志级别设置
clog_set_level(CLOG_LEVEL_ALL);          // 显示所有日志
clog_set_level(CLOG_LEVEL_ERROR);        // 仅显示错误
clog_set_level(CLOG_LEVEL_INFO | CLOG_LEVEL_ERROR);  // 组合使用

// 日志输出
LOG_D("调试信息: %d\n", value);    // Debug
LOG_I("普通信息: %s\n", msg);      // Info
LOG_W("警告信息\n");               // Warning
LOG_E("错误信息\n");               // Error
LOG_R("原始输出（无前缀）\n");     // Raw
```

### 日志配置选项

| 选项 | 描述 |
|------|------|
| `clog_set_color(bool)` | 启用/禁用终端颜色输出 |
| `clog_set_time(bool)` | 启用/禁用时间戳 |
| `clog_set_file_info(bool)` | 启用/禁用文件名和行号显示 |

---

## 🔬 数据结构

### 鼠标数据 (`mouse_data`)

```c
typedef struct {
    uint8_t buttons;     // 按钮状态位图 (左/中/右键)
    int8_t  x_move;      // X 轴移动量 (-128 ~ 127)
    int8_t  y_move;      // Y 轴移动量 (-128 ~ 127)
    int8_t  wheel_move;  // 滚轮移动量 (-128 ~ 127)
} mouse_data;
```

### USB 设备信息

```c
typedef struct {
    uint16_t vendor_id;      // 厂商 ID
    uint16_t product_id;     // 产品 ID
    uint8_t  interface_num;  // 接口号
    // ...
} UsbDeviceID_t;
```

---

## 🎯 使用场景

- 🎮 嵌入式游戏控制器
- 🤖 机器人遥控系统
- 🖥️ 无头 Linux 设备的 HID 输入处理
- 📊 USB 设备调试和分析工具

---

## 🛡️ 内存安全

本项目已针对以下内存管理漏洞进行了修复：

### 已修复的漏洞

| 漏洞编号 | 文件 | 问题描述 | 修复方案 |
|---------|------|---------|---------|
| **#1** | `usb_device_find.c` | 越界写入：检查数组容量前就写入 `interface_num` | 调整代码顺序，先扩展容量再写入数据 |
| **#2** | `usb_device_find.c` | 内存分配失败处理不当：`realloc` 失败后 `break` 导致资源泄漏 | 改为 `return` 并正确释放 config 描述符 |
| **#3** | `usb_device_find.c` | 初始化状态不一致：`malloc` 失败后 `capacity` 未置零 | 失败时设置 `capacity=0`，并在 `Find` 中检查 |
| **#4** | `usb_keyboard_wrapper.hpp` | 数据竞争：`thread_running` 未使用原子类型 | 改为 `std::atomic<bool>` |
| **#5** | `usb_mouse_host.c` | 返回值未检查：`libusb_get_device_list` 可能失败 | 添加返回值检查和错误处理 |
| **#6** | `usb_keyboard_host.c` | 悬挂指针：`libusb_free_device_list` 后指针未置空 | 释放后设置 `devs = NULL` |
| **#7** | `usb_mouse_host.c` | 资源泄漏：`claim_interface` 失败时未关闭 `handle` | 失败时关闭 handle 并置空 |
| **#8** | `usb_keyboard_host.c` | 资源泄漏：`claim_interface` 失败时未关闭 `handle` | 失败时关闭 handle 并置空 |
| **#9** | `usb_device_find.c` | 空指针风险：`UsbDevice_Free` 未检查 `device_ids` | 添加 NULL 检查后再释放 |
| **#10** | `usb_mouse_wrapper.cpp` | 上下文泄漏：析构时 libusb 上下文可能未释放 | 析构函数中确保释放所有资源 |
| **#11** | `usb_keyboard_wrapper.cpp` | 上下文泄漏：析构时 libusb 上下文可能未释放 | 析构函数中确保释放所有资源 |

### 内存管理最佳实践

本项目遵循以下内存管理原则：

1. **RAII 原则** - C++ 封装类使用析构函数自动释放资源
2. **空指针检查** - 所有指针操作前进行有效性验证
3. **原子操作** - 多线程共享变量使用 `std::atomic`
4. **资源配对** - `malloc/free`、`init/exit` 成对调用
5. **防御性编程** - 函数入口检查参数有效性
6. **错误路径清理** - 失败时释放已申请的资源，避免泄漏

---

## 📋 注意事项

1. **权限要求**: 在 Linux 上访问 USB 设备通常需要 root 权限，或配置 udev 规则
2. **设备占用**: 确保目标 USB 设备未被系统内核驱动占用
3. **静态链接**: 默认使用 `-static` 静态链接，确保目标系统无需额外安装依赖库

---

## 📄 License

MIT License - 详见 [LICENSE](LICENSE) 文件

---

<div align="center">

**Made with ❤️ for Embedded Linux**

</div>
