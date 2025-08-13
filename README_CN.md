# dumyOS - 基于Cortex-M3/M4的轻量级实时操作系统

## 📖 项目简介

dumyOS 是一个专为 ARM Cortex-M3 和 Cortex-M4 微控制器设计的轻量级实时操作系统（RTOS）。它提供了基本的多任务调度、任务优先级管理、任务延时等功能，适用于学习嵌入式系统开发和各种MCU平台的小型项目应用。

## ✨ 主要特性

- 🚀 **轻量级设计** - 代码简洁，内存占用小
- 📋 **抢占式调度** - 支持基于优先级的任务调度
- ⏰ **任务延时** - 提供毫秒级任务延时功能
- 🔄 **任务让出** - 支持任务主动让出CPU
- 💾 **静态内存管理** - 所有任务栈空间静态分配
- 🎯 **硬件抽象** - 针对Cortex-M3内核优化

## 🛠️ 硬件要求

- **MCU**: ARM Cortex-M3 或 Cortex-M4 内核的微控制器
  - STM32F1xx, STM32F4xx 系列
  - NXP LPC 系列
  - Atmel SAM 系列
  - TI Tiva/Stellaris 系列
  - 以及其他 Cortex-M3/M4 内核的MCU
- **Flash**: 最小16KB
- **RAM**: 最小8KB
- **外设**: SysTick定时器、PendSV异常

## 📁 项目结构

```
dumyOS/
├── dumyos/              # 操作系统核心代码
│   ├── os.h            # 系统头文件
│   └── os.c            # 系统实现文件
├── src/                # 应用程序代码
│   ├── main.c          # 主程序文件
│   └── system_stm32f1xx.c # 系统初始化
├── startup/            # 启动代码
├── linker/             # 链接脚本
├── lib/                # CMSIS库文件
├── inc/                # 头文件目录
└── Makefile           # 编译配置
```

## 🚀 快速开始

### 编译环境

确保已安装以下工具：

- `arm-none-eabi-gcc` - ARM交叉编译器
- `make` - 构建工具
- `openocd` - 烧录工具（可选）

### 编译项目

```bash
# 克隆项目
git clone <repository-url>
cd dumyOS

# 编译项目
make

# 查看编译产物大小
make size

# 清理编译产物
make clean
```

### 烧录到开发板

```bash
# 使用OpenOCD烧录（需要ST-Link）
make flash
```

## 💻 API参考

### 系统初始化

```c
void OS_Init(void);                    // 初始化操作系统
void OS_Start(void);                   // 启动调度器
```

### 任务管理

```c
int OS_CreateTask(void (*task)(void *), // 任务函数指针
                  void *param,          // 任务参数
                  uint8_t priority,     // 任务优先级(0-31，数字越小优先级越高)
                  uint32_t *stack_mem,  // 任务栈内存
                  uint32_t stack_size_words); // 栈大小(字数)

void OS_Delay(uint32_t ticks);         // 任务延时(毫秒)
void OS_Yield(void);                   // 主动让出CPU
```

### 任务状态

```c
typedef enum {
    TASK_STATE_READY = 0,     // 就绪状态
    TASK_STATE_RUNNING,       // 运行状态
    TASK_STATE_SLEEPING,      // 休眠状态
    TASK_STATE_UNUSED         // 未使用状态
} task_state_t;
```

## 📋 使用示例

```c
#include "dumyos/os.h"

// 定义任务栈
static uint32_t task1_stack[128];
static uint32_t task2_stack[128];

// 任务函数1 - 高优先级任务
void high_priority_task(void *param) {
    while (1) {
        // 关键任务操作
        // GPIO控制或其他时间敏感操作
        OS_Delay(100);                  // 延时100ms
    }
}

// 任务函数2 - 低优先级任务
void low_priority_task(void *param) {
    while (1) {
        // 后台任务操作
        // 数据处理、日志记录等
        OS_Delay(1000);                 // 延时1秒
    }
}

int main(void) {
    // 系统初始化（MCU相关）
    SystemClock_Config();   // 配置系统时钟
    peripheral_init();      // 初始化外设

    // 操作系统初始化
    OS_Init();

    // 创建任务
    OS_CreateTask(high_priority_task, NULL, 2, task1_stack, 128);  // 高优先级任务
    OS_CreateTask(low_priority_task, NULL, 4, task2_stack, 128);   // 低优先级任务

    // 启动调度器
    OS_Start();

    // 永远不会执行到这里
    while(1);
}
```

## ⚙️ 系统配置

在 `os.h` 中可以配置以下参数：

```c
#define OS_MAX_TASKS 16    // 最大任务数量
#define OS_MAX_PRIO 32     // 最大优先级数量(0-31)
```

## 📊 调度算法

dumyOS 采用**抢占式优先级调度**算法：

1. **优先级调度**: 数字越小优先级越高（0为最高优先级）
2. **抢占式**: 高优先级任务可以抢占低优先级任务
3. **同优先级**: 采用FIFO（先进先出）策略
4. **空闲任务**: 系统自动创建优先级最低的空闲任务

## 🔧 技术实现

### 任务调度

- 使用 **SysTick** 定时器产生系统时钟中断（1ms）- 所有Cortex-M3/M4都支持
- 使用 **PendSV** 异常进行上下文切换 - ARM Cortex-M标准特性
- 基于优先级位图的快速任务选择算法

### 内存管理

- 所有任务栈空间由用户静态分配
- 任务控制块（TCB）使用固定大小数组管理
- 就绪队列使用链表结构，支持O(1)插入和删除

### 上下文切换

- 硬件自动保存/恢复 R0-R3, R12, LR, PC, PSR
- 软件保存/恢复 R4-R11
- 基于ARM Cortex-M3/M4的PendSV机制

## 🚨 注意事项

1. **栈大小**: 确保为每个任务分配足够的栈空间，避免栈溢出
2. **优先级**: 避免优先级反转问题，合理设计任务优先级
3. **临界区**: 在修改共享资源时使用 `__disable_irq()` 和 `__enable_irq()`
4. **任务函数**: 任务函数应该是无限循环，不应该返回
5. **平台适配**: 根据具体MCU调整系统初始化和外设访问代码

## 🐛 调试技巧

1. **栈溢出检测**: 在栈底填入特殊值，定期检查是否被覆盖
2. **任务状态监控**: 在调试器中观察任务状态变化
3. **系统负载**: 监控空闲任务的运行时间来评估系统负载

## 📈 性能指标

- **上下文切换时间**: < 5μs (典型值，72-100MHz主频)
- **内存占用**:
  - 系统代码: ~2KB Flash
  - 系统RAM: ~1KB
  - 每任务: 32字节TCB + 用户定义栈空间
- **支持平台**: 任何Cortex-M3/M4内核的微控制器

## 🔮 未来规划

- [ ] 添加互斥量（Mutex）支持
- [ ] 实现信号量（Semaphore）
- [ ] 添加消息队列功能
- [ ] 支持软件定时器
- [ ] 内存池管理
- [ ] 任务统计信息

## 📄 许可证

本项目采用 MIT 许可证 - 详见 [LICENSE](LICENSE) 文件

## 🤝 贡献指南

欢迎提交Issue和Pull Request！

1. Fork 本仓库
2. 创建特性分支 (`git checkout -b feature/AmazingFeature`)
3. 提交更改 (`git commit -m 'Add some AmazingFeature'`)
4. 推送到分支 (`git push origin feature/AmazingFeature`)
5. 开启Pull Request

## 📞 联系方式

如有问题或建议，请通过Issue联系我们。

---

**⭐ 如果这个项目对你有帮助，请给个Star支持一下！**
