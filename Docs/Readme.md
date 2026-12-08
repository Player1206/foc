# FOC 调试文档

## 文件

- [FOC疏捋思维导图.drawio](<FOC疏捋思维导图.drawio>)：FOC 控制链、反电动势和后续优化项。

## 当前状态

- 单电流环已完成相序、电流极性和编码器方向修正。
- 速度环已调整为 100 Hz，并加入测速窗口、停机复位和抗积分饱和。
- 当前暂停 FOC 深度调优，先完成 CANopen 和 EtherCAT 学习。

## 后续优化

1. 锁转子完成电流环动态整定。
2. 验证固定转速下的电流跟随。
3. 按电机参数增加反电动势和 dq 解耦前馈。
4. 处理低速静摩擦和齿槽转矩。
5. 重新整定速度 PI，再恢复高速闭环测试。

---

# 当前目录架构（已完成）

## 1. 目录结构

CubeMX 生成内容保持在 `Core/Inc`、`Core/Src`、`Drivers` 和
`cmake/stm32cubemx`。用户代码当前结构如下：

```text
Core/
├── App/
│   ├── Foc/
│   │   ├── UserFoc.c/.h
│   │   ├── FocEncoder.c/.h
│   │   ├── Cia402.c/.h
│   │   ├── FOC_math.c/.h
│   │   ├── Motor.c/.h
│   │   ├── PID.c/.h
│   │   └── CMakeLists.txt
│   └── Canopen/
│       ├── canopen_app.c/.h
│       ├── canopen_inputs.c/.h
│       ├── canopen_outputs.c/.h
│       ├── can_test.c/.h
│       └── CMakeLists.txt
├── BSP/
│   ├── Can/
│   ├── Adc/
│   ├── Spi/
│   ├── Uart/
│   ├── Key/
│   ├── Tim/
│   └── CMakeLists.txt
└── Protocol/
    └── CANopen/
        ├── canfestival/
        ├── port/
        ├── od/
        │   ├── FocSlave.od
        │   ├── FocSlave.c/.h
        │   └── CMakeLists.txt
        ├── scripts/
        ├── readme.md
        └── CMakeLists.txt
```

## 2. 各层职责

`Core/App/Foc`：

- 保持 FOC 控制算法和现有全局变量接口。
- `UserFoc.c` 负责应用初始化、主循环处理和 ADC 中断中的控制链编排。
- `FocEncoder.c` 负责编码器零偏、方向、电角度和 RPM 计算。
- `Cia402.c` 负责 CSV 模式的 Controlword/Statusword 状态机。
- `FOC_math.c` 负责电流环和速度环。
- `Motor.c` 负责 SVPWM 和 PWM 输出。

`Core/BSP`：

- 只访问 STM32 HAL、外设句柄和板级引脚。
- ADC BSP 负责采样、零偏校准、电流换算和原始值日志。
- SPI BSP 只负责 MT6701 原始帧、CRC、机械角和脉冲累计。
- BSP 不再包含 `Motor.h`、`FOC_math.h`、`FocEncoder.h` 等 APP 头文件。

`Core/App/Canopen`：

- 负责对象字典变量与 FOC 变量之间的同步。
- 保持当前 RPDO/TPDO、使能和速度控制行为。

`Core/Protocol/CANopen`：

- CanFestival、STM32 移植层和对象字典相互独立。
- `canopen_od` 是独立静态库，负责生成后的 `FocSlave.c`。

## 3. 当前依赖方向

```text
foc
├── user_foc
│   └── bsp
├── canopen_app
│   ├── user_foc
│   ├── canopen_od
│   └── canfestival_port
├── bsp
└── stm32cubemx

canopen_od
└── canfestival

canfestival_port
├── canfestival
├── bsp
└── stm32cubemx
```

APP 可以依赖 BSP，BSP 不反向依赖 APP。`main.h` 只保留 CubeMX/HAL
公共定义，不再汇总包含用户模块头文件。

## 4. 当前控制时序

```text
ADC1 JEOC 中断
 -> UserFoc.c 中的 HAL_ADCEx_InjectedConvCpltCallback()
 -> BSP_ADC1_ProcessInjected()
 -> ElectricityPID_Calculate()
 -> MT6701_TriggerRead()
 -> SPI DMA 完成
 -> HAL_SPI_RxCpltCallback()
 -> MT6701_ProcessDMA()
```

