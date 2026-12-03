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
 *   raw[23:10]  = 14位角度数据 D[13:0]
 *   raw[9:6]    = 4位磁场状态 Mg[3:0]
 *   raw[5:0]    = 6位CRC校验值 CRC[5:0]
 *
 * 提取方式 (显式移位掩码):
 *   angle_data = (raw >> 10) & 0x3FFF   // 14-bit angle at [23:10]
 *   crc_result = raw & 0x3F             // 6-bit CRC at [5:0]
 *   CRC输入    = raw >> 6               // 18-bit data input to CRC6
 */

 static MT6701_SensorType mt6701 = {0};
 /* DMA接收缓冲区（3字节：24位SSI帧） */
 uint8_t mt6701_rx_buf[3] = {0};
 float elec_zero_offset = 0.0f;

 /* 运行时方向系数：默认取宏值，上电由 Encoder_CalibDirection 自动覆盖 */
 float enc_direction = SPEED_DIRECTION;

 /* RPM 换算常数: 60×10^6 / 16384（脉冲数→RPM，配 period_sum 的 µs 时间） */
 #define MT6701_PULSE_TO_RPM  (60.0e6f / (float)MT6701_COUNTER_MAX)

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
 * 说    明: 拉高CS并清零传感器状态；PD2方向由GPIO初始化代码配置。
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
 * 说    明: 由ADC1注入转换完成回调（20kHz）调用。DMA完成后由HAL_SPI_RxCpltCallback处理数据。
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

    /* 提取14位角度 [23:10]，转换为机械角度 [0, 2π] 弧度 */
    angle_cnt = (uint16_t)((mt6701.data_raw & MT6701_ANGLE_MASK) >> MT6701_ANGLE_SHIFT);
    mt6701.mech_angle = (float)angle_cnt * TWO_PI / (float)MT6701_COUNTER_MAX;

    /* ---- 官方式测速累计（移植自 iRDT bsp_spi_mt6701.c）----
     * 每拍把带回绕处理的计数差累加进 pulse_sum，时间累加进 period_sum；
     * 速度环按窗口读走并清零。低速分辨率由窗口长度决定，与速度环频率解耦 */
    {
        int32_t cnt_diff = (int32_t)angle_cnt - (int32_t)mt6701.cnt_last;
        if (mt6701.cnt_init == 0U)
        {
            mt6701.cnt_init = 1U;       /* 首个有效样本只同步计数，不算差分 */
        }
        else
        {
            if (cnt_diff > (int32_t)MT6701_COUNTER_HALF)        cnt_diff -= (int32_t)MT6701_COUNTER_MAX;
            else if (cnt_diff < -(int32_t)MT6701_COUNTER_HALF)  cnt_diff += (int32_t)MT6701_COUNTER_MAX;
            mt6701.pulse_sum  += cnt_diff;
            mt6701.period_sum += (int32_t)MT6701_UPDATE_US;
        }
        mt6701.cnt_last = (int16_t)angle_cnt;
    }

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

/* 机械角 -> 电角度：(θm - 零偏) × 极对数 × 方向，归一化到 0~2π
 * 方向用运行时变量 enc_direction（由 Encoder_CalibDirection 自动标定），
 * 与测速共用同一个值 —— 保证力矩极性与速度反馈极性天然一致 */
float Encoder_GetElecAngle(void)
{
    float theta_e = (MT6701_GetAngle() - elec_zero_offset)
                    * MOTOR_POLE_PAIRS * enc_direction;

    /* fmodf 对负数返回负值，所以负结果 +2π */
    theta_e = fmodf(theta_e, TWO_PI);
    if (theta_e < 0.0f) theta_e += TWO_PI;

    /* 注意：本函数在 20kHz 中断里被调用，严禁 printf！ */

    return theta_e;
}

/* ---- 官方式测速原语（移植自 iRDT bsp_spi_mt6701.c）---- */

/* 读取窗口累计值（不清零），用于方向标定 */
void Encoder_GetSpeedSum(int32_t *pulse, int32_t *period)
{
    *pulse  = mt6701.pulse_sum;
    *period = mt6701.period_sum;
}

/* 清零累计窗口（period 置 1 防除零，照官方） */
void Encoder_ClearSpeedSum(void)
{
    mt6701.pulse_sum  = 0;
    mt6701.period_sum = 1;
}

/* 计算窗口平均转速并清零窗口。
 * 返回"编码器计数增加为正"的原始 RPM —— 方向修正统一在 motor_rad() 出口做 */
static float Encoder_CalcSpeedRaw(void)
{
    int32_t pulse  = mt6701.pulse_sum;
    int32_t period = mt6701.period_sum;

    Encoder_ClearSpeedSum();

    if (period <= 0) return 0.0f;
    return ((float)pulse * MT6701_PULSE_TO_RPM) / (float)period;
}

/* 100Hz 速度环调用：官方式窗口测速 + 单点方向修正 + 可选一阶低通。
 * 每 SPEED_MEAS_WINDOW_MS 更新一次窗口平均速度，其余拍保持上次值。
 * 返回 RPM，符号约定：+Vq 力矩方向（电角度增加方向）为正 */
