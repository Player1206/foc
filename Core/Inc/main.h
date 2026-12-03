/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.h
  * @brief          : Header for main.c file.
  *                   This file contains the common defines of the application.
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */

/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef __MAIN_H
#define __MAIN_H

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "stm32g4xx_hal.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "bsp_uart3.h"
#include "bsp_tim1.h"
#include "bsp_tim2.h"
#include "bsp_key.h"
#include "Motor.h"
#include "PID.h"
#include "bsp_adc1.h"
#include "bsp_spi1.h"
#include "bsp_tim3.h"
#include "FOC_math.h"
#include "PID.h"
#include "FOC_math.h"
/* USER CODE END Includes */

/* Exported types ------------------------------------------------------------*/
/* USER CODE BEGIN ET */

/* USER CODE END ET */

/* Exported constants --------------------------------------------------------*/
/* USER CODE BEGIN EC */

/* USER CODE END EC */

/* Exported macro ------------------------------------------------------------*/
/* USER CODE BEGIN EM */

/* USER CODE END EM */

void HAL_TIM_MspPostInit(TIM_HandleTypeDef *htim);

/* Exported functions prototypes ---------------------------------------------*/
void Error_Handler(void);

/* USER CODE BEGIN EFP */

/* USER CODE END EFP */

/* Private defines -----------------------------------------------------------*/
#define VA_Pin GPIO_PIN_0
#define VA_GPIO_Port GPIOC
#define VB_Pin GPIO_PIN_1
#define VB_GPIO_Port GPIOC
#define VC_Pin GPIO_PIN_2
#define VC_GPIO_Port GPIOC
#define Motor_NTC_Pin GPIO_PIN_3
#define Motor_NTC_GPIO_Port GPIOC
#define IC_Pin GPIO_PIN_0
#define IC_GPIO_Port GPIOA
#define IB_Pin GPIO_PIN_1
#define IB_GPIO_Port GPIOA
#define IA_Pin GPIO_PIN_2
#define IA_GPIO_Port GPIOA
#define VBUS_Pin GPIO_PIN_5
#define VBUS_GPIO_Port GPIOC
#define DRV_NTC_Pin GPIO_PIN_2
#define DRV_NTC_GPIO_Port GPIOB
#define Key4_Pin GPIO_PIN_6
#define Key4_GPIO_Port GPIOC
#define Key3_Pin GPIO_PIN_7
#define Key3_GPIO_Port GPIOC
#define Key2_Pin GPIO_PIN_8
#define Key2_GPIO_Port GPIOC
#define Key1_Pin GPIO_PIN_9
#define Key1_GPIO_Port GPIOC
#define ENC_CSN_Pin GPIO_PIN_2
#define ENC_CSN_GPIO_Port GPIOD
#define ENC_SCK_Pin GPIO_PIN_3
#define ENC_SCK_GPIO_Port GPIOB
#define ENC_MISO_Pin GPIO_PIN_4
#define ENC_MISO_GPIO_Port GPIOB

/* USER CODE BEGIN Private defines */
#define Motor_Rs 5.9842254066f;  //相线电阻
#define Motor_Ld 0.00075569f;    //D轴电感
#define Motor_Lq 0.00088331f;    //Q轴电感
#define Motor_Flux 0.0080110757f; //电机磁链

#define Motor_B  0.00028043f;    //电机粘性阻尼
#define Motor_J  0.00028043f;    //电机磁链
/* USER CODE END Private defines */

#ifdef __cplusplus
}
#endif

#endif /* __MAIN_H */
