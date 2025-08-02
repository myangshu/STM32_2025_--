#ifndef __9851_H
#define __9851_H	 
#include "stm32f4xx_hal.h"
#include "stm32f4xx_hal_gpio.h"




#define _M					*1000000
#define	_K					*1000
#define Multiplier_DISABLE	RESET
#define Multiplier_ENABLE	SET
#define	Power_Down			RESET
#define Power_On			SET

#define REST_0		(HAL_GPIO_WritePin(GPIOI,GPIO_PIN_5,GPIO_PIN_RESET))
#define REST_1		(HAL_GPIO_WritePin(GPIOI,GPIO_PIN_5,GPIO_PIN_SET))

#define FQ_UP_0		(HAL_GPIO_WritePin(GPIOC,GPIO_PIN_6,GPIO_PIN_RESET))
#define FQ_UP_1		(HAL_GPIO_WritePin(GPIOC,GPIO_PIN_6,GPIO_PIN_SET))

#define W_CLK_0		(HAL_GPIO_WritePin(GPIOH,GPIO_PIN_13,GPIO_PIN_RESET))
#define W_CLK_1		(HAL_GPIO_WritePin(GPIOH,GPIO_PIN_13,GPIO_PIN_SET))

#define Data_0		(HAL_GPIO_WritePin(GPIOI,GPIO_PIN_7,GPIO_PIN_RESET))
#define Data_1		(HAL_GPIO_WritePin(GPIOI,GPIO_PIN_7,GPIO_PIN_SET))

void Write(uint32_t Freq,FlagStatus Power_Flag,uint8_t Cmd);

#endif

