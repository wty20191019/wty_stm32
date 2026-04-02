#ifndef __KEY_H
#define __KEY_H

#include "stm32f10x.h"                  // Device header

void Key_Init(void);
void ReadInputDataBit_GPIOB_Pin_12(void);
void ReadInputDataBit_GPIOB_Pin_13(void);
void Read_Key(void);

extern uint8_t Key12_state;
extern uint8_t Key13_state;

#endif









