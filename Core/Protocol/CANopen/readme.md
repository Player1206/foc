## 1. 当前架构

```text
应用层
    Core/App/Canopen/canopen_app.c
        -> 节点启动、Node-ID、周期处理

对象字典
    Core/Protocol/CANopen/od/FocSlave.od
        -> 对象字典源文件
    Core/Protocol/CANopen/od/FocSlave.c/.h
        -> 由 FocSlave.od 自动生成，编译为独立 canopen_od 库
    Core/Protocol/CANopen/od/FocSlave.c
        -> FocSlave_Data、对象索引、PDO 映射、回调

CanFestival 协议层
    Core/Protocol/CANopen/canfestival/src
        -> NMT、SDO、PDO、Heartbeat、EMCY、SYNC

STM32 移植层
    Core/Protocol/CANopen/port/canfestival_can.c
        -> FDCAN 收发适配
    Core/Protocol/CANopen/port/canfestival_timer.c
        -> HAL_GetTick 软件定时器

硬件抽象层
    Core/BSP/Can/bsp_can.c
        -> FDCAN2、过滤器、中断、接收队列、发送 FIFO
```

## 2. 对象字典
PDO包含两部分
Parameters：什么时候发、用哪个 CAN ID
Mapping：8 个字节分别对应什么对象