这保持了重构前的时序：本周期触发编码器读取，下个 20 kHz 周期使用已经
解析完成的角度。当前没有引入命令回调、事件总线或通信仲裁框架。

## 5. 当前边界

- CANopen RPDO/TPDO 和对象字典映射不变。
- 最小 CiA402 CSV 状态机已接入电机使能链。
- 通信超时、完整 CiA402 故障体系、EtherCAT 和长期回调架构仍未接入。
- 编译验证：`foc.elf` 链接成功，RAM 19112 B，FLASH 101828 B。

上板后仍需复测编码器标定、RPDO `0x201`、TPDO `0x181` 和
Heartbeat `0x701`。

---

# 历史迁移记录（已完成，仅用于追溯）

以下内容记录上一轮目录迁移时的约束和执行顺序，不再作为待执行任务。

## 1. 当时的重构边界

本轮只做目录分类和构建路径整理：

- 不使用回调框架；
- 不引入 `MotorCommand_t`、`MotorFeedback_t`；
- 不做事件总线；
- 不做命令仲裁；
- 不改变 FOC 控制算法；
- 不改变 CANopen RPDO/TPDO 行为；
- 不改变全局变量和控制函数接口；
- 尽量不修改源文件内的 `#include`；
- 通过 CMake 增加 include 路径，保持原文件名引用可用；
- 每移动一组文件后立即编译，保证工程始终可回退。

当前继续保持直接调用：

```text
main.c
 -> CANopen_App_Process()
     -> CANopen_Inputs_Process()
     -> CANopen_Outputs_Process()
 -> UserFoc_Process()
```

数据仍然直接通过全局变量交互：

```text
CANopen_Inputs_Process()
 -> Target_speed
 -> motor_state
 -> foc_IF_iq

CANopen_Outputs_Process()
 <- Actual_speed
 <- foc_iq_meas
```

回调、状态机和通信仲裁留到后续架构阶段。

## 2. 当时的目录结构

CubeMX 自动生成文件继续保留在：

```text
Core/Inc
Core/Src
Drivers
cmake/stm32cubemx
```

用户代码目标结构：

```text
Core/
├── App/
│   ├── Foc/
│   │   ├── UserFoc.c
│   │   ├── UserFoc.h
│   │   ├── FOC_math.c
│   │   ├── FOC_math.h
│   │   ├── Motor.c
│   │   ├── Motor.h
│   │   ├── PID.c
│   │   ├── PID.h
│   │   └── CMakeLists.txt
│   └── Canopen/
│       ├── canopen_app.c
│       ├── canopen_app.h
│       ├── canopen_inputs.c
│       ├── canopen_inputs.h
│       ├── canopen_outputs.c
│       ├── canopen_outputs.h
│       ├── can_test.c
│       ├── can_test.h
│       └── CMakeLists.txt
├── BSP/
│   ├── Can/
│   │   ├── bsp_can.c
│   │   └── bsp_can.h
│   ├── Adc/
│   │   ├── bsp_adc1.c
│   │   └── bsp_adc1.h
│   ├── Spi/
│   │   ├── bsp_spi1.c
│   │   └── bsp_spi1.h
│   ├── Uart/
│   │   ├── bsp_uart3.c
│   │   └── bsp_uart3.h
│   ├── Key/
│   │   ├── bsp_key.c
│   │   └── bsp_key.h
│   ├── Tim/
│   │   ├── bsp_tim1.c
│   │   ├── bsp_tim1.h
│   │   ├── bsp_tim2.c
│   │   ├── bsp_tim2.h
│   │   ├── bsp_tim3.c
│   │   ├── bsp_tim3.h
│   └── CMakeLists.txt
└── Protocol/
    └── CANopen/
        ├── canfestival/
        ├── port/
        ├── od/
        ├── scripts/
        ├── readme.md
        └── CMakeLists.txt
```

## 3. 文件迁移映射

### APP/FOC

