## 1. 当前架构

```text
应用层
    canopen_app.c
        -> 节点启动、Node-ID、周期处理

对象字典
    od/FocSlave.od
        -> 对象字典源文件
    od/FocSlave.c/.h
        -> 由 FocSlave.od 自动生成
    od/FocSlave.c
        -> FocSlave_Data、对象索引、PDO 映射、回调

CanFestival 协议层
    canfestival/src
        -> NMT、SDO、PDO、Heartbeat、EMCY、SYNC

STM32 移植层
    port/canfestival_can.c
        -> FDCAN 收发适配
    port/canfestival_timer.c
        -> HAL_GetTick 软件定时器

硬件抽象层
    bsp_can.c
        -> FDCAN2、过滤器、中断、接收队列、发送 FIFO
```
