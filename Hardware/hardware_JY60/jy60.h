// jy60.h
#ifndef __JY60_H
#define __JY60_H

#include <stdint.h>
#include <string.h>

#ifdef __cplusplus
extern "C" {
#endif

// 数据更新类型标志
#define DATA_TYPE_ACC    0x01
#define DATA_TYPE_GYRO   0x02
#define DATA_TYPE_ANGLE  0x04
#define DATA_TYPE_ALL    (DATA_TYPE_ACC | DATA_TYPE_GYRO | DATA_TYPE_ANGLE)

// JY60数据结构定义
typedef struct {
    float Acc[3];           // 加速度 (g) - X,Y,Z
    float Gyro[3];          // 角速度 (°/s) - X,Y,Z  
    float Angle[3];         // 角度 (°) - Roll,Pitch,Yaw
    float Temperature;      // 温度 (°C)
    float Voltage;          // 电压 (V)
    uint16_t Version;       // 版本号
} JY60_Data_t;

// 原始数据存储结构
typedef struct {
    int16_t Acc_S[3];       // 加速度原始数据
    int16_t Gyro_S[3];      // 角速度原始数据
    int16_t Angle_S[3];     // 角度原始数据
    int16_t Temperature_S;  // 温度原始数据
    uint16_t Voltage_S;     // 电压原始数据
    uint16_t Version_S;     // 版本号原始数据
} JY60_RawData_t;

// 常用命令定义
#define JY60_CMD_SAVE_SETTING        0x00    // 保存设置
#define JY60_CMD_ZERO_Z_AXIS         0x52    // Z轴方向角归零
#define JY60_CMD_SLEEP_WAKE          0x60    // 休眠与唤醒切换
#define JY60_CMD_CALI_ACC_START      0x67    // 开始加速度计校准
#define JY60_CMD_CALI_ACC_END        0x00    // 结束加速度计校准
#define JY60_CMD_RESET_MODULE        0x69    // 模块软复位

// 通信模式
#define JY60_COM_MODE_UART   0x61    // 串口模式
#define JY60_COM_MODE_I2C    0x62    // I2C模式

// 波特率设置
#define JY60_BAUD_115200     0x63    // 115200, 100Hz
#define JY60_BAUD_9600       0x64    // 9600, 20Hz

// 数据输出速率控制
#define JY60_OUTPUT_RATE_0_1HZ   0x01    // 0.1Hz
#define JY60_OUTPUT_RATE_0_5HZ   0x02    // 0.5Hz
#define JY60_OUTPUT_RATE_1HZ     0x03    // 1Hz
#define JY60_OUTPUT_RATE_2HZ     0x04    // 2Hz
#define JY60_OUTPUT_RATE_5HZ     0x05    // 5Hz
#define JY60_OUTPUT_RATE_10HZ    0x06    // 10Hz
#define JY60_OUTPUT_RATE_20HZ    0x07    // 20Hz
#define JY60_OUTPUT_RATE_50HZ    0x08    // 50Hz
#define JY60_OUTPUT_RATE_100HZ   0x09    // 100Hz
#define JY60_OUTPUT_RATE_200HZ   0x0A    // 200Hz

// 量程选择命令
#define JY60_ACC_RANGE_2G    0x11    // ±2g
#define JY60_ACC_RANGE_4G    0x12    // ±4g
#define JY60_ACC_RANGE_8G    0x13    // ±8g
#define JY60_ACC_RANGE_16G   0x14    // ±16g (默认)

#define JY60_GYRO_RANGE_250DPS   0x21    // ±250°/s
#define JY60_GYRO_RANGE_500DPS   0x22    // ±500°/s
#define JY60_GYRO_RANGE_1000DPS  0x23    // ±1000°/s
#define JY60_GYRO_RANGE_2000DPS  0x24    // ±2000°/s (默认)

// 安装方向
#define JY60_INSTALL_X_UP     0x50    // X轴向上 (默认)
#define JY60_INSTALL_X_DOWN   0x51    // X轴向下
#define JY60_INSTALL_Y_UP     0x52    // Y轴向上
#define JY60_INSTALL_Y_DOWN   0x53    // Y轴向下
#define JY60_INSTALL_Z_UP     0x54    // Z轴向上
#define JY60_INSTALL_Z_DOWN   0x55    // Z轴向下

// 回传内容控制
#define JY60_RETURN_ACC_ONLY      0x60    // 仅回传加速度
#define JY60_RETURN_GYRO_ONLY     0x61    // 仅回传角速度
#define JY60_RETURN_ANGLE_ONLY    0x62    // 仅回传角度
#define JY60_RETURN_ALL_DATA      0x63    // 回传所有数据 (默认)

// 带宽设置
#define JY60_BANDWIDTH_256HZ  0x81    // 256Hz
#define JY60_BANDWIDTH_188HZ  0x82    // 188Hz
#define JY60_BANDWIDTH_98HZ   0x83    // 98Hz
#define JY60_BANDWIDTH_42HZ   0x84    // 42Hz
#define JY60_BANDWIDTH_20HZ   0x85    // 20Hz
#define JY60_BANDWIDTH_10HZ   0x86    // 10Hz
#define JY60_BANDWIDTH_5HZ    0x87    // 5Hz

// 安装方式
#define JY60_MOUNT_HORIZONTAL 0x65    // 水平安装
#define JY60_MOUNT_VERTICAL   0x66    // 垂直安装

// 默认配置
#define JY60_DEFAULT_OUTPUT_RATE     JY60_OUTPUT_RATE_50HZ
#define JY60_DEFAULT_ACC_RANGE       JY60_ACC_RANGE_16G
#define JY60_DEFAULT_GYRO_RANGE      JY60_GYRO_RANGE_2000DPS
#define JY60_DEFAULT_INSTALL_DIR     JY60_INSTALL_X_UP
#define JY60_DEFAULT_RETURN_CONTENT  JY60_RETURN_ALL_DATA
#define JY60_DEFAULT_BANDWIDTH       JY60_BANDWIDTH_20HZ
#define JY60_DEFAULT_MOUNT_ORIENTATION JY60_MOUNT_HORIZONTAL
#define JY60_DEFAULT_COM_MODE        JY60_COM_MODE_UART
#define JY60_DEFAULT_BAUD_RATE       JY60_BAUD_115200

// 函数声明
void JY60_Init(void);
void JY60_InitWithConfig(
    uint8_t output_rate,    uint8_t acc_range, 
    uint8_t gyro_range,     uint8_t install_dir,
    uint8_t return_content, uint8_t bandwidth,
    uint8_t mount_orientation, uint8_t com_mode,
    uint8_t baud_rate
);
void JY60_ReceiveData(void);
uint8_t JY60_DataReady(void);
uint8_t JY60_IsDataUpdated(uint8_t data_type);
void JY60_GetData(JY60_Data_t *data);
void JY60_GetRawData(JY60_RawData_t *raw_data);

// 控制函数
void JY60_SendCommand(uint8_t cmd1, uint8_t cmd2, uint8_t cmd3);
void JY60_SetOutputRate(uint8_t rate);
void JY60_SetAccRange(uint8_t range);
void JY60_SetGyroRange(uint8_t range);
void JY60_SetInstallDirection(uint8_t direction);
void JY60_SetReturnContent(uint8_t content);
void JY60_SetBandwidth(uint8_t bandwidth);
void JY60_SetCommunicationMode(uint8_t mode);
void JY60_SetBaudRate(uint8_t baud_rate);
void JY60_SetMountOrientation(uint8_t orientation);
void JY60_SaveSettings(void);
void JY60_ResetModule(void);
void JY60_ZeroZAxis(void);
void JY60_ToggleSleep(void);
void JY60_StartAccCalibration(void);
void JY60_EndAccCalibration(void);
void JY60_ExecuteFullAccCalibration(void);

#ifdef __cplusplus
}
#endif

#endif // __JY60_H

