# FOC CanFestival 与对象字典说明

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

节点当前配置：

```text
Node-ID：1
Bitrate：500 kbit/s
初始状态：Pre-operational
应用头文件：FocSlave.h
协议栈入口：FocSlave_Data
```

## 2. 对象字典文件的职责

长期维护时，`FocSlave.od` 是唯一需要编辑的源文件：

```text
Core/CANopen/od/FocSlave.od
```

生成文件：

```text
Core/CANopen/od/FocSlave.c
Core/CANopen/od/FocSlave.h
```

`FocSlave.c/.h` 首行标记为自动生成，不应手工修改。对象名称、类型、
访问权限、Heartbeat 和 PDO 映射都应在 `FocSlave.od` 中修改，然后重新生成。

当前 `FocSlave.od` 是从 TestSlave 模板复制而来，应用对象仍然是：

```text
SlaveMap1 ... SlaveMap13
```

这些只是测试对象，需要后续替换为 FOC 对象。

## 3. 打开对象字典 GUI

ObjDictGen 已复制到纯英文路径：

```text
Tools/canfestival_objdictgen
```

Python 2 路径：

```text
C:\Users\Lenovo\AppData\Local\Programs\Python\Py27Portable\
python-2.7.18.amd64\SourceDir\pythonw.exe
```

在项目根目录运行：

```powershell
$pythonw = "C:\Users\Lenovo\AppData\Local\Programs\Python\Py27Portable\python-2.7.18.amd64\SourceDir\pythonw.exe"
$tool = ".\Tools\canfestival_objdictgen"
$od = ".\Core\CANopen\od\FocSlave.od"

& $pythonw "$tool\objdictedit.py" $od
```

& "C:\Users\Lenovo\AppData\Local\Programs\Python\Py27Portable\python-2.7.18.amd64\SourceDir\pythonw.exe" `
  "D:\32\CANopen-Ethercat\project\FOC\foc\Tools\canfestival_objdictgen\objdictedit.py" `
  "D:\32\CANopen-Ethercat\project\FOC\foc\Core\CANopen\od\FocSlave.od"

窗口标题应为：

```text
Objdictedit - FocSlave
```

GUI 依赖经典版 wxPython 3.0.2，当前已经安装：

```text
wxPython 3.0.2.0 msw (classic)
```

不要使用 wxPython Phoenix 4.x 运行这个老版本 ObjDictEdit。

## 4. 推荐的第一版 FOC 对象

第一版建议保留 `0x2000` 到 `0x2004`，删除或停用不需要的测试对象。

| 索引 | 名称 | 类型 | 权限 | 支持 PDO | 说明 |
|---|---|---|---|---|---|
| `0x2000` | `TargetSpeed_mRPM` | `INTEGER32` | `rw` | 是 | 目标速度，单位 mRPM |
| `0x2001` | `ActualSpeed_mRPM` | `INTEGER32` | `ro` | 是 | 实际速度，单位 mRPM |
| `0x2002` | `TargetIq_mA` | `INTEGER16` | `rw` | 是 | 目标 Iq，单位 mA |
| `0x2003` | `ActualIq_mA` | `INTEGER16` | `ro` | 是 | 实际 Iq，单位 mA |
| `0x2004` | `DriveEnable` | `UNSIGNED8` | `rw` | 是 | 0=停止，非 0=使能 |

速度使用整数是为了避免 CAN 帧直接传输 `float` 带来的端序和缩放问题：

```text
1500 RPM   -> 1500000 mRPM
0.25 A     -> 250 mA
```

如果暂时不使用 PDO，可以先把上述对象的“支持 PDO”设为否，先通过 SDO 完成
对象读写验证，再增加 PDO。

## 5. GUI 修改对象

1. 在左侧对象列表中找到 `0x2000`。
2. 选择右侧子索引 `0x00`。
3. 修改对象名称。
4. 修改数据类型。
5. 修改访问权限。
6. 设置是否支持 PDO。
7. 使用相同方式修改 `0x2001` 至 `0x2004`。
8. 保存 `FocSlave.od`。

修改类型前必须检查所有 PDO 映射。当前模板中的 `0x1A00` 映射了大量
`SlaveMap1` 到 `SlaveMap9`，如果直接修改对象类型但保留旧映射，会导致：

- PDO 映射长度错误；
- 进入 Operational 时 PDO 初始化失败；
- SDO 或 PDO 数据长度不匹配。

## 6. Heartbeat 设置

找到：

```text
0x1017 Producer Heartbeat Time
```

第一版建议设置默认值：

```text
1000
```

单位是 ms。

当 `0x1017 = 0` 时不产生周期 Heartbeat。当前模板默认值是 0，所以测试时
需要先通过 SDO 写入：

```text
0x601：2B 17 10 00 E8 03 00 00
```

修改 OD 默认值后，节点启动时会自动创建 Heartbeat 定时器。

## 7. RPDO1：主站到驱动器

推荐映射：

| 对象 | 映射值 | 字节数 |
|---|---|---|
| `0x2000:00` 目标速度 | `0x20000020` | 4 |
| `0x2002:00` 目标电流 | `0x20020010` | 2 |
| `0x2004:00` 使能 | `0x20040008` | 1 |