```text
Core/user_foc/UserFoc.c       -> Core/App/Foc/UserFoc.c
Core/user_foc/UserFoc.h       -> Core/App/Foc/UserFoc.h
Core/Src/FOC_math.c           -> Core/App/Foc/FOC_math.c
Core/Inc/FOC_math.h           -> Core/App/Foc/FOC_math.h
Core/Src/Motor.c              -> Core/App/Foc/Motor.c
Core/Inc/Motor.h              -> Core/App/Foc/Motor.h
Core/Src/PID.c                -> Core/App/Foc/PID.c
Core/Inc/PID.h                -> Core/App/Foc/PID.h
```

### APP/CANopen

```text
Core/CANopen/canopen_app.c       -> Core/App/Canopen/canopen_app.c
Core/CANopen/canopen_app.h       -> Core/App/Canopen/canopen_app.h
Core/CANopen/canopen_inputs.c    -> Core/App/Canopen/canopen_inputs.c
Core/CANopen/canopen_inputs.h    -> Core/App/Canopen/canopen_inputs.h
Core/CANopen/canopen_outputs.c   -> Core/App/Canopen/canopen_outputs.c
Core/CANopen/canopen_outputs.h   -> Core/App/Canopen/canopen_outputs.h
Core/CANopen/can_test.c          -> Core/App/Canopen/can_test.c
Core/CANopen/can_test.h          -> Core/App/Canopen/can_test.h
```

### BSP

```text
Core/CANopen/bsp_can.c        -> Core/BSP/Can/bsp_can.c
Core/CANopen/bsp_can.h        -> Core/BSP/Can/bsp_can.h
Core/Src/bsp_adc1.c           -> Core/BSP/Adc/bsp_adc1.c
Core/Inc/bsp_adc1.h           -> Core/BSP/Adc/bsp_adc1.h
Core/Src/bsp_spi1.c           -> Core/BSP/Spi/bsp_spi1.c
Core/Inc/bsp_spi1.h           -> Core/BSP/Spi/bsp_spi1.h
Core/Src/bsp_uart3.c          -> Core/BSP/Uart/bsp_uart3.c
Core/Inc/bsp_uart3.h          -> Core/BSP/Uart/bsp_uart3.h
Core/Src/bsp_key.c            -> Core/BSP/Key/bsp_key.c
Core/Inc/bsp_key.h            -> Core/BSP/Key/bsp_key.h
Core/Src/bsp_tim1.c           -> Core/BSP/Tim/bsp_tim1.c
Core/Inc/bsp_tim1.h           -> Core/BSP/Tim/bsp_tim1.h
Core/Src/bsp_tim2.c           -> Core/BSP/Tim/bsp_tim2.c
Core/Inc/bsp_tim2.h           -> Core/BSP/Tim/bsp_tim2.h
Core/Src/bsp_tim3.c           -> Core/BSP/Tim/bsp_tim3.c
Core/Inc/bsp_tim3.h           -> Core/BSP/Tim/bsp_tim3.h
```

### Protocol/CANopen

```text
Core/CANopen/canfestival/     -> Core/Protocol/CANopen/canfestival/
Core/CANopen/port/            -> Core/Protocol/CANopen/port/
Core/CANopen/od/              -> Core/Protocol/CANopen/od/
Core/CANopen/scripts/         -> Core/Protocol/CANopen/scripts/
Core/CANopen/readme.md        -> Core/Protocol/CANopen/readme.md
```

## 4. 不移动的文件

以下文件由 CubeMX 生成，本轮保持原位：

```text
Core/Src/main.c
Core/Src/adc.c
Core/Src/dma.c
Core/Src/fdcan.c
Core/Src/gpio.c
Core/Src/spi.c
Core/Src/tim.c
Core/Src/usart.c
Core/Src/stm32g4xx_it.c
Core/Src/stm32g4xx_hal_msp.c
Core/Src/system_stm32g4xx.c
Core/Inc/main.h
Core/Inc/adc.h
Core/Inc/dma.h
Core/Inc/fdcan.h
Core/Inc/gpio.h
Core/Inc/spi.h
Core/Inc/tim.h
Core/Inc/usart.h
```

不在 CubeMX 中重新生成的用户代码才进行移动。

## 5. CMake 策略

目标依赖保持简单：

```text
foc
├── user_foc
├── canopen_app
│   └── canfestival_port
├── bsp
└── stm32cubemx
```

### `Core/App/Foc/CMakeLists.txt`

