# stm32f103c8t6

## 基于标准库(有修改)的stm32f103c8t6开发板的外设驱动，包含以下模块：


| 存储类型 | 计算方式 | 占用大小 | 总容量 | 使用率 |
| :--- | :--- | :--- | :--- | :--- |
| **Flash (ROM)** | Code + RO-data | 22.12 KB | 64 KB | **34.56%** |
| **RAM** | RW-data + ZI-data | 3.05 KB | 20 KB | **15.25%** |


```c

#include "stm32f10x.h"                  //Device header
#include "systick_scheduler.h"          //Base    systick
#include "DWT_Delay.h"                  //Base    DWT
#include "math.h"
#include "string.h"
#include "stdlib.h" 

#include "PC13_LED.h"                   //Base    PC13
#include "Serial.h"                     //Base    hardware_Serial   USART   TTL
#include "Serial_2.h"                   //Base    hardware_Serial   USART   TTL
#include "Serial_3.h"                   //Base    hardware_Serial   USART   TTL

#include "jy60.h"                       //Base    Serial_3.h

#include "PWM.h"                        //Base    TIM2_CH1(PA0)_CH2(PA1)
#include "Motor.h"                      //Base    PWM.h     PWMA    (PA0)(PB4)(PB5)(PA1)(PA15)(PB3)
#include "PID_system.h"                 //base     
#include "LightSensor.h"


```












