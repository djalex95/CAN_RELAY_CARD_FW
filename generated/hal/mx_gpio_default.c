/**
  ******************************************************************************
  * @file           : mx_gpio_default.c
  * @brief          : gpio_default Peripheral initialization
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

/* Includes ------------------------------------------------------------------*/
#include "mx_gpio_default.h"

/* Exported types ------------------------------------------------------------*/
/* Exported constants --------------------------------------------------------*/
/* Private define ------------------------------------------------------------*/
/* Private functions ---------------------------------------------------------*/
/* Exported variables by reference -------------------------------------------*/

/******************************************************************************/
/* Exported functions for GPIO in HAL layer                                   */
/******************************************************************************/
system_status_t mx_gpio_default_init(void)
{
  hal_gpio_config_t  gpio_config;

  HAL_RCC_GPIOA_EnableClock();

  HAL_RCC_GPIOB_EnableClock();

  /*
    GPIO pin labels :
    PA6   ---------> LED_ERR
    PA7   ---------> LED_HB
    PA8   ---------> BTN1
    PA9   ---------> BTN2
    PA10  ---------> CAN_STB
    */
  /* Rev 0.21: active-high coils, transceiver initially in standby. */
  gpio_config.mode = HAL_GPIO_MODE_OUTPUT;
  gpio_config.output_type = HAL_GPIO_OUTPUT_PUSHPULL;
  gpio_config.speed = HAL_GPIO_SPEED_FREQ_LOW;
  gpio_config.pull = HAL_GPIO_PULL_NO;
  gpio_config.init_state = HAL_GPIO_PIN_RESET;
  if (HAL_GPIO_Init(HAL_GPIOB, 0xF000u, &gpio_config) != HAL_OK ||
      HAL_GPIO_Init(HAL_GPIOA, LED_ERR_PIN | LED_HB_PIN, &gpio_config) != HAL_OK)
    return SYSTEM_PERIPHERAL_ERROR;
  gpio_config.init_state = HAL_GPIO_PIN_SET;
  if (HAL_GPIO_Init(HAL_GPIOA, CAN_STB_PIN, &gpio_config) != HAL_OK)
    return SYSTEM_PERIPHERAL_ERROR;

  gpio_config.mode            = HAL_GPIO_MODE_INPUT;
  gpio_config.pull            = HAL_GPIO_PULL_NO;
  if (HAL_GPIO_Init(HAL_GPIOA, BTN1_PIN | BTN2_PIN, &gpio_config) != HAL_OK)
  {
    return SYSTEM_PERIPHERAL_ERROR;
  }

  /*
    GPIO pin labels :
    PB2   ---------> BTN3
    PB10  ---------> BTN4
    */
  /* Configure PB2, PB10 GPIO pins in input mode */
  gpio_config.mode            = HAL_GPIO_MODE_INPUT;
  gpio_config.pull            = HAL_GPIO_PULL_NO;
  if (HAL_GPIO_Init(HAL_GPIOB, BTN3_PIN | BTN4_PIN, &gpio_config) != HAL_OK)
  {
    return SYSTEM_PERIPHERAL_ERROR;
  }

  return SYSTEM_OK;
}

system_status_t mx_gpio_default_deinit(void)
{
  /* De-initialize pins of GPIOA port */
  HAL_GPIO_DeInit(HAL_GPIOA, LED_ERR_PIN | LED_HB_PIN | BTN1_PIN | BTN2_PIN | CAN_STB_PIN);

  /* De-initialize pins of GPIOB port */
  HAL_GPIO_DeInit(HAL_GPIOB, 0xF000u | BTN3_PIN | BTN4_PIN);

  return SYSTEM_OK;
}