```cmake
add_library(user_foc STATIC
    UserFoc.c
    FOC_math.c
    Motor.c
    PID.c
)

target_include_directories(user_foc PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_SOURCE_DIR}/Core/Inc
)

target_link_libraries(user_foc PUBLIC
    bsp
    stm32cubemx
)
```

### `Core/App/Canopen/CMakeLists.txt`

```cmake
add_library(canopen_app STATIC
    canopen_app.c
    canopen_inputs.c
    canopen_outputs.c
    can_test.c
    ${CMAKE_SOURCE_DIR}/Core/Protocol/CANopen/od/FocSlave.c
)

target_include_directories(canopen_app PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_SOURCE_DIR}/Core/App/Foc
    ${CMAKE_SOURCE_DIR}/Core/Protocol/CANopen/od
    ${CMAKE_SOURCE_DIR}/Core/Inc
)

target_link_libraries(canopen_app PUBLIC
    canfestival_port
    user_foc
)
```

### `Core/BSP/CMakeLists.txt`

```cmake
add_library(bsp STATIC
    Can/bsp_can.c
    Adc/bsp_adc1.c
    Spi/bsp_spi1.c
    Uart/bsp_uart3.c
    Key/bsp_key.c
    Tim/bsp_tim1.c
    Tim/bsp_tim2.c
    Tim/bsp_tim3.c
)

target_include_directories(bsp PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/Can
    ${CMAKE_CURRENT_SOURCE_DIR}/Adc
    ${CMAKE_CURRENT_SOURCE_DIR}/Spi
    ${CMAKE_CURRENT_SOURCE_DIR}/Uart
    ${CMAKE_CURRENT_SOURCE_DIR}/Key
    ${CMAKE_CURRENT_SOURCE_DIR}/Tim
    ${CMAKE_SOURCE_DIR}/Core/Inc
)

target_link_libraries(bsp PUBLIC
    stm32cubemx
)
```

### `Core/Protocol/CANopen/CMakeLists.txt`

继续管理：

```text
canfestival
port
od/FocSlave.c
```

`canfestival_port` 链接：

```cmake
target_link_libraries(canfestival_port PUBLIC
    canfestival
    bsp
    stm32cubemx
)
```

### 根 CMake

增加：

```cmake
add_subdirectory(Core/BSP)
add_subdirectory(Core/App/Foc)
add_subdirectory(Core/Protocol/CANopen)
add_subdirectory(Core/App/Canopen)
```

最终只链接：

```cmake
target_link_libraries(${CMAKE_PROJECT_NAME}
    user_foc
    canopen_app
    bsp
    stm32cubemx
)
```

## 6. 为了保证源文件基本不动

各静态库应 PUBLIC 暴露自己的目录，例如：

```cmake
target_include_directories(user_foc PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
)
```

这样以下原有写法仍然有效：

```c
#include "Motor.h"
#include "FOC_math.h"
#include "bsp_can.h"
#include "FocSlave.h"
```

不需要把源文件全部改成相对路径：

```c
#include "../../BSP/Can/bsp_can.h"
```

include 路径由 CMake 负责，源文件只改目录位置。

## 7. 实际采用的迁移顺序

每组移动后立即编译，禁止一次性全部移动后再排错。

### 第一步：保存基线

- 当前 CANopen 控制、反馈、Heartbeat 已可运行；
- 提交当前可用版本；
- 记录当前编译 RAM/FLASH 大小。

### 第二步：移动 APP/FOC

- 移动 `UserFoc`、`FOC_math`、`Motor`、`PID`；
- 更新 `user_foc` CMake；
- 保持原 include 名称；
- 编译验证。

### 第三步：移动 BSP

- 移动 ADC、SPI、UART、KEY、TIM、CAN；
- 创建 `bsp` 静态库；
- 编译验证。

### 第四步：移动 CANopen 应用代码

- 移动 `canopen_app`、`canopen_inputs`、`canopen_outputs`、`can_test`；
- 更新 `canopen_app` CMake；
- 编译验证。

### 第五步：移动协议和 OD

- 移动 `canfestival`、`port`、`od`、`scripts`；
- 保留 OD 生成脚本；
- 更新生成脚本中的相对路径；
- 重新生成 `FocSlave.c/.h`；
- 编译验证。

