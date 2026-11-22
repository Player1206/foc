#include "Motor.h"
#include <math.h>

/*
 * 256 点正弦表，满量程 0 ~ 4095，中心值 2048
 * 公式: table[i] = round(2047.5 + 2047.5 * sin(2*PI*i/256))
 * 用途: 查表值按调制比缩放后映射到 TIM1 CCR 范围
 */
static const uint16_t sine_table[MOTOR_SINE_SIZE] = {
    2048, 2098, 2148, 2198, 2248, 2298, 2348, 2398,
    2447, 2496, 2545, 2594, 2642, 2690, 2737, 2784,
    2831, 2877, 2923, 2968, 3013, 3057, 3100, 3143,
    3185, 3226, 3267, 3307, 3346, 3385, 3423, 3459,
    3495, 3530, 3565, 3598, 3630, 3662, 3692, 3722,
    3750, 3777, 3804, 3829, 3853, 3876, 3898, 3919,
    3939, 3958, 3975, 3992, 4007, 4021, 4034, 4045,
    4056, 4065, 4073, 4080, 4085, 4089, 4093, 4094,
    4095, 4094, 4093, 4089, 4085, 4080, 4073, 4065,
    4056, 4045, 4034, 4021, 4007, 3992, 3975, 3958,
    3939, 3919, 3898, 3876, 3853, 3829, 3804, 3777,
    3750, 3722, 3692, 3662, 3630, 3598, 3565, 3530,
    3495, 3459, 3423, 3385, 3346, 3307, 3267, 3226,
    3185, 3143, 3100, 3057, 3013, 2968, 2923, 2877,
    2831, 2784, 2737, 2690, 2642, 2594, 2545, 2496,
    2447, 2398, 2348, 2298, 2248, 2198, 2148, 2098,
    2048, 1997, 1947, 1897, 1847, 1797, 1747, 1697,
    1648, 1599, 1550, 1501, 1453, 1405, 1358, 1311,
    1264, 1218, 1172, 1127, 1082, 1038,  995,  952,
     910,  869,  828,  788,  749,  710,  672,  636,
     600,  565,  530,  497,  465,  433,  403,  373,
     345,  318,  291,  266,  242,  219,  197,  176,
     156,  137,  120,  103,   88,   74,   61,   50,
      39,   30,   22,   15,   10,    6,    2,    1,
       0,    1,    2,    6,   10,   15,   22,   30,
      39,   50,   61,   74,   88,  103,  120,  137,
     156,  176,  197,  219,  242,  266,  291,  318,
     345,  373,  403,  433,  465,  497,  530,  565,
     600,  636,  672,  710,  749,  788,  828,  869,
     910,  952,  995, 1038, 1082, 1127, 1172, 1218,
    1264, 1311, 1358, 1405, 1453, 1501, 1550, 1599,
    1648, 1697, 1747, 1797, 1847, 1897, 1947, 1997
};

extern TIM_HandleTypeDef htim1;

volatile float target_frequency = 0; // 目标频率，单位 Hz
volatile float current_frequency = 0; // 当前频率，单位 Hz
static volatile uint32_t phase;
static volatile uint32_t phase_step;
uint16_t motor_sector = 0;

int32_t log_u[LOG_len];
int32_t log_v[LOG_len];
int32_t log_w[LOG_len];
volatile int32_t log_index = 0;

uint16_t motor_state = 0; // 电机状态，0: 停止，1: 运行

void Motor_Update(void)
{
    uint32_t phase_u;
    uint32_t phase_v;
    uint32_t phase_w;

    int32_t sine_u;
    int32_t sine_v;
    int32_t sine_w;

    int32_t duty_u;
    int32_t duty_v;
    int32_t duty_w;

    /*
        根据当前电角度计算相位步进 freq/PWM频率 x 2^32，累加到 phase 中
        先映射到0~2^32-1的范围，再通过查表计算占空比
    */
    phase_step = (uint32_t)(target_frequency / MOTOR_PWM_FREQ * 4294967296.0f); // 
    phase += phase_step;

    /*
        计算三相电角度，分别为 0、120、240 度
    */
    phase_u = phase;
    phase_v = phase + 0x55555555; // 120 度相
    phase_w = phase + 0xAAAAAAAA; // 240 度相

    /*
        查表计算三相电角度对应的占空比
        映射回0~256
    */
    sine_u = sine_table[(phase_u >> 24) & 0xFF] - 2048;
    sine_v = sine_table[(phase_v >> 24) & 0xFF] - 2048;
    sine_w = sine_table[(phase_w >> 24) & 0xFF] - 2048;

    /*
        根据调制比计算三相占空比
        映射占空比到 TIM1 CCR 范围
        把-2048~2047 映射到 +350~+350 的范围
        所以占空比的范围是 2125 ± 350，即 1775~2475
    */
    duty_u = MOTOR_PWM_CENTER + (sine_u * 350) / 2047; // 调制比为 35%
    duty_v = MOTOR_PWM_CENTER + (sine_v * 350) / 2047;
    duty_w = MOTOR_PWM_CENTER + (sine_w * 350) / 2047;

    if(duty_u > MOTOR_PWM_ARR - 100) duty_u = MOTOR_PWM_ARR - 100;
    if(duty_u < 100) duty_u = 100;
    if(duty_v > MOTOR_PWM_ARR - 100) duty_v = MOTOR_PWM_ARR - 100;
    if(duty_v < 100) duty_v = 100;
    if(duty_w > MOTOR_PWM_ARR - 100) duty_w = MOTOR_PWM_ARR - 100;
    if(duty_w < 100) duty_w = 100;

    /*
        更新 TIM1 的 CCR 寄存器，设置三相 PWM 的占空比
    */
    __HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_1, (uint16_t)duty_u);
    __HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_2, (uint16_t)duty_v);
    __HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_3, (uint16_t)duty_w);

    if(log_index < LOG_len)
    {
        log_u[log_index] = duty_u;
        log_v[log_index] = duty_v;
        log_w[log_index] = duty_w;
        log_index++; 
    }
}

void Motor_Update_SVPWM(void)
{
    float theta;              /* 电角度 */
    float V_alpha, V_beta;
    float duty_u, duty_v, duty_w;

    uint16_t ccr_u, ccr_v, ccr_w;

    if(!motor_state) return;


    /*
        频率斜坡：current_frequency 以固定步进逼近 target_frequency，
        防止频率阶跃导致失步（步进 MOTOR_RAMP_STEP = 20 Hz/s @20kHz）
    */
    if(current_frequency < target_frequency)
    {
        current_frequency += MOTOR_RAMP_STEP;
        if(current_frequency > target_frequency)
            current_frequency = target_frequency;
    }
    else if(current_frequency > target_frequency)
    {
        current_frequency -= MOTOR_RAMP_STEP;
        if(current_frequency < target_frequency)
            current_frequency = target_frequency;
    }

    /* 32 位相位累加器（DDS），步进由斜坡后的实际频率决定 */
    phase_step = (uint32_t)(current_frequency / MOTOR_PWM_FREQ * 4294967296.0f);
    phase += phase_step;

    /* 相位映射到 0~2π 电角度 */
    theta = ((float)phase / 4294967296.0f) * TWO_PI;

    /* 旋转电压矢量：幅值 = 调制比，角度 = theta（float 运算，M4F 硬件加速） */
    V_alpha = MOTOR_SVPWM_MODULATION * cosf(theta);
    V_beta  = MOTOR_SVPWM_MODULATION * sinf(theta);

    SVPWM_calc(V_alpha, V_beta, &duty_u, &duty_v, &duty_w);

    ccr_u = (uint16_t)(duty_u * MOTOR_PWM_ARR);
    ccr_v = (uint16_t)(duty_v * MOTOR_PWM_ARR);
    ccr_w = (uint16_t)(duty_w * MOTOR_PWM_ARR);

    if(ccr_u > MOTOR_PWM_ARR) ccr_u = MOTOR_PWM_ARR;
    if(ccr_v > MOTOR_PWM_ARR) ccr_v = MOTOR_PWM_ARR;
    if(ccr_w > MOTOR_PWM_ARR) ccr_w = MOTOR_PWM_ARR;

    __HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_1, ccr_u);
    __HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_2, ccr_v);
    __HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_3, ccr_w);

    /*
        日志采集：50 分频 → 400 Hz 采样率，
        1000 条覆盖 2.5 s（10 Hz 正弦 = 25 个完整周期），
        采集间隔 2.5 s，打印约 0.4 s，主循环大部分时间空闲
    */
    static uint8_t log_div = 0;
    log_div++;
    if(log_div >= 50)
    {
        log_div = 0;
        if(log_index < LOG_len)
        {
            log_u[log_index] = (int32_t)ccr_u;
            log_v[log_index] = (int32_t)ccr_v;
            log_w[log_index] = (int32_t)ccr_w;
            log_index++;
        }
    }
}