总长度：

```text
4 + 2 + 1 = 7 字节
```

默认 COB-ID：

```text
0x200 + Node-ID
```

Node-ID 为 1 时：

```text
0x201
```

映射值格式：

```text
索引 << 16 | 子索引 << 8 | 数据位宽
```

## 8. TPDO1：驱动器到主站

推荐映射：

| 对象 | 映射值 | 字节数 |
|---|---|---|
| `0x2001:00` 实际速度 | `0x20010020` | 4 |
| `0x2003:00` 实际电流 | `0x20030010` | 2 |

总长度：

```text
4 + 2 = 6 字节
```

默认 COB-ID：

```text
0x180 + Node-ID
```

Node-ID 为 1 时：

```text
0x181
```

第一版 TPDO 可设置为异步事件触发，由应用调用：

```c
sendPDOevent(&FocSlave_Data);
```

## 9. 重新生成 C/H

保存 OD 后，在项目根目录运行：

```powershell
$python = "C:\Users\Lenovo\AppData\Local\Programs\Python\Py27Portable\python-2.7.18.amd64\SourceDir\python.exe"
$generator = ".\Tools\canfestival_objdictgen\objdictgen.py"
$od = ".\Core\CANopen\od\FocSlave.od"
$out = ".\Core\CANopen\od\FocSlave.c"

& $python $generator $od $out
```

生成器会同时输出：

```text
FocSlave.c
FocSlave.h
```

预期输出：

```text
Parsing input file
Writing output file
All done
```

生成后检查 `FocSlave.h` 是否出现新变量，例如：

```c
extern INTEGER32 TargetSpeed_mRPM;
extern INTEGER32 ActualSpeed_mRPM;
extern INTEGER16 TargetIq_mA;
extern INTEGER16 ActualIq_mA;
extern UNS8 DriveEnable;
```

实际名称由 OD 中填写的名称决定。

## 10. 应用变量同步

对象字典生成后，在 `canopen_app.c` 中完成 CanFestival 变量与 FOC 变量同步。

示例：

```c
Target_speed = (float)TargetSpeed_mRPM / 1000.0f;

ActualSpeed_mRPM =
    (INTEGER32)(Actual_speed * 1000.0f);

ActualIq_mA =
    (INTEGER16)(foc_iq_meas * 1000.0f);

foc_iq_ref =
    (float)TargetIq_mA / 1000.0f;
```

使能命令不要直接无条件写入：

```c
motor_state = DriveEnable;
```

应先校验：

- 当前节点是否为 Operational；
- 目标速度是否在允许范围；
- 目标电流是否在限制范围；
- 电机是否完成初始化；
- 是否有故障。

## 11. 编译

```powershell
& "C:\Users\Lenovo\AppData\Local\stm32cube\bundles\ninja\1.13.1+st.1\bin\ninja.exe" `
  -C build\Debug
```

必须编译并通过：

```text
libcanfestival.a
libcanopen.a
libcanfestival_port.a
libcanopen_app.a
foc.elf
```

## 12. 上板测试顺序

### SDO 读取对象

读取设备类型：

```text
0x601：40 00 10 00 00 00 00 00
0x581：43 00 10 00 ...
```

读取目标速度：

```text
0x601：40 00 20 00 00 00 00 00
0x581：43 00 20 00 <4 字节小端数据>
```

### SDO 写入目标速度

例如写入 1000 RPM：

```text
1000 RPM = 1000000 mRPM = 0x000F4240
```

请求：

```text
0x601：23 00 20 00 40 42 0F 00
```

响应：

```text
0x581：60 00 20 00 00 00 00 00
```

### NMT 进入 Operational

```text
0x000：01 01
```

### RPDO1

```text
ID：0x201
Data：<目标速度 4 字节><目标电流 2 字节><使能 1 字节>
```

### TPDO1

```text
ID：0x181
Data：<实际速度 4 字节><实际电流 2 字节>
```

## 13. 禁止事项

- 不要直接编辑 `FocSlave.c/.h`。
- 不要在 FDCAN 中断中调用 `canDispatch()`。
- 不要让 PDO 总长度超过 8 字节。
- 不要把 XML 当作主要编辑入口，使用 ObjDictEdit。
- 不要同时保留旧 TestSlave PDO 映射和新对象类型。
- 不要在未检查状态和限幅时直接用 RPDO 控制电机。

## 14. GUI 故障排查

### 没有窗口

使用 `python.exe` 而不是 `pythonw.exe` 启动，可以看到错误输出：

```powershell
& $python "$tool\objdictedit.py" $od
```

### 中文路径错误

必须从以下纯英文路径启动：

```text
Tools/canfestival_objdictgen
```

### wxPython 错误

验证版本：

```powershell
& $python -c "import wx; print(wx.version())"
```

应输出：

```text
wxPython 3.0.2.0 msw (classic)
```

如果看到 Phoenix 4.x，说明正在加载错误的 wxPython 版本。

### 字体族错误

本地工具副本已把旧常量 `77` 改为：

```python
wx.FONTFAMILY_DEFAULT
```

不要删除这个兼容修复。