float motor_rad(void)
{
    static float rpm_out = 0.0f;
    static uint16_t win_cnt = 0;

    win_cnt++;
    if (win_cnt >= SPEED_MEAS_WINDOW_MS)
    {
        win_cnt = 0;
        /* 方向单点处理（对应官方 encoder_calc_speed 出口的符号统一）：
         * enc_direction = -1 表示电角度正转时编码器计数减少，取负恢复极性 */
        float rpm_new = Encoder_CalcSpeedRaw() * enc_direction;

        /* 窗口本身已是 10ms 平均，这里仅留一档可选低通（1.0f = 关闭） */
        rpm_out = rpm_out * (1.0f - FILTER_COEFF) + rpm_new * FILTER_COEFF;
    }
    /* 窗口未满的拍保持上次值 */

    return rpm_out;
}

/* 强制电角度输出电压矢量（仅标定用）：theta_e 处施加 q 轴电压 vq
 * 反 Park（vd=0）: v_alpha = -vq·sinθ, v_beta = vq·cosθ */
static void Motor_ApplyVoltageTheta(float theta_e, float vq)
{
    float s = sinf(theta_e);
    float c = cosf(theta_e);
    float duty_u, duty_v, duty_w;

    SVPWM_calc(-vq * s, vq * c, &duty_u, &duty_v, &duty_w);
    __HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_1, (uint16_t)(duty_u * MOTOR_PWM_ARR));
    __HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_2, (uint16_t)(duty_v * MOTOR_PWM_ARR));
    __HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_3, (uint16_t)(duty_w * MOTOR_PWM_ARR));
}

/*
*********************************************************************************************************
* 函 数 名: Encoder_CalibDirection
* 功能说明: 官方式方向自动标定（移植自 iRDT bsp_encoder.c encoder_calibration）。
*           正向扫 1 个电周期拖动转子 -> 读累计脉冲 first；
*           反向扫回（不清零，累计值自然回落）-> 读 second；
*           比较 first/second 判定"电角度正转时编码器计数是增还是减"。
* 说    明: 必须在 Encoder_CalibOffset() 之后调用（需要零偏已就绪）；
*           标定期间转子会正反各转约 51 机械度（1/7 圈 × 2），请留出空间；
*           全程约 2~3 秒。
*********************************************************************************************************
*/
void Encoder_CalibDirection(void)
{
    const int STEPS = 1000;              /* 扫描步数：1 电周期，每步 1ms */
    const float VQ_CALIB = 0.35f;        /* 拖动电压幅值（标幺，<0.866 线性区） */
    int32_t first_pulse = 0, second_pulse = 0, period = 0;
    float vq = 0.0f;

    /* 标定独占输出级，同时 Speed_Loop_Tick 已被 foc_calibrating 门控挂起，
     * 不会抢清测速窗口 */
    foc_calibrating = 1;

    Encoder_ClearSpeedSum();

    /* 正向扫: 强制 theta_e 从 0 匀速增加到 2π（磁场正转 1 电周期），转子跟随 */
    for (int i = 1; i <= STEPS; i++)
    {
        if (vq < VQ_CALIB) vq += 0.0005f;   /* 渐增防抖动（照官方） */
        Motor_ApplyVoltageTheta((float)i / (float)STEPS * TWO_PI, vq);
        HAL_Delay(1);
    }
    Encoder_GetSpeedSum(&first_pulse, &period);

    /* 反向扫回: 窗口不清零，反扫的负脉冲把累计值拉回 ~0（官方技巧） */
    for (int i = STEPS; i >= 0; i--)
    {
        Motor_ApplyVoltageTheta((float)i / (float)STEPS * TWO_PI, vq);
        HAL_Delay(1);
    }
    Encoder_GetSpeedSum(&second_pulse, &period);

    /* 判定（照官方逻辑，second≈0 时等价于看 first 的符号） */
    if (first_pulse == second_pulse)
    {
        printf("[DIR] calib FAIL: rotor did not move (first=%ld second=%ld), keep dir=%.0f\r\n",
               (long)first_pulse, (long)second_pulse, enc_direction);
    }
    else if (first_pulse < second_pulse)
    {
        enc_direction = -1.0f;   /* 电角度正转时编码器计数减少 */
        printf("[DIR] encoder direction == CCW (first=%ld, second=%ld) -> dir=-1\r\n",
               (long)first_pulse, (long)second_pulse);
    }
    else
    {
        enc_direction = +1.0f;   /* 电角度正转时编码器计数增加 */
        printf("[DIR] encoder direction == CW (first=%ld, second=%ld) -> dir=+1\r\n",
               (long)first_pulse, (long)second_pulse);
    }

    /* 释放电机，回到零矢量 */
    vq = 0.0f;
    Motor_ApplyVoltageTheta(0.0f, 0.0f);
    foc_calibrating = 0;
}


