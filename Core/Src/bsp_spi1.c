#include "bsp_spi1.h"
#include <stdint.h>
#include <string.h>
#include <math.h>
#include "Motor.h"   /* TWO_PI / MOTOR_POLE_PAIRS */
#include "FOC_math.h" /* foc_calibrating 标定门控 */
#include "stm32g4xx_hal_tim.h"

extern TIM_HandleTypeDef htim1;
extern SPI_HandleTypeDef hspi1;   /* main.c 中定义 */

/*
 
 * SSI 24位数据帧 (MSB先收到):
 *   raw[23]     = 错误/起始标志位 (正常=1)
 *   raw[22:9]   = 14位角度数据
 *   raw[8:5]    = 4位磁场状态
 *   raw[5:0]    = 6位CRC校验值
 *
 * 提取方式 (显式移位掩码):
 *   angle_data = (raw >> 9) & 0x3FFF    // 14-bit angle at [22:9]
 *   crc_result = raw & 0x3F             // 6-bit CRC at [5:0]
 *   CRC输入    = raw >> 6               // 18-bit data input to CRC6
 *

 */

 static MT6701_SensorType mt6701 = {0};
 //DMA接收缓冲区
 uint8_t mt6701_rx_buf[3] = {0};
 float elec_zero_offset = 0.0f;

 /*
*********************************************************************************************************
 * 函 数 名: MT6701_CalcCRC
 * 功能说明: 计算MT6701数据的CRC6校验值。
 * 形    参: data: 18位原始数据 (D[13:0]角度 + Mg[3:0]磁场状态)
 * 返 回 值: 6位CRC校验结果。
 * 说    明: 多项式 x^6 + x + 1 (0x43)，单次输入18bit数据。
*********************************************************************************************************
*/
 static uint8_t MT6701_CalcCRC(uint32_t data)
{
    uint8_t  crc        = 0;
    uint32_t polynomial = 0x43;  /* x^6 + x + 1 */

    for (int i = 17; i >= 0; i--)
    {
        uint8_t bit = (data >> i) & 1U;
        crc <<= 1;
        if ((crc >> 6) ^ bit)
        {
            crc ^= polynomial;
        }
        crc &= 0x3F;  /* 仅保留低6位 */
    }
    return crc;
}

/*
*********************************************************************************************************
 * 函 数 名: MT6701_Init
 * 功能说明: 初始化MT6701传感器。
 * 形    参: 无。
 * 返 回 值: 无。
 * 说    明: 配置PD2为推挽输出作为CS片选信号，初始拉高。
*********************************************************************************************************
*/
void MT6701_Init(void)
{
    MT6701_CS_HIGH();
    /* 清零传感器状态 */
    memset(&mt6701, 0, sizeof(mt6701));
    mt6701.error_filter_cnt = 5;
}

/*
*********************************************************************************************************
 * 函 数 名: MT6701_TriggerRead
 * 功能说明: 拉低CS并启动DMA+SPI接收3字节数据。
 * 形    参: 无。
 * 返 回 值: 无。
 * 说    明: 由TIM1 20kHz ISR中调用。DMA完成后由HAL_SPI_RxCpltCallback回调处理数据。
*********************************************************************************************************
*/
void MT6701_TriggerRead(void)
{
    MT6701_CS_LOW();
    HAL_SPI_Receive_DMA(&hspi1, mt6701_rx_buf, 3);
}

/*
*********************************************************************************************************
 * 函 数 名: MT6701_ProcessDMA
 * 功能说明: DMA接收完成后处理MT6701数据，含CRC校验与错误滤波。
 * 形    参: 无。
 * 返 回 值: 无 (结果存入全局mt6701.mech_angle)。
 * 说    明: 由HAL_SPI_RxCpltCallback中调用。
 *          CS已在本函数内拉高。
 *          CRC仅作质量标志，不阻挡角度更新（匹配例程行为）。
*********************************************************************************************************
*/
void MT6701_ProcessDMA(void)
{
    uint32_t raw;
    uint16_t angle_cnt;

    MT6701_CS_HIGH();

    /* 合并3字节为24位原始值 (MSB在前) */
    raw = (uint32_t)(mt6701_rx_buf[0] << 16 |
                     mt6701_rx_buf[1] << 8  |
                     mt6701_rx_buf[2]);

    /* 检测磁铁远离 (全零数据) */
    if (raw == 0x00000000U)
    {
        mt6701.error_raw = 1;
        goto err_filter;
    }

    /* CRC6校验 */
    if (MT6701_CalcCRC(raw >> 6) == (raw & MT6701_CRC_MASK))
    {
        mt6701.error_raw = 0;   /* 校验通过 */
    }
    /* CRC失败不设error_raw=1，匹配例程行为：CRC仅作质量参考 */

    /* 无论CRC是否通过，使用本次数据计算角度 */
    mt6701.data_raw = raw;

    /* 提取14位角度 [22:9]，转换为机械角度 [0, 2π] 弧度 */
    angle_cnt = (uint16_t)((mt6701.data_raw & MT6701_ANGLE_MASK) >> MT6701_ANGLE_SHIFT);
    mt6701.mech_angle = (float)angle_cnt * TWO_PI / (float)MT6701_COUNTER_MAX;

    /* 保存本次有效数据 */
    mt6701.data_last = mt6701.data_raw;

err_filter:
    /* 错误滤波: 连续5次状态一致才更新error_valid */
    if (mt6701.error_raw != mt6701.error_valid)
    {
        if (mt6701.error_filter_cnt > 0U)
        {
            mt6701.error_filter_cnt--;
        }
        else
        {
            mt6701.error_valid = mt6701.error_raw;
        }
    }
    else
    {
        mt6701.error_filter_cnt = 5;
    }
}

