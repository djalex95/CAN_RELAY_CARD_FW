/**
  ******************************************************************************
  * @file           : mx_gpio_default.h
  * @brief          : Header for mx_gpio_default.c file.
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the mx_stm32c5xx_hal_drivers_license.md file
  * in the same directory as the generated code.
  * If no mx_stm32c5xx_hal_drivers_license.md file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */

/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef MX_GPIO_DEFAULT_H
#define MX_GPIO_DEFAULT_H

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

/* Includes ------------------------------------------------------------------*/
#include "stm32_hal.h"
#include "mx_def.h"

/* Exported types ------------------------------------------------------------*/
/* Exported constants --------------------------------------------------------*/
/******************************************************************************/
/* Exported defines for gpio_default in HAL layer                             */
/******************************************************************************/

/* GPIO pin aliases for PA6 */
#define LED_ERR_PORT                                    HAL_GPIOA
#define LED_ERR_PIN                                     HAL_GPIO_PIN_6

/* GPIO pin aliases for PA7 */
#define LED_HB_PORT                                     HAL_GPIOA
#define LED_HB_PIN                                      HAL_GPIO_PIN_7

/* GPIO pin aliases for PA8 */
#define BTN1_PORT                                       HAL_GPIOA
#define BTN1_PIN                                        HAL_GPIO_PIN_8

/* GPIO pin aliases for PA9 */
#define BTN2_PORT                                       HAL_GPIOA
#define BTN2_PIN                                        HAL_GPIO_PIN_9

/* GPIO pin aliases for PA10 */
#define CAN_STB_PORT                                    HAL_GPIOA
#define CAN_STB_PIN                                     HAL_GPIO_PIN_10

/* GPIO pin aliases for PB2 */
#define BTN3_PORT                                       HAL_GPIOB
#define BTN3_PIN                                        HAL_GPIO_PIN_2

/* GPIO pin aliases for PB10 */
#define BTN4_PORT                                       HAL_GPIOB
#define BTN4_PIN                                        HAL_GPIO_PIN_10

/* Exported macros -----------------------------------------------------------*/
/* Exported variables --------------------------------------------------------*/
/* Exported functions ------------------------------------------------------- */
/******************************************************************************/
/* Exported functions for gpio_default in HAL layer                           */
/******************************************************************************/
/**
  * @brief mx_gpio_default init function
  * This function configures the hardware resources used in this example
  * @retval 0  GPIO group correctly initialized
  * @retval -1 Issue detected during GPIO group initialization
  */
system_status_t mx_gpio_default_init(void);

/**
  * @brief  De-initialize gpio_default instance.
  */
system_status_t mx_gpio_default_deinit(void);

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* MX_GPIO_DEFAULT_H */
