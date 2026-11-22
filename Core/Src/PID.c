#include "PID.h"

PID_Init SpeedPID = {};

// PID计算函数
float PID_Calculate(PID_Init *pid, float actual) 
{
    // 计算当前误差
    pid->error = pid->Target - actual;
    
    // 限制角度
    //if (pid == &AnglePID) 
	//{
    //    if (pid->error > 180) pid->error -= 360;
    //   if (pid->error < -180) pid->error += 360;
    //}

    
    // 积分项计算
    pid->integral += pid->error;
    if (pid->integral > pid->integral_limit) pid->integral = pid->integral_limit;
    else if (pid->integral < -pid->integral_limit) pid->integral = -pid->integral_limit;
    
    // 微分项计算
    pid->derivative = pid->error - pid->last_error;
    
    // PID输出计算
    pid->output = pid->Kp * pid->error + 
                 pid->Ki * pid->integral + 
                 pid->Kd * pid->derivative;
    
    // 输出限幅
    if (pid->output > pid->output_limit) pid->output = pid->output_limit;
    else if (pid->output < -pid->output_limit) pid->output = -pid->output_limit;
    
    // 保存当前误差供下次计算
    pid->last_error = pid->error;
    
    return pid->output;
}