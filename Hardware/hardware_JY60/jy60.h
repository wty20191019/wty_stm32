#ifndef __JY60_H
#define __JY60_H

#include <stdint.h>
#include <stddef.h> 

// JY60数据结构定义
typedef struct {
    float Acc[3];      // 加速度 (g) - X,Y,Z
    float Gyro[3];     // 角速度 (°/s) - X,Y,Z  
    float Angle[3];    // 角度 (°) - Roll,Pitch,Yaw
} JY60_Data_t;

// 原始数据存储结构
typedef struct {
    int16_t Acc_S[3];     // 加速度原始数据
    int16_t Gyro_S[3];    // 角速度原始数据
    int16_t Angle_S[3];   // 角度原始数据
} JY60_RawData_t;

// 函数声明
void JY60_Init(void);
void JY60_ReceiveData(void);
uint8_t JY60_DataReady(void);
void JY60_GetData(JY60_Data_t *data);
void JY60_SendCommand(uint8_t cmd1, uint8_t cmd2, uint8_t cmd3);


// 常用命令定义
#define JY60_CMD_SAVE_SETTING        0x00    // 保存设置 (断电保存)
#define JY60_CMD_ZERO_Z_AXIS         0x52    // Z轴方向角（航向角Yaw）归零
#define JY60_CMD_SLEEP_WAKE          0x60    // 休眠与唤醒切换
#define JY60_CMD_CALI_ACC_START      0x67    // 开始加速度计校准
#define JY60_CMD_CALI_ACC_END        0x00    // 结束加速度计校准（后跟0x00）
#define JY60_CMD_RESET_MODULE        0x69    // 模块软复位

// 数据输出速率控制
#define JY60_CMD_OUTPUT_RATE_0_1HZ   0x01    // 输出速率 0.1Hz
#define JY60_CMD_OUTPUT_RATE_0_5HZ   0x02    // 输出速率 0.5Hz
#define JY60_CMD_OUTPUT_RATE_1HZ     0x03    // 输出速率 1Hz
#define JY60_CMD_OUTPUT_RATE_2HZ     0x04    // 输出速率 2Hz
#define JY60_CMD_OUTPUT_RATE_5HZ     0x05    // 输出速率 5Hz
#define JY60_CMD_OUTPUT_RATE_10HZ    0x06    // 输出速率 10Hz
#define JY60_CMD_OUTPUT_RATE_20HZ    0x07    // 输出速率 20Hz
#define JY60_CMD_OUTPUT_RATE_50HZ    0x08    // 输出速率 50Hz
#define JY60_CMD_OUTPUT_RATE_100HZ   0x09    // 输出速率 100Hz
#define JY60_CMD_OUTPUT_RATE_200HZ   0x0A    // 输出速率 200Hz

// 量程选择命令
#define JY60_CMD_RANGE_ACC_2G        0x11    // 加速度量程 ±2g
#define JY60_CMD_RANGE_ACC_4G        0x12    // 加速度量程 ±4g
#define JY60_CMD_RANGE_ACC_8G        0x13    // 加速度量程 ±8g
#define JY60_CMD_RANGE_ACC_16G       0x14    // 加速度量程 ±16g (默认)
#define JY60_CMD_RANGE_GYRO_250DPS   0x21    // 陀螺仪量程 ±250°/s
#define JY60_CMD_RANGE_GYRO_500DPS   0x22    // 陀螺仪量程 ±500°/s
#define JY60_CMD_RANGE_GYRO_1000DPS  0x23    // 陀螺仪量程 ±1000°/s
#define JY60_CMD_RANGE_GYRO_2000DPS  0x24    // 陀螺仪量程 ±2000°/s (默认)

// 方位安装方向命令 (用于纠正模块安装方向)
#define JY60_CMD_INSTALL_DIR_XUP     0x50    // X轴向上 (默认)
#define JY60_CMD_INSTALL_DIR_XDOWN   0x51    // X轴向下
#define JY60_CMD_INSTALL_DIR_YUP     0x52    // Y轴向上
#define JY60_CMD_INSTALL_DIR_YDOWN   0x53    // Y轴向下
#define JY60_CMD_INSTALL_DIR_ZUP     0x54    // Z轴向上
#define JY60_CMD_INSTALL_DIR_ZDOWN   0x55    // Z轴向下

// 回传内容控制 (设置回传哪些数据帧)
#define JY60_CMD_RETURN_ACC_ONLY     0x60    // 仅回传加速度 (0x51帧)
#define JY60_CMD_RETURN_GYRO_ONLY    0x61    // 仅回传角速度 (0x52帧)
#define JY60_CMD_RETURN_ANGLE_ONLY   0x62    // 仅回传角度 (0x53帧)
#define JY60_CMD_RETURN_ALL_DATA     0x63    // 回传所有数据 (0x51,0x52,0x53帧，默认)

#endif