### 第六步：清理旧目录

- 确认 `Core/CANopen` 和 `Core/user_foc` 为空；
- 删除空目录；
- 更新 README 路径；
- 最后提交。

## 8. 每一步验收条件

```text
1. CMake 配置成功
2. foc.elf 链接成功
3. RAM/FLASH 大小没有异常变化
4. NMT Operational 正常
5. RPDO 0x201 能控制使能和速度
6. TPDO 0x181 能反馈速度/电流
7. Heartbeat 0x701 正常
8. 原有 include 名称不需要大规模修改
```

## 9. 本轮重构范围之外

```text
不使用回调
不引入事件总线
不引入 MotorCommand_t
不引入 MotorFeedback_t
不重构电机状态机
不修改 CANopen 控制逻辑
不修改 FOC 控制算法
不处理通信超时
不接入 CiA402
不接入 EtherCAT
```

这些内容保留为目录重构完成后的后续任务。

## 10. 当时的执行提示

可直接使用以下任务描述：

> 按 `Docs/Readme.md` 中“当前重构方案：最小改动目录分层”执行。
>
> 不使用回调框架，不改变控制逻辑和全局变量接口。
>
> 只移动用户代码到 App、BSP、Protocol 目录，并通过 CMake include 路径保持
> 原文件名 include 不变。
>
> 每组文件移动后立即编译验证；最后重新生成 OD、更新脚本路径并提交。

---

# 长期目标架构（回调方案，暂缓）

以下内容仅作为后续长期优化方向，本轮不执行。

详细的 CanFestival、OD 和 PDO 操作说明见
[Core/Protocol/CANopen/readme.md](<../Core/Protocol/CANopen/readme.md>)。

## 1. 架构目标

后续架构需要同时满足：

- FOC 电流环、速度环和状态机独立于通信协议；
- CANopen 与 EtherCAT 共用同一套电机命令和反馈模型；
- 硬件驱动、协议栈、通信适配层和电机应用层职责清晰；
- 主要交互通过回调接口完成，避免模块之间直接访问全局变量；
- CAN 或 EtherCAT 中断中不执行阻塞操作；
- 新增通信协议时，不修改 FOC 核心算法；
- 通讯丢失、故障和模式切换时能够安全停机；
- 保留 CubeMX 自动生成文件，不与其重新生成流程冲突。

## 2. 推荐目录结构

CubeMX 生成的 `Core/Src`、`Core/Inc`、`Drivers` 和 `cmake/stm32cubemx`
保持原位。用户代码按职责放置：

```text
Core/
├── App/
│   ├── Motor/
│   │   ├── foc_app.c/.h
│   │   ├── foc_control.c/.h
│   │   ├── motor_state.c/.h
│   │   └── motor_types.h
│   ├── Communication/
│   │   ├── comm_router.c/.h
│   │   ├── canopen/
│   │   │   ├── canopen_app.c/.h
│   │   │   ├── canopen_inputs.c/.h
│   │   │   └── canopen_outputs.c/.h
│   │   └── ethercat/
│   │       ├── ethercat_app.c/.h
│   │       ├── ethercat_inputs.c/.h
│   │       └── ethercat_outputs.c/.h
│   ├── Services/
│   │   ├── event_bus.c/.h
│   │   ├── scheduler.c/.h
│   │   └── settings.c/.h
│   └── app_main.c/.h
├── Protocol/
│   ├── CANopen/
│   │   ├── canfestival/
│   │   ├── port/
│   │   └── od/
│   └── EtherCAT/
│       ├── stack/
│       ├── port/
│       └── mapping/
├── BSP/
│   ├── can/
│   │   ├── bsp_can.c/.h
│   │   └── can_device.c/.h
│   ├── adc/
│   ├── encoder/
│   ├── pwm/
│   ├── uart/
│   └── key/
└── Config/
    ├── app_config.h
    ├── motor_config.h
    └── comm_config.h
```

这只是目标结构。迁移时一次移动一个模块并保持工程可编译。

## 3. 分层职责

### APP/Motor

负责所有与电机控制有关的语义：

- FOC 电流环、速度环；
- 电机模式；
- 使能和禁用；
- 目标值限幅；
- 电机状态机；
- 故障处理和恢复；
- 控制源仲裁；
- 反馈数据快照。

