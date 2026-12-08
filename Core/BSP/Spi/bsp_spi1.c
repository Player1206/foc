#include "bsp_spi1.h"

#include <stdint.h>
#include <string.h>

extern SPI_HandleTypeDef hspi1;

/*
 * SSI 24-bit frame (MSB first):
 *   raw[23:10] = 14-bit angle
 *   raw[9:6]   = 4-bit magnetic status
 *   raw[5:0]   = 6-bit CRC
 */
static MT6701_SensorType mt6701 = {0};

/* DMA receive buffer for the 24-bit frame. */
uint8_t mt6701_rx_buf[3] = {0};

static uint8_t MT6701_CalcCRC(uint32_t data)
{
    uint8_t crc = 0;
    const uint32_t polynomial = 0x43;

    for (int i = 17; i >= 0; i--)
    {
        uint8_t bit = (data >> i) & 1U;
        crc <<= 1;
        if ((crc >> 6) ^ bit)
        {
            crc ^= polynomial;
        }
        crc &= 0x3F;
    }

    return crc;
}

void MT6701_Init(void)
{
    MT6701_CS_HIGH();
    memset(&mt6701, 0, sizeof(mt6701));
    mt6701.error_filter_cnt = 5;
}

void MT6701_TriggerRead(void)
{
    MT6701_CS_LOW();
    HAL_SPI_Receive_DMA(&hspi1, mt6701_rx_buf, 3);
}

void MT6701_ProcessDMA(void)
{
    uint32_t raw;
    uint16_t angle_cnt;

    MT6701_CS_HIGH();

    raw = (uint32_t)(mt6701_rx_buf[0] << 16 |
                     mt6701_rx_buf[1] << 8  |
                     mt6701_rx_buf[2]);

    if (raw == 0x00000000U)
    {
        mt6701.error_raw = 1;
        goto err_filter;
    }

    if (MT6701_CalcCRC(raw >> 6) == (raw & MT6701_CRC_MASK))
    {
        mt6701.error_raw = 0;
    }

    /* Preserve the reference behavior: CRC is a quality flag, not a data gate. */
    mt6701.data_raw = raw;

    angle_cnt = (uint16_t)((mt6701.data_raw & MT6701_ANGLE_MASK) >> MT6701_ANGLE_SHIFT);
    mt6701.mech_angle = (float)angle_cnt * MT6701_TWO_PI / (float)MT6701_COUNTER_MAX;

    {
        int32_t cnt_diff = (int32_t)angle_cnt - (int32_t)mt6701.cnt_last;

        if (mt6701.cnt_init == 0U)
        {
            mt6701.cnt_init = 1U;
        }
        else
        {
            if (cnt_diff > (int32_t)MT6701_COUNTER_HALF)
            {
                cnt_diff -= (int32_t)MT6701_COUNTER_MAX;
            }
            else if (cnt_diff < -(int32_t)MT6701_COUNTER_HALF)
            {
                cnt_diff += (int32_t)MT6701_COUNTER_MAX;
            }

            mt6701.pulse_sum += cnt_diff;
            mt6701.period_sum += (int32_t)MT6701_UPDATE_US;
        }
        mt6701.cnt_last = (int16_t)angle_cnt;
    }

    mt6701.data_last = mt6701.data_raw;

err_filter:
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

float MT6701_GetAngle(void)
{
    return mt6701.mech_angle;
}

void MT6701_GetSpeedSum(int32_t *pulse, int32_t *period)
{
    *pulse = mt6701.pulse_sum;
    *period = mt6701.period_sum;
}

void MT6701_ClearSpeedSum(void)
{
    mt6701.pulse_sum = 0;
    mt6701.period_sum = 1;
}

void HAL_SPI_RxCpltCallback(SPI_HandleTypeDef *hspi)
{
    if (hspi->Instance == SPI1)
    {
        MT6701_ProcessDMA();
    }
}
