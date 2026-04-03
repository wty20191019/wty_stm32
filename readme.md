# STM32F103C8T6 项目说明

基于 STM32 标准外设库（含少量本地修改）的 STM32F103C8T6 开发板驱动与功能模块集合。

## 当前编译资源占用（Target 1）

| 存储类型 | 计算方式 | 占用大小 | 总容量 | 使用率 |
| :--- | :--- | :--- | :--- | :--- |
| Flash (ROM) | Code + RO-data | 29.46 KB | 64 KB | 46.03% |
| RAM | RW-data + ZI-data | 4.48 KB | 20 KB | 22.40% |

> 数据来源：最近一次 Keil 构建输出（Code=26908, RO-data=3264, RW-data=516, ZI-data=4068）。

## 主要模块

- 基础支持：`stm32f10x.h`、`systick_scheduler.h`、`DWT_Delay.h`
- 串口通信：`Serial.h`、`Serial_2.h`、`Serial_3.h`
- 传感器：`jy60.h`、`LightSensor.h`
- 执行机构：`PWM.h`、`Motor.h`
- 控制算法：`PID_system.h`
- 其他：`PC13_LED.h`

## 补充文档

- All_data_t Flash 持久化使用说明：`AllData_Flash_使用说明.md`

## 典型包含关系（示例）

```c
#include "stm32f10x.h"         // Device header
#include "systick_scheduler.h" // Base: SysTick
#include "DWT_Delay.h"         // Base: DWT delay

#include "PC13_LED.h"
#include "Serial.h"
#include "Serial_2.h"
#include "Serial_3.h"

#include "jy60.h"

#include "PWM.h"
#include "Motor.h"
#include "PID_system.h"
#include "LightSensor.h"
```






















