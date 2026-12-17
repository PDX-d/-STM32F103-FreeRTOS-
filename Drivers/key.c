/*
 * key.c
 *
 *  Created on: Sep 28, 2026
 *      Author: steam
 */

#include "main.h"
#include "key.h"
#include "FreeRTOS.h"

static uint8_t Repeat =1;

void Key_Init(KeyHandle_TypeDef *KeyHandle)
{
	KeyHandle->pervious = GPIO_PIN_SET;
	KeyHandle-> current =  GPIO_PIN_SET;
	KeyHandle->pressTick = 0;
	KeyHandle->pressDuration = 500;
	KeyHandle->longPressTriggered = 0;
}

void Key_Scan(KeyHandle_TypeDef *KeyHandle)
{
	KeyHandle->current = HAL_GPIO_ReadPin(KeyHandle->GPIO_Prot, KeyHandle->GPIO_Pin);
	if(KeyHandle->current == GPIO_PIN_RESET && KeyHandle->pervious==GPIO_PIN_SET){
		//记录按下时间
		KeyHandle->pressTick = HAL_GetTick();
		// 清除长按标志
		KeyHandle->longPressTriggered = 0;
	}
	//检测长按
	if(KeyHandle->current == GPIO_PIN_RESET)
	{
		if(HAL_GetTick() - KeyHandle->pressTick>= KeyHandle->pressDuration){
			KeyHandle->longPressTriggered = 1;
			if(KeyHandle->LongPressCallback != NULL)
			{
				KeyHandle->LongPressCallback(Repeat);
				Repeat = 0;
			}
		}
	}
	//检测短按
	if(KeyHandle->current == GPIO_PIN_SET && KeyHandle->pervious==GPIO_PIN_RESET)
	{
		if(KeyHandle->longPressTriggered == 0){
			if(KeyHandle->ClickedCallback != NULL)
			{
				KeyHandle->ClickedCallback();
			}
		}
		Repeat = 1;
	}
	KeyHandle->pervious=KeyHandle->current;
}



