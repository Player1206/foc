#include "FOC_math.h"
#include "Motor.h"
#include "PID.h"
#include "bsp_adc1.h"
#include "bsp_spi1.h"
#include <math.h>
#include <stdint.h>

volatile float Target_speed = 0;
volatile float Actual_speed = 0;

/* 零偏标定门控：标定期间电流环 ISR 挂起，
 * 否则 20kHz 零矢量输出会覆盖标定写入的对齐矢量，
 * 转子拖不到位 -> dq 坐标系与磁极错位 -> 闭环锁死不出力矩 */
volatile uint8_t foc_calibrating = 0;

#define I_PID_KP    0.3003f
#define I_PID_KI    0.06784f
#define I_PID_ILIM  8.8f
#define I_PID_OLIM  0.6f

/* 速度环 PID 初值（1kHz 执行，输出 = iq 给定，单位 A）*/
PID_Init SpeedPID = {
    .Kp = 0.00055f,//0.02194f,
    .Ki = 0.000004f,
    .integral_limit = 13000.0f,
    .output_limit = 0.6f,
};

PID_Init electricity_Iq_PID = {
	.Kp = I_PID_KP,
	.Ki = I_PID_KI,
	.integral_limit = I_PID_ILIM,
	.output_limit = I_PID_OLIM,
};

PID_Init electricity_Id_PID = {
	.Kp = I_PID_KP,
	.Ki = I_PID_KI,
	.integral_limit = I_PID_ILIM,
	.output_limit = I_PID_OLIM,
};

volatile float foc_iq_ref = 0.0f;   /* 速度环输出，闭环后由 20kHz 电流环读取 */
volatile float foc_IF_iq = 0.0f;
volatile float foc_iq_meas = 0.0f;  /* 实测 i_q，调试打印用 */
volatile float foc_id_meas = 0.0f;  /* 实测 i_d，调试打印用 */

static void SpeedPID_Reset(void)
{
    SpeedPID.error = 0.0f;
    SpeedPID.last_error = 0.0f;
    SpeedPID.integral = 0.0f;
    SpeedPID.derivative = 0.0f;
    SpeedPID.output = 0.0f;
    foc_iq_ref = 0.0f;
}

//速度环：由 100Hz 定时器调用，输出 iq 给定(A)
float SpeedPID_Calculate(float target_rpm)
{
    Actual_speed = motor_rad();
    SpeedPID.Target = target_rpm;

    if (foc_calibrating || !motor_state)
    {
        SpeedPID_Reset();
        return 0.0f;
    }

    const float error = target_rpm - Actual_speed;
    float next_integral = SpeedPID.integral + error;

    if (next_integral > SpeedPID.integral_limit)
    {
        next_integral = SpeedPID.integral_limit;
    }
    else if (next_integral < -SpeedPID.integral_limit)
    {
        next_integral = -SpeedPID.integral_limit;
    }

    const float derivative = error - SpeedPID.last_error;
    const float raw_output =
        SpeedPID.Kp * error +
        SpeedPID.Ki * next_integral +
        SpeedPID.Kd * derivative;

    const uint8_t saturating_high =
        (raw_output > SpeedPID.output_limit) && (error > 0.0f);
    const uint8_t saturating_low =
        (raw_output < -SpeedPID.output_limit) && (error < 0.0f);

    /* Freeze integration only while the error keeps driving deeper into saturation. */
    if (!saturating_high && !saturating_low)
    {
        SpeedPID.integral = next_integral;
    }

    SpeedPID.error = error;
    SpeedPID.derivative = derivative;
    SpeedPID.last_error = error;
    SpeedPID.output = raw_output;

    if (SpeedPID.output > SpeedPID.output_limit)
    {
        SpeedPID.output = SpeedPID.output_limit;
    }
    else if (SpeedPID.output < -SpeedPID.output_limit)
    {
        SpeedPID.output = -SpeedPID.output_limit;
    }

    foc_iq_ref = SpeedPID.output;

    return SpeedPID.output;
}

/* 电流环：20kHz，在 ADC 采样完成后调用
 * 链路：Clarke(完整式) -> Park -> 双PI -> 反Park -> Motor_Update_SVPWM 输出级 */
void ElectricityPID_Calculate(void)
{
	/* 停机门控（K1 控制 motor_state）：零矢量 + 复位积分器，防上电饱和 */
	if (!motor_state)
	{
		electricity_Iq_PID.integral = 0.0f;
		electricity_Iq_PID.output = 0.0f;
		electricity_Id_PID.integral = 0.0f;
		electricity_Id_PID.output = 0.0f;
		Motor_Update_SVPWM(0.0f, 0.0f);
		return;
	}

	/* Clarke 完整式：2/3·ia − 1/3·ib − 1/3·ic */
	float i_alpha = 0.66666667f * current_a - 0.33333334f * current_b - 0.33333334f * current_c;
	float i_beta = (current_b - current_c) * ONE_BY_SQRT3;

	/* Park：角度只取一次，sin/cos 共用 */
	float theta = Encoder_GetElecAngle();
	float s = sinf(theta);
	float c = cosf(theta);
	float i_d =  i_alpha * c + i_beta * s;
	float i_q = -i_alpha * s + i_beta * c;
	foc_iq_meas = i_q;      /* 导出给调试打印 */
	foc_id_meas = i_d;

	/* 双 PI：q 轴跟速度环给定，d 轴压到 0 */
    //electricity_Iq_PID.Target = foc_IF_iq;
	electricity_Iq_PID.Target = foc_iq_ref;
	electricity_Id_PID.Target = 0.0f;
	float v_q = PID_Calculate(&electricity_Iq_PID, i_q);
	float v_d = PID_Calculate(&electricity_Id_PID, i_d);

	/* 反 Park：dq -> αβ */
	float v_alpha = v_d * c - v_q * s;
	float v_beta  = v_d * s + v_q * c;

	Motor_Update_SVPWM(v_alpha, v_beta);
}

/* 注册到 TIM3 100Hz 节拍的包装函数
 * 标定期间（方向/零偏标定）挂起：防止速度环每拍清空测速窗口，
 * 破坏 Encoder_CalibDirection 的脉冲统计 */
void Speed_Loop_Tick(void)
{
    if (foc_calibrating || !motor_state)
    {
        SpeedPID_Reset();
        return;
    }
    SpeedPID_Calculate(Target_speed);
}


