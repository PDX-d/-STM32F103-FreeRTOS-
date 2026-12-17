/*
 * key.h
 *
 *  Created on: Sep 28, 2026
 *      Author: steam
 */

#ifndef KEY_H_
#define KEY_H_

typedef struct
{
	GPIO_PinState pervious;
	GPIO_PinState current;
	GPIO_TypeDef *GPIO_Prot;
	uint16_t GPIO_Pin;
	uint32_t pressTick;
	uint8_t longPressTriggered;
	uint32_t longPressTime;
	uint32_t pressDuration;
	void(*ClickedCallback)(void);
	void (*LongPressCallback)(uint32_t repeat);

}KeyHandle_TypeDef;

void Key_Init(KeyHandle_TypeDef *KeyHandle);
void Key_Scan(KeyHandle_TypeDef *KeyHandle);


#endif /* KEY_H_ */
