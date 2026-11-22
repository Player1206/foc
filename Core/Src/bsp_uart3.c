#include "bsp_uart3.h"

extern UART_HandleTypeDef huart3;

int _write(int fd, char *pbuffer, int size)
{
    (void)fd;    /* 明确告知：此参数有意不用 */
    const uint32_t timeout = 1000;
    HAL_UART_Transmit(&huart3, (uint8_t*)pbuffer, size, timeout);
    return size;
}