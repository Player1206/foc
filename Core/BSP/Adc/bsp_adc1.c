#include "bsp_adc1.h"
#include "FOC_math.h"
#include "stm32g4xx_hal_adc_ex.h"

extern ADC_HandleTypeDef hadc1;

static uint16_t calib_cnt = 0; // 校准计数器
static uint16_t raw_a = 0; // 原始电流A值
static uint16_t raw_b = 0; // 原始电流B值
static uint16_t raw_c = 0; // 原始电流C值
static float offset_a = 0; // 校准电流A偏移值
static float offset_b = 0; // 校准电流B偏移值
static float offset_c = 0; // 校准电流C偏移值
static uint32_t calib_sum_a = 0; // 校准电流A累加值
static uint32_t calib_sum_b = 0; // 校准电流B累加值
static uint32_t calib_sum_c = 0; // 校准电流C累加值

volatile float current_a = 0.0f; // 校准后的电流A值
volatile float current_b = 0.0f; // 校准后的电流B值
volatile float current_c = 0.0f; // 校准后的电流C值

extern int32_t log_iu[LOG_len];
extern int32_t log_iv[LOG_len];
extern int32_t log_iw[LOG_len];
extern volatile int32_t log_index_i;

/* 电流日志缓冲（ISR 写入，主循环打印），单位 mA */
int32_t log_iu[LOG_len];
int32_t log_iv[LOG_len];
int32_t log_iw[LOG_len];
volatile int32_t log_index_i = 0;

//static uint8_t log_div = 0; // 日志分频计数器：20kHz/20 = 1kHz 记录

void BSP_ADC1_Init(void)
{
    // 启动ADC1校准
    HAL_ADCEx_Calibration_Start(&hadc1, ADC_SINGLE_ENDED);
    
    // 启动ADC1注入通道
    HAL_ADCEx_InjectedStart_IT(&hadc1);
}

void HAL_ADCEx_InjectedConvCpltCallback(ADC_HandleTypeDef *hadc)
{
    if (hadc->Instance == ADC1)
    {
        raw_a = HAL_ADCEx_InjectedGetValue(&hadc1, ADC_INJECTED_RANK_1);
        raw_b = HAL_ADCEx_InjectedGetValue(&hadc1, ADC_INJECTED_RANK_2);
        raw_c = HAL_ADCEx_InjectedGetValue(&hadc1, ADC_INJECTED_RANK_3);
        
        if(calib_cnt < 1000)
        {
            calib_sum_a += raw_a;
            calib_sum_b += raw_b;
            calib_sum_c += raw_c;
            calib_cnt++;

            if(calib_cnt >= 1000)
            {
                offset_a = (float)calib_sum_a / calib_cnt;
                offset_b = (float)calib_sum_b / calib_cnt;
                offset_c = (float)calib_sum_c / calib_cnt;
            }
            return;
        }

        // 计算校准后的电流值
        current_a = -(raw_c - offset_c) * ADC1_LSB;//(raw_a - offset_a) * ADC1_LSB;
        current_b = -(raw_b - offset_b) * ADC1_LSB;
        current_c = -(raw_a - offset_a) * ADC1_LSB;//raw_c - offset_c) * ADC1_LSB;

        /*
            共模误差扣除：KCL ia+ib+ic 恒为0，
            三相之和的 1/3 就是三个通道共同漂移的量
        */
        {
            float common = (current_a + current_b + current_c) * 0.33333333f;
            current_a -= common;
            current_b -= common;
            current_c -= common;
        }

        /* 20kHz 电流环：Clarke -> Park -> 双PI -> 反Park -> SVPWM 输出
         * 标定期间挂起（foc_calibrating=1），防止零矢量覆盖标定对齐矢量 */
        if (!foc_calibrating)
        {
            ElectricityPID_Calculate();
        }

        if(log_index_i < LOG_len)
        {
            log_iu[log_index_i] = (int32_t)(current_a * 1000);
            log_iv[log_index_i] = (int32_t)(current_b * 1000);
            log_iw[log_index_i] = (int32_t)(current_c * 1000);
            log_index_i++;
        }

        /* 触发 MT6701 编码器 SPI DMA 读取
         * 流水线时序：本周期触发(约2.3~4.5us传完)，DMA回调里解析，
         * 下个 20kHz 周期角度已就绪 */
        MT6701_TriggerRead();

    }
}