APP 层不得包含：

- CANopen COB-ID；
- EtherCAT PDO 索引；
- `canDispatch()`、`sendPDOevent()`；
- FDCAN 或 EtherCAT ESC 寄存器操作。

### APP/Communication

负责协议数据与内部电机模型之间的转换：

- 把 CANopen/EtherCAT 命令转换为 `MotorCommand_t`；
- 把 `MotorFeedback_t` 写回协议对象；
- 协议通讯状态监控；
- 通讯故障通知；
- 不直接改变电机输出，不直接写 PWM。

### Protocol/CANopen

负责：

- CanFestival 协议栈；
- NMT、SDO、PDO、Heartbeat、EMCY、SYNC；
- 对象字典；
- FDCAN 收发移植；
- 软件定时器。

### Protocol/EtherCAT

负责：

- EtherCAT 主/从站协议栈；
- 过程数据交换；
- PDO 映射；
- ESC 或网络接口适配；
- 分布式时钟和状态机。

具体使用何种 EtherCAT 方案应在硬件确定后选择，例如 LAN9252/ET1100
从站控制器或软件从站栈。通信适配层接口不应依赖具体方案。

### BSP

负责具体 STM32 外设：

- FDCAN；
- SPI/ESC；
- ADC；
- TIM/PWM；
- 编码器；
- UART；
- GPIO 和按键。

BSP 只提供设备和数据操作，不包含电机控制与协议语义。

## 4. 共用数据模型

CANopen 与 EtherCAT 都使用同一套内部结构体。

```c
typedef enum
{
    MOTOR_SOURCE_NONE = 0,
    MOTOR_SOURCE_LOCAL,
    MOTOR_SOURCE_CANOPEN,
    MOTOR_SOURCE_ETHERCAT
} MotorCommandSource_t;

typedef enum
{
    MOTOR_MODE_DISABLED = 0,
    MOTOR_MODE_CURRENT,
    MOTOR_MODE_SPEED,
    MOTOR_MODE_POSITION
} MotorMode_t;

typedef struct
{
    MotorCommandSource_t source;
    MotorMode_t mode;
    float target_speed_rpm;
    float target_iq_ma;
    int32_t target_position_urad;
    uint16_t control_word;
    uint8_t enable_request;
} MotorCommand_t;

typedef struct
{
    float actual_speed_rpm;
    float actual_iq_ma;
    float actual_id_ma;
    int32_t actual_position_urad;
    float speed_error_rpm;
    uint16_t bus_voltage_mv;
    int16_t temperature_dc;
    uint16_t status_word;
    uint16_t fault_code;
} MotorFeedback_t;
```

所有通信协议只负责把这些字段映射到各自对象，不直接操作 FOC 全局变量。

## 5. 回调框架

回调分为两组：

1. 通信层向电机 APP 提交命令；
2. 电机 APP 向通信层发布反馈、状态和故障。

### 电机命令回调

```c
typedef struct
{
    void *context;

    bool (*submit_command)(
        void *context,
        const MotorCommand_t *command);

    bool (*request_enable)(
        void *context,
        MotorCommandSource_t source,
        bool enable);

    bool (*request_fault_reset)(
        void *context,
        MotorCommandSource_t source);
} MotorCommandCallbacks_t;
```

通信适配层通过该接口提交命令。

最终是否接受命令由 `MotorApp` 决定，通信层不能绕过：

- 通讯来源优先级；
- 当前电机状态；
- 目标值范围；
- 故障状态；
- 通讯超时。

### 电机事件回调

```c
typedef enum
{
    MOTOR_EVENT_FEEDBACK = 1UL << 0,
    MOTOR_EVENT_STATUS   = 1UL << 1,
    MOTOR_EVENT_FAULT    = 1UL << 2,
    MOTOR_EVENT_STATE    = 1UL << 3
} MotorEventMask_t;

typedef void (*MotorEventCallback_t)(
    void *context,
    MotorEventMask_t event,
    const void *data);

typedef struct
{
    MotorEventMask_t mask;
    MotorEventCallback_t callback;
    void *context;
} MotorEventSubscriber_t;
```

电机 APP 产生反馈和状态事件：

```text
MOTOR_EVENT_FEEDBACK -> CANopen 更新 TPDO 对象
                     -> EtherCAT 更新 TxPDO 对象

MOTOR_EVENT_STATE    -> 更新状态字和运行模式显示

MOTOR_EVENT_FAULT    -> CANopen EMCY / EtherCAT AL StatusCode
```

### 事件总线实现建议

使用固定大小的静态订阅表，不使用动态内存：

```c
#define MOTOR_EVENT_SUBSCRIBER_MAX 4U

bool MotorEvent_Subscribe(
    const MotorEventSubscriber_t *subscriber);

void MotorEvent_Publish(
    MotorEventMask_t event,
    const void *data);
```

最多只允许少量固定订阅者：

- CANopen；
- EtherCAT；
- 调试日志；
- 可选本地 HMI。

### 回调规则

所有回调必须满足：

- 非阻塞；
- 不调用 `HAL_Delay()`；
- 不执行 `printf()`；
- 不动态申请内存；
- 不长时间关闭中断；
- 不在 20 kHz 电流中断中执行协议处理；
- ISR 只记录事件或写队列，实际回调放入主循环/调度任务。

## 6. 硬件回调边界

HAL/BSP 可以向上提供数据就绪回调：

```c
typedef struct
{
    void (*on_current_sample)(
        const BspCurrentSample_t *sample);

    void (*on_encoder_sample)(
        const BspEncoderSample_t *sample);

    void (*on_can_frame)(
        const BspCanFrame_t *frame);
} BspEventCallbacks_t;
```

但高频控制回调必须非常短：

```text
ADC 完成
 -> 采样电流
 -> FOC 电流环计算
 -> 更新 PWM
```

CAN/EtherCAT 接收回调只负责入队：

```text
串行通信接收中断
 -> 拷贝帧到队列
 -> 通知主循环
```

## 7. 命令仲裁

CANopen 和 EtherCAT 不能同时无约束地修改电机目标值。

建议增加 `CommunicationCommandRouter`：

```c
bool CommRouter_Submit(
    MotorCommandSource_t source,
    const MotorCommand_t *command);

void CommRouter_Process(
    MotorCommand_t *active_command);
```

仲裁规则建议：

1. 本地调试源优先级最高；
2. EtherCAT 和 CANopen 同时在线时，默认选择唯一活动主站；
3. 通信源超过超时时间没有更新时自动释放控制权；
4. 失去控制权或全部通信离线时，目标速度、Iq 和使能清零；
5. 所有源都必须经过相同限幅和状态机检查。

禁止以下写法：

```c
Target_speed = TargetSpeed_RPM;
motor_state = DriveEnable;
```

应由命令路由器和电机状态机统一决定。

## 8. 反馈快照

20 kHz 电流环中的变量会持续变化。TPDO 或 EtherCAT PDO 不能直接读取一个正在变化的
混合数据集合。

建议使用反馈快照：

```c
void MotorApp_CaptureFeedback(MotorFeedback_t *feedback);
```

流程：

```text
短暂保护关键数据
 -> 复制速度、电流、电压、温度、状态
 -> 恢复中断
 -> 在非中断上下文更新时间戳
 -> 发布反馈事件
```

FOC 控制变量继续归电机 APP 所有，通信对象字典只保存协议交换副本。

## 9. CANopen 适配

CANopen 适配层建议：

```text
canopen_inputs.c
    对象字典 RPDO 变量 -> MotorCommand_t -> 命令回调

canopen_outputs.c
    MotorFeedback_t -> 对象字典 TPDO 变量

canopen_app.c
    CanFestival 初始化、轮询、状态检查和周期调度
```

PDO 映射仍在 `FocSlave.od` 中配置，不在 C 代码中硬编码。

推荐 PDO：

```text
RPDO1 0x201：控制字、目标速度、目标 Iq、使能
TPDO1 0x181：状态字、实际速度、实际 Iq
TPDO2 0x281：Id、母线电压、温度、故障
```

## 10. EtherCAT 适配

EtherCAT 适配层使用同一套电机回调：

```text
ethercat_inputs.c
    TxPDO -> MotorCommand_t -> 命令回调

ethercat_outputs.c
    MotorFeedback_t -> RxPDO
```

具体 EtherCAT 对象应优先使用 CiA 402：

