# STM32 CanFestival port contract

The `canfestival` CMake target contains only the portable protocol stack and
the Cortex-M4 type/timer headers. The STM32 FDCAN transport is not implemented
here and is intentionally not linked into the firmware yet.

## Functions required by the protocol stack

The application port must provide at least:

```c
unsigned char canSend(CAN_PORT port, Message *message);
void setTimer(TIMEVAL value);
TIMEVAL getElapsedTime(void);
```

The Cortex-M4 platform header also declares:

```c
unsigned char canInit(CO_Data *data, uint32_t bitrate);
void canClose(void);
void initTimer(void);
void clearTimer(void);
void disable_it(void);
void enable_it(void);
```

These functions can be implemented in the project port layer. They are not
provided by `libcanfestival.a`.

## Receive path

Do not run the complete CanFestival dispatcher in the FDCAN interrupt.

Recommended path:

```text
FDCAN RX interrupt
    -> read HAL RX FIFO
    -> store BSP_CAN_FrameTypeDef in a queue
    -> exit interrupt

Application main loop
    -> pop BSP_CAN_FrameTypeDef
    -> convert it to Message
    -> call canDispatch(&NodeData, &message)
```

## Functions provided by CanFestival

The library provides:

```c
void canDispatch(CO_Data *data, Message *message);
void TimeDispatch(void);
void setNodeId(CO_Data *data, UNS8 node_id);
UNS8 setState(CO_Data *data, e_nodeState state);
```

The generated object dictionary provides its own `CO_Data` instance and
`scanIndexOD` callback.

## Initial CMake linkage

`canfestival` is intentionally not yet linked to the firmware executable.

When the port and the object dictionary are ready, add:

```cmake
target_link_libraries(canopen PUBLIC
    canfestival
    stm32cubemx
)
```
