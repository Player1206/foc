/*
*状态机并不是简单判断
*Controlword是上位机发来的16位原始数据
*因此应使用 if((Controlword & 命令掩码) == 命令值)
*掩码相当于选择bit位，命令值相当于选择bit位的值
*
*例如上位机发送 0x201 06 01 09 00 00 00
*Controlword = 0x0106U
*该命令表示Shutdown,因为bit8是Halt
*但是如果直接写if(Controlword == 0x0006U)就不成立
*所以选择Shutdown掩码 0087U 0000 0000 1000 0111 选择bit0 bit1 bit2 bit7
*与运算0x0106U & 0x0087U = 0x0006U
*与Shutdown命令值0x0006U相等，表示Shutdown命令成立
*
*驱动器根据命令和历史状态计算当前状态
*
*Statusword是驱动器把当前状态编码成16位数据发给上位机
*
*/

#ifndef CIA402_H
#define CIA402_H

#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/* 当前阶段只支持 CSV：Cyclic Synchronous Velocity。
*含义是:
*1. 上位机周期性发送目标速度
*2. 驱动器内部速度环跟随目标
*3. 上位机周期性读取实际速度
*/

/*Cia402规定了Modes of operation的编号
| 1 | PP，Profile Position             | 轮廓位置模式
| 2 | VL，Velocity                     | 速度模式 
| 3 | PV，Profile Velocity             | 轮廓速度模式
| 4 | TQ，Profile Torque               | 轮廓力矩模式
| 6 | HM，Homing                       | 回零模式
| 7 | IP，Interpolated Position        | 插值位置模式
| 8 | CSP，Cyclic Synchronous Position | 循环同步位置模式
| 9 | CSV，Cyclic Synchronous Velocity | 循环同步速度模式
| 10 | CST，Cyclic Synchronous Torque  | 循环同步力矩模式
*/
#define CIA402_MODE_CSV             9

/* Controlword 命令掩码。 */
#define CIA402_CW_SHUTDOWN_MASK             0x0087U
#define CIA402_CW_SWITCH_ON_MASK            0x00C7U
#define CIA402_CW_ENABLE_OPERATION_MASK     0x008FU
#define CIA402_CW_DISABLE_OPERATION_MASK    0x008FU
#define CIA402_CW_DISABLE_VOLTAGE_MASK      0x0082U
#define CIA402_CW_QUICK_STOP_MASK           0x0086U
#define CIA402_CW_FAULT_RESET_MASK          0x0080U

/* 
*Controlword 命令值。
*Controlword 命令值定义了在不同状态下的操作命令。
*bit0 Switch on   
*bit1 Enable voltage
*bit2 Quick stop
*bit3 Enable operation
*bit7 Fault reset
*bit8 Halt
*例如0x000FU = 0000 0000 0000 1111 表示bit0 bit1 bit2 bit3为1，bit7 bit8为0，表示使能操作。
*/

/*
*Shutdown并不是完全断电
*作用是让驱动器从Operation Enabled或Switched On退回到Ready To Switch On状态
*/
#define CIA402_CW_SHUTDOWN                  0x0006U       //停机
#define CIA402_CW_SWITCH_ON                 0x0007U       //接通
#define CIA402_CW_ENABLE_OPERATION          0x000FU       //使能运行
#define CIA402_CW_DISABLE_OPERATION         0x0007U       //禁止运行
#define CIA402_CW_DISABLE_VOLTAGE           0x0000U       //禁止电压
#define CIA402_CW_QUICK_STOP                0x0002U       //快速停止

/* Statusword 附加位。 */
#define CIA402_SW_VOLTAGE_ENABLED           0x0010U       //电压使能
#define CIA402_SW_WARNING                   0x0080U       //警告
#define CIA402_SW_REMOTE                    0x0200U       //远程控制
#define CIA402_SW_TARGET_REACHED            0x0400U       //目标到达

// CIA402 状态机状态枚举
typedef enum
{
    CIA402_STATE_NOT_READY_TO_SWITCH_ON = 0,   //未就绪
    CIA402_STATE_SWITCH_ON_DISABLED,           //允许配置，但禁止功率输出
    CIA402_STATE_READY_TO_SWITCH_ON,           //功率级就绪，等待Switch On
    CIA402_STATE_SWITCHED_ON,                  //功率级已接通，但运行功能未使能
    CIA402_STATE_OPERATION_ENABLED,            //运行使能(可正常接收执行指令)
    CIA402_STATE_QUICK_STOP_ACTIVE,            //快速停止
    CIA402_STATE_FAULT_REACTION_ACTIVE,        //故障处理
    CIA402_STATE_FAULT                         //故障
} Cia402State;

void Cia402_Init(void);
void Cia402_ForceDisabled(void);
void Cia402_Update(uint16_t controlword, int8_t requested_mode);
void Cia402_RequestFault(void);

uint16_t Cia402_GetStatusword(void);
Cia402State Cia402_GetState(void);
int8_t Cia402_GetModeDisplay(void);
bool Cia402_IsOperationEnabled(void);

#ifdef __cplusplus
}
#endif

#endif
