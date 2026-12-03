/**
  ******************************************************************************
  * @file           : bsp_spi1.h
  * @brief          : Header for bsp_spi1.c file.
  *                   This file contains the common defines of the application.
  ******************************************************************************
  * @attention
  *
  * 初始化SPI1采集MT6701
  *
  ******************************************************************************
  */

  #ifndef __BSP_SPI1_H
  #define __BSP_SPI1_H

  #include "main.h"
#include <stdint.h>
  #include <stdio.h>

    #ifdef __cplusplus
    extern "C" {
    #endif

    /* 传感器状态 */
typedef struct {
    uint32_t data_raw;                  /* SPI 24位原始值 */
    uint32_t data_last;                 /* 上一次有效数据 */
    uint8_t  error_raw;                 /* 当前错误标志 (1=错误) */
    uint8_t  error_valid;               /* 滤波后的错误标志 */
    uint16_t error_filter_cnt;          /* 错误滤波计数器 */
    float    mech_angle;                /* 机械角度 [0, 2π] 弧度 */
    /* ---- 官方式测速累计（移植自 iRDT bsp_spi_mt6701.c）---- */
    int32_t  pulse_sum;                 /* 窗口内编码器计数累计（带回绕处理） */
    int32_t  period_sum;                /* 窗口内时间累计 [µs] */
    int16_t  cnt_last;                  /* 上一次14bit角度计数 */
    uint8_t  cnt_init;                  /* 首次采样标志（丢弃首个差分） */
} MT6701_SensorType;

/* MT6701分辨率参数 */
#define MT6701_RESOLUTION_BITS  (14U)
#define MT6701_COUNTER_MAX      (1U << MT6701_RESOLUTION_BITS)
#define MT6701_COUNTER_HALF     (MT6701_COUNTER_MAX >> 1U)
#define MT6701_UPDATE_US        (50U)     /* ProcessDMA 由 20kHz 链路调用，每拍 50µs */


#define SPEED_MEAS_WINDOW_MS    (1U)

/*
 * MT6701 SSI 24位数据帧 (MSB先收到):
 *   raw[23:10]  = 14位角度数据 D[13:0]
 *   raw[9:6]    = 4位磁场状态 Mg[3:0]
 *   raw[5:0]    = 6位CRC校验值 CRC[5:0]
 */

/* 从24位raw值提取各字段的掩码 */
#define MT6701_CRC_MASK         0x0000003FU   /* raw[5:0]   CRC6 */
#define MT6701_ANGLE_MASK       0x00FFFC00U   /* raw[23:10] 14位角度 */
#define MT6701_ANGLE_SHIFT      10U
#define FILTER_COEFF            0.15f /* 测速附加一阶低通：1.0f=关闭。10ms窗口已是平均值，
                                           叠加LPF会引入额外相位滞后导致极限环，除非实测需要否则保持1.0 */
#define SPEED_DIRECTION  (1.0f)   /* 默认方向，仅作 enc_direction 的初值，上电标定后自动覆盖 */

/* DMA接收缓冲区 (供HAL_SPI_Receive_DMA使用) */
extern uint8_t mt6701_rx_buf[3];

/* 运行时方向系数（+1/-1），由 Encoder_CalibDirection 自动标定：
 * 含义 = "正 Vq 力矩方向（电角度增加方向）转起来时，机械角 θm 是增(+1)还是减(-1)"。
 * 电角度与测速共用同一个值，保证力矩极性与速度反馈极性天然一致 */
extern float enc_direction;

/* 公有函数声明 */
void  MT6701_Init(void);
void  MT6701_TriggerRead(void);         /* 拉低CS + 启动DMA读取，由ADC1注入完成回调调用 */
void  MT6701_ProcessDMA(void);          /* DMA完成后处理数据，由SPI回调调用 */
float MT6701_GetAngle(void);

/* 零偏标定与电角度 */
extern float elec_zero_offset;          /* 电角度零偏 (rad) */
void  Encoder_CalibOffset(void);        /* 强拖到电角度0位并测零偏 */
void  Encoder_CalibDirection(void);     /* 官方式方向标定：正扫/反扫电角度自动判方向 */
float Encoder_GetElecAngle(void);       /* 机械角 -> 电角度 [0,2π] */

/* 官方式测速原语（窗口累计，移植自 iRDT bsp_spi_mt6701.c） */
void  Encoder_GetSpeedSum(int32_t *pulse, int32_t *period); /* 读窗口累计（不清零） */
void  Encoder_ClearSpeedSum(void);                          /* 清零窗口（period置1防除零） */
float motor_rad(void);                  /* 100Hz调用：官方式窗口测速，返回 RPM（+Vq 力矩方向为正） */

    /* CS片选控制宏 (PD2) */
    #define MT6701_CS_LOW()   GPIOD->BSRR = ((uint32_t)GPIO_PIN_2 << 16U)
    #define MT6701_CS_HIGH()  GPIOD->BSRR = GPIO_PIN_2
   
    #ifdef __cplusplus
   }
#endif

#endif
