#ifndef __MOTOR_H
#define __MOTOR_H

//===============================
/*
PWMA    (PA0 )      ch1
AN1     (PB8 )
AN2     (PB9 )

PWMB    (PA1 )      ch2
BN1     (PA14)
BN2     (PB15)



*/
//=================


void Motor_Init(void);
void Motor_Set_TIM2_ch1_PWMA(int16_t ch1);
void Motor_Set_TIM2_ch2_PWMB(int16_t ch2);

#endif