```text
0x6040 Controlword
0x6041 Statusword
0x6060 Modes of operation
0x6061 Modes of operation display
0x6064 Position actual value
0x606C Velocity actual value
0x6071 Target torque
0x6077 Torque actual value
0x607A Target position
0x60FF Target velocity
```

CANopen 和 EtherCAT 最终应共用同一个电机状态机，而不是分别实现两套使能逻辑。

## 11. 电机状态机

建议状态：

```text
INIT
 -> SELF_TEST
 -> READY
 -> ENABLED
 -> FAULT
```

如果需要 CiA 402，可进一步映射为：

```text
Switch On Disabled
Ready to Switch On
Switched On
Operation Enabled
Quick Stop Active
Fault Reaction Active
Fault
```

协议适配层只提交控制字和模式，所有状态迁移由电机 APP 完成。

## 12. 调度周期建议

```text
20 kHz：
    ADC 电流环、Clarke/Park、电流 PI、SVPWM

1 kHz：
    编码器和速度测量、系统监控、按键扫描

100 Hz：
    速度环、控制命令更新

50~100 Hz：
    CANopen TPDO 反馈

EtherCAT：
    按主站配置的 DC/PDO 周期执行

主循环：
    CanFestival CAN 帧分发
    EtherCAT 非实时任务
    命令仲裁
    事件回调分发
    串口调试
```

当前 `UserFoc_Process()` 中的 `HAL_Delay(100)` 必须移除或移到低优先级调试任务，
否则会阻塞 CANopen、EtherCAT 和反馈发布。

## 13. 故障与通信保护

必须建立统一故障码：

```text
过流
过压
欠压
过温
编码器错误
校准失败
CanFestival 通讯超时
EtherCAT 工作计数器错误
EtherCAT 状态机错误
命令源丢失
```

故障通过回调发布：

```text
MotorFault_t
 -> CANopen EMCY
 -> EtherCAT AL StatusCode
 -> 本地状态字
 -> 调试日志
```

## 14. 分阶段迁移计划

### 阶段 1：冻结 CANopen 功能

- 完成现有 SDO 对象；
- 修正 TPDO 映射；
- 验证 NMT、Heartbeat、SDO；
- 保持当前工程可编译。

### 阶段 2：定义电机公共模型

- 新增 `motor_types.h`；
- 引入 `MotorCommand_t`、`MotorFeedback_t`；
- 不改变控制行为。

### 阶段 3：引入命令和事件回调

- 电机 APP 提供命令回调；
- CANopen 适配层改为提交 `MotorCommand_t`；
- 反馈通过事件回调发布；
- 禁止通信层直接写 `Target_speed`、`foc_iq_ref` 和 `motor_state`。

### 阶段 4：整理 BSP/HAL

- FDCAN、ADC、PWM、编码器从 APP 中移出；
- BSP 只暴露设备接口和事件；
- CubeMX 生成文件保持原位。

### 阶段 5：整理调度器

- 移除主循环阻塞延时；
- 建立 1 ms 节拍；
- 分离高频控制任务、通信任务和调试任务。

### 阶段 6：CANopen 架构迁移

- 将 `canopen_app.c` 移到 `App/Communication/canopen`；
- 保留 `Protocol/CANopen` 为协议和移植层；
- OD 仍是 PDO 映射唯一来源。

### 阶段 7：接入 EtherCAT

- 实现 EtherCAT 适配器；
- 复用同一 `MotorCommand_t` 和 `MotorFeedback_t`；
- 接入命令仲裁；
- 完成 EtherCAT PDO 与故障映射。

### 阶段 8：CiA 402

- 增加标准对象；
- 完成 CiA 402 状态机；
- CANopen 与 EtherCAT 共用。

## 15. 当前优先任务

在开始大规模目录迁移前，先完成：

1. `0x2000` 到 `0x2004` 的 FOC 核心对象；
2. `canopen_app.c` 的 FOC 变量同步；
3. 重做合法且不超过 8 字节的 RPDO1/TPDO1；
4. 移除主循环 `HAL_Delay(100)`；
5. PCAN 验证 SDO 和 PDO；
6. 再开始 APP/BSP/Protocol 目录重构。

架构重构必须保持每一步可编译、可上板、可回退。