void SVPWM_calc(float V_alpha, float V_beta, float *duty_u, float *duty_v, float *duty_w)
{
    float X, Y, Z;
    float T1, T2, T0;
    float Ta, Tb, Tc;

    uint8_t sector;

    X = V_beta;
    Y = SQRT3_BY_2 * V_alpha + 0.5f * V_beta;
    Z = -SQRT3_BY_2 * V_alpha + 0.5f * V_beta;

    sector = SVPWM_GetSector(V_alpha, V_beta);
    motor_sector = sector;

    /* 伏秒法计算T1和T2

        假设在1扇区，T1为100的作用时间，T2为110的作用时间
        则V_alpha = T1cos0 + T2cos60 = T1 + 0.5T2
        V_beta = T1sin0 + T2sin60
        解得
        T1 = V_alpha - 2_BY_SQRT3 * V_beta
        T2 = 2_BY_SQRT3 * V_beta

        提取公因式得
        T1 = 2_BY_SQRT3 * (SQRT3_BY_2 * V_alpha - 0.5 * V_beta)
        T2 = 2_BY_SQRT3 * V_beta
        
        注意到
        X = V_beta
        Y = SQRT3_BY_2 * V_alpha + 0.5 * V_beta
        Z = -SQRT3_BY_2 * V_alpha + 0.5 * V_beta

        所以
        T1 = -Z; T2 = X;

        其他扇区类似，见下表
    */
    switch(sector)
    {
        case 1: T1 = -Z; T2 = X; break;
        case 2: T1 = Y; T2 = Z; break;
        case 3: T1 = X; T2 = -Y; break;
        case 4: T1 = Z; T2 = -X; break;
        case 5: T1 = -Y; T2 = -Z; break;
        case 6: T1 = -X; T2 = Y; break;
        default: T1 = 0; T2 = 0; break;
    }

    T1 *= TWO_BY_SQRT3;
    T2 *= TWO_BY_SQRT3;
    
    if(T1 < 0) T1 = 0;
    if(T2 < 0) T2 = 0;

    //T0为无磁场时间 总伏秒公式时间为1
    T0 = 1 - T1 - T2;

    if(T0 < 0)
    {
        float sum = T1 + T2;
        if(sum >0)
        {
            T1 /= sum;
            T2 /= sum;
        }
        T0 = 0;
    }

    switch (sector)
    {
        /*
            以1扇区为例
            uvw
            T1 = 100, T2 = 110, T0 = 111 or 000
            则Ta为第三位1的占空比，
            Tb为第二位1的占空比，
            Tc为第一位1的占空比
        */
        case 1:
            Ta = T1 + T2 + T0 * 0.5f;
            Tb = T2 + T0 * 0.5f;
            Tc = T0 * 0.5f;
            break;
        case 2:
            Ta = T1 + T0 * 0.5f;
            Tb = T1 + T2 + T0 * 0.5f;
            Tc = T0 * 0.5f;
            break;
        case 3:
            Ta = T0 * 0.5f;
            Tb = T1 + T2 + T0 * 0.5f;
            Tc = T2 + T0 * 0.5f;
            break;
        case 4:
            Ta = T0 * 0.5f;
            Tb = T1 + T0 * 0.5f;
            Tc = T1 + T2 + T0 * 0.5f;
            break;
        case 5:
            Ta = T2 + T0 * 0.5f;
            Tb = T0 * 0.5f;
            Tc = T1 + T2 + T0 * 0.5f;
            break;
        case 6:
            Ta = T1 + T2 + T0 * 0.5f;
            Tb = T0 * 0.5f;
            Tc = T1 + T0 * 0.5f;
            break;
        default:
            Ta = 0.5f;
            Tb = 0.5f;
            Tc = 0.5f;
            break;
    }

    if(Ta < 0) Ta = 0;
    if(Tb < 0) Tb = 0;
    if(Tc < 0) Tc = 0;
    if(Ta > 1) Ta = 1;
    if(Tb > 1) Tb = 1;
    if(Tc > 1) Tc = 1;

    *duty_u = Ta;
    *duty_v = Tb;
    *duty_w = Tc;
}


/*
    判断扇区
*/
uint8_t SVPWM_GetSector(float V_alpha, float V_beta)
{
    float u1 = V_beta;
    float u2 = -0.5f * V_beta + SQRT3_BY_2 * V_alpha;
    float u3 = -0.5f * V_beta - SQRT3_BY_2 * V_alpha;
    uint8_t code = 0;

    /*
        令u1 = V_beta
        u1 > 0 V_beta > 0时，则在1 2 3扇区
        u2 > 0 V_beta > 0时，则在1 5 6扇区 u2 60度直线 当u2 > 0 扇区小于60度
        u3 > 0 V_beta > 0时，则在3 4 5扇区 u3 120度直线 当u3 > 0 扇区大于120度
    */
    if(u1 > 0.0f) code |= 1U;
    if(u2 > 0.0f) code |= 2U;
    if(u3 > 0.0f) code |= 4U;

    switch(code)
    {
        case 3: return 1; // 110
        case 1: return 2; // 001
        case 5: return 3; // 101
        case 4: return 4; // 100
        case 6: return 5; // 110
        case 2: return 6; // 010
        default: return 0; // 错误情况
    }
}