/*
*********************************************************************************************************
 * 函 数 名: MT6701_GetAngle
 * 功能说明: 获取当前机械角度。
 * 形    参: 无。
 * 返 回 值: 机械角度 [0, 2π] 弧度。
*********************************************************************************************************
*/
float MT6701_GetAngle(void)
{
    return mt6701.mech_angle;
}

/*
 * SPI1 DMA 接收完成回调（HAL 约定函数名，自动被调用）：
 * DMA 把3字节收完后在这里拉高CS并解析出角度
 */
void HAL_SPI_RxCpltCallback(SPI_HandleTypeDef *hspi)
{
    if (hspi->Instance == SPI1)
    {
        MT6701_ProcessDMA();
    }
}

void Encoder_CalibOffset(void)
{
    float sin_sum = 0.0f;
    float cos_sum = 0.0f;
    float duty_u, duty_v, duty_w;

    /* 标定独占输出级：挂起 20kHz 电流环，防止零矢量覆盖对齐 CCR */
    motor_state = 0;
    foc_calibrating = 1;

    //将转子拖到电角度0位
    SVPWM_calc(0.55f, 0.0f, &duty_u, &duty_v, &duty_w);
    __HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_1, (uint16_t)(duty_u * MOTOR_PWM_ARR));
    __HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_2, (uint16_t)(duty_v * MOTOR_PWM_ARR));
    __HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_3, (uint16_t)(duty_w * MOTOR_PWM_ARR));

    //等转子震荡衰减
    HAL_Delay(1500);

    //采样100次，向量平均（每次间隔2ms，让噪声有机会被平均掉）
    for(int i = 0; i < 100; i++)
    {
        float a = MT6701_GetAngle();
        sin_sum += sinf(a);
        cos_sum += cosf(a);
        HAL_Delay(2);
    }
    
    //使用atan2向量平均避免算术平均=3.14 例如一个点震荡0.01<->6.27
    elec_zero_offset = atan2f(sin_sum, cos_sum);

    //归一化
    if(elec_zero_offset < 0) elec_zero_offset += TWO_PI;

    //释放电机
    SVPWM_calc(0, 0, &duty_u, &duty_v, &duty_w);
    __HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_1, (uint16_t)(duty_u * MOTOR_PWM_ARR));
    __HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_2, (uint16_t)(duty_v * MOTOR_PWM_ARR));
    __HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_3, (uint16_t)(duty_w * MOTOR_PWM_ARR));

    //解除门控，电流环恢复接管
    foc_calibrating = 0;

    printf("elec_zero_offset: %f\r\n", elec_zero_offset);
}

/* 机械角 -> 电角度：(θm - 零偏) × 极对数，归一化到 0~2π
 * 方向暂定 +1，开环正转时若发现 mech_angle 往下掉，改为 (offset - θm) */
float Encoder_GetElecAngle(void)
{
    float theta_e = (MT6701_GetAngle() - elec_zero_offset)
                    * MOTOR_POLE_PAIRS * SPEED_DIRECTION;

    /* fmodf 对负数返回负值，所以负结果 +2π */
    theta_e = fmodf(theta_e, TWO_PI);
    if (theta_e < 0.0f) theta_e += TWO_PI;

    /* 注意：本函数在 20kHz 中断里被调用，严禁 printf！ */

    return theta_e;
}

float motor_rad(void)
{
    float current_speed = MT6701_GetAngle();
    static float last_mach_speed = 0;

    float mech_rad = (current_speed - last_mach_speed) / 0.001f;
    last_mach_speed = current_speed;

    /* 回绕折返：角度 0<->2π 跳变时差分会是 ±2π，正常转速不可能超过半圈每毫秒，
     * 超过 ±π 说明是回绕，修正回来（不修的话反转/过零瞬间速度会飙成巨大值） */
    if (mech_rad >  PI) mech_rad -= TWO_PI;
    if (mech_rad < -PI) mech_rad += TWO_PI;

    //rad/s
    float mech_speed = mech_rad * SPEED_DIRECTION;

    //rad/s -> RPM
    float Motor_RPM = mech_speed * 60 / TWO_PI;

    //低通滤波
    static float Motor_RPM_LPF = 0;
    Motor_RPM_LPF = Motor_RPM_LPF * (1 - FILTER_COEFF) + Motor_RPM * FILTER_COEFF;
    Motor_RPM = Motor_RPM_LPF;

    return Motor_RPM;
}


