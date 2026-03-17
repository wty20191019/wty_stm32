// jy60.c
#include "jy60.h"
#include "Serial_3.h"

// 模块全局变量
static JY60_Data_t jy60_data = {0};
static JY60_RawData_t jy60_raw = {0};
static uint8_t jy60_rx_buffer[11] = {0};
static uint8_t jy60_rx_index = 0;
static uint8_t jy60_rx_state = 0;
static uint8_t jy60_data_ready = 0;
static uint8_t jy60_data_type_flags = 0; // 数据更新标志位

// 内部函数声明
static void JY60_ParsePacket(uint8_t *buffer);
static uint8_t JY60_CheckSum(uint8_t *buffer, uint8_t len);

// 接收并处理JY60数据（需要在主循环或中断中调用）
void JY60_ReceiveData(void)
{
    static uint8_t rx_byte;
    
    if (Serial3_Available() > 0)
    {
        rx_byte = Serial3_ReceiveByte();
        
        switch (jy60_rx_state)
        {
            case 0: // 等待包头0x55
                if (rx_byte == 0x55)
                {
                    jy60_rx_buffer[0] = rx_byte;
                    jy60_rx_index = 1;
                    jy60_rx_state = 1;
                }
                break;
                
            case 1: // 接收完整数据包
                jy60_rx_buffer[jy60_rx_index] = rx_byte;
                jy60_rx_index++;
                
                if (jy60_rx_index >= 11) // 接收到完整数据包
                {
                    // 计算并校验
                    if (JY60_CheckSum(jy60_rx_buffer, 11) == jy60_rx_buffer[10])
                    {
                        JY60_ParsePacket(jy60_rx_buffer);
                    }
                    
                    // 重置接收状态
                    jy60_rx_index = 0;
                    jy60_rx_state = 0;
                }
                break;
        }
    }
}

// 解析数据包
static void JY60_ParsePacket(uint8_t *buffer)
{
    uint8_t data_type = buffer[1];
    
    switch (data_type)
    {
        case 0x51: // 加速度数据
            // 解析X轴加速度
            jy60_raw.Acc_S[0] = (int16_t)((buffer[3] << 8) | buffer[2]);
            jy60_raw.Acc_S[1] = (int16_t)((buffer[5] << 8) | buffer[4]);
            jy60_raw.Acc_S[2] = (int16_t)((buffer[7] << 8) | buffer[6]);
            
            // 转换为实际值 (±16g量程)
            jy60_data.Acc[0] = (float)jy60_raw.Acc_S[0] / 32768.0f * 16.0f;
            jy60_data.Acc[1] = (float)jy60_raw.Acc_S[1] / 32768.0f * 16.0f;
            jy60_data.Acc[2] = (float)jy60_raw.Acc_S[2] / 32768.0f * 16.0f;
            
            // 解析温度数据
            jy60_raw.Temperature_S = (int16_t)((buffer[9] << 8) | buffer[8]);
            jy60_data.Temperature = (float)jy60_raw.Temperature_S / 32768.0f * 96.38f + 36.53f;
            
            jy60_data_type_flags |= DATA_TYPE_ACC;
            break;
            
        case 0x52: // 角速度数据
            // 解析X轴角速度
            jy60_raw.Gyro_S[0] = (int16_t)((buffer[3] << 8) | buffer[2]);
            jy60_raw.Gyro_S[1] = (int16_t)((buffer[5] << 8) | buffer[4]);
            jy60_raw.Gyro_S[2] = (int16_t)((buffer[7] << 8) | buffer[6]);
            
            // 转换为实际值 (±2000°/s量程)
            jy60_data.Gyro[0] = (float)jy60_raw.Gyro_S[0] / 32768.0f * 2000.0f;
            jy60_data.Gyro[1] = (float)jy60_raw.Gyro_S[1] / 32768.0f * 2000.0f;
            jy60_data.Gyro[2] = (float)jy60_raw.Gyro_S[2] / 32768.0f * 2000.0f;
            
            // 解析电压数据
            jy60_raw.Voltage_S = (uint16_t)((buffer[9] << 8) | buffer[8]);
            jy60_data.Voltage = (float)jy60_raw.Voltage_S / 100.0f;
            
            jy60_data_type_flags |= DATA_TYPE_GYRO;
            break;
            
        case 0x53: // 角度数据
            // 解析角度
            jy60_raw.Angle_S[0] = (int16_t)((buffer[3] << 8) | buffer[2]); // Roll
            jy60_raw.Angle_S[1] = (int16_t)((buffer[5] << 8) | buffer[4]); // Pitch
            jy60_raw.Angle_S[2] = (int16_t)((buffer[7] << 8) | buffer[6]); // Yaw
            
            // 转换为实际值 (±180°量程)
            jy60_data.Angle[0] = (float)jy60_raw.Angle_S[0] / 32768.0f * 180.0f;
            jy60_data.Angle[1] = (float)jy60_raw.Angle_S[1] / 32768.0f * 180.0f;
            jy60_data.Angle[2] = (float)jy60_raw.Angle_S[2] / 32768.0f * 180.0f;
            
            // 解析版本号
            jy60_raw.Version_S = (uint16_t)((buffer[9] << 8) | buffer[8]);
            jy60_data.Version = jy60_raw.Version_S;
            
            jy60_data_type_flags |= DATA_TYPE_ANGLE;
            jy60_data_ready = 1; // 一组完整数据更新完成
            break;
    }
}

// 计算校验和
static uint8_t JY60_CheckSum(uint8_t *buffer, uint8_t len)
{
    uint8_t checksum = 0;
    for (uint8_t i = 0; i < len - 1; i++)
    {
        checksum += buffer[i];
    }
    return checksum;
}

// 检查是否有新数据可用
uint8_t JY60_DataReady(void)
{
    if (jy60_data_ready)
    {
        jy60_data_ready = 0;
        jy60_data_type_flags = 0;
        return 1;
    }
    return 0;
}

// 检查指定类型数据是否更新
uint8_t JY60_IsDataUpdated(uint8_t data_type)
{
    return (jy60_data_type_flags & data_type) ? 1 : 0;
}

// 获取处理后的数据
void JY60_GetData(JY60_Data_t *data)
{
    if (data != NULL)
    {
        *data = jy60_data;
    }
}

// 获取原始数据
void JY60_GetRawData(JY60_RawData_t *raw_data)
{
    if (raw_data != NULL)
    {
        *raw_data = jy60_raw;
    }
}

// 发送命令到JY60模块
void JY60_SendCommand(uint8_t cmd1, uint8_t cmd2, uint8_t cmd3)
{
    Serial3_SendByte(cmd1);
    Serial3_SendByte(cmd2);
    Serial3_SendByte(cmd3);
    // 可选：添加延时确保命令被处理
    // delay_ms(10);
}

// 设置回传速率
void JY60_SetOutputRate(uint8_t rate)
{
    JY60_SendCommand(0xFF, 0xAA, rate);
}

// 设置加速度计量程
void JY60_SetAccRange(uint8_t range)
{
    JY60_SendCommand(0xFF, 0xAA, range);
}

// 设置陀螺仪量程
void JY60_SetGyroRange(uint8_t range)
{
    JY60_SendCommand(0xFF, 0xAA, range);
}

// 设置模块安装方位
void JY60_SetInstallDirection(uint8_t direction)
{
    JY60_SendCommand(0xFF, 0xAA, direction);
}

// 设置回传的数据内容
void JY60_SetReturnContent(uint8_t content)
{
    JY60_SendCommand(0xFF, 0xAA, content);
}

// 设置带宽
void JY60_SetBandwidth(uint8_t bandwidth)
{
    JY60_SendCommand(0xFF, 0xAA, bandwidth);
}

// 设置通信模式
void JY60_SetCommunicationMode(uint8_t mode)
{
    JY60_SendCommand(0xFF, 0xAA, mode);
}

// 设置波特率
void JY60_SetBaudRate(uint8_t baud_rate)
{
    JY60_SendCommand(0xFF, 0xAA, baud_rate);
}

// 设置安装方式
void JY60_SetMountOrientation(uint8_t orientation)
{
    JY60_SendCommand(0xFF, 0xAA, orientation);
}

// 默认初始化JY60模块
void JY60_Init(void)
{
    // 初始化数据结构
    memset(&jy60_data, 0, sizeof(JY60_Data_t));
    memset(&jy60_raw, 0, sizeof(JY60_RawData_t));
    memset(jy60_rx_buffer, 0, sizeof(jy60_rx_buffer));
    
    jy60_rx_index = 0;
    jy60_rx_state = 0;
    jy60_data_ready = 0;
    jy60_data_type_flags = 0;
    
    // 设置通信模式
    JY60_SetCommunicationMode(JY60_DEFAULT_COM_MODE);
    
    // 设置波特率
    JY60_SetBaudRate(JY60_DEFAULT_BAUD_RATE);
    
    // 设置输出速率
    JY60_SetOutputRate(JY60_DEFAULT_OUTPUT_RATE);
    
    // 设置量程
    JY60_SetAccRange(JY60_DEFAULT_ACC_RANGE);
    JY60_SetGyroRange(JY60_DEFAULT_GYRO_RANGE);
    
    // 设置安装方向
    JY60_SetInstallDirection(JY60_DEFAULT_INSTALL_DIR);
    
    // 设置回传内容
    JY60_SetReturnContent(JY60_DEFAULT_RETURN_CONTENT);
    
    // 设置带宽
    JY60_SetBandwidth(JY60_DEFAULT_BANDWIDTH);
    
    // 设置安装方式
    JY60_SetMountOrientation(JY60_DEFAULT_MOUNT_ORIENTATION);
    
    // 保存设置
    JY60_SaveSettings();
}

// 带配置的初始化JY60模块
void JY60_InitWithConfig(
    uint8_t output_rate,    uint8_t acc_range, 
    uint8_t gyro_range,     uint8_t install_dir,
    uint8_t return_content, uint8_t bandwidth,
    uint8_t mount_orientation, uint8_t com_mode,
    uint8_t baud_rate
)
{
    // 初始化数据结构
    memset(&jy60_data, 0, sizeof(JY60_Data_t));
    memset(&jy60_raw, 0, sizeof(JY60_RawData_t));
    memset(jy60_rx_buffer, 0, sizeof(jy60_rx_buffer));
    
    jy60_rx_index = 0;
    jy60_rx_state = 0;
    jy60_data_ready = 0;
    jy60_data_type_flags = 0;
    
    // 设置通信模式
    JY60_SetCommunicationMode(com_mode);
    
    // 设置波特率
    JY60_SetBaudRate(baud_rate);
    
    // 设置输出速率
    JY60_SetOutputRate(output_rate);
    
    // 设置量程
    JY60_SetAccRange(acc_range);
    JY60_SetGyroRange(gyro_range);
    
    // 设置安装方向
    JY60_SetInstallDirection(install_dir);
    
    // 设置回传内容
    JY60_SetReturnContent(return_content);
    
    // 设置带宽
    JY60_SetBandwidth(bandwidth);
    
    // 设置安装方式
    JY60_SetMountOrientation(mount_orientation);
    
    // 保存设置
    JY60_SaveSettings();
}

// 保存当前所有设置到模块的永久存储器
void JY60_SaveSettings(void)
{
    JY60_SendCommand(0xFF, 0xAA, JY60_CMD_SAVE_SETTING);
    // 此命令至关重要，否则配置在断电后会丢失
}

// 模块软复位
void JY60_ResetModule(void)
{
    JY60_SendCommand(0xFF, 0xAA, JY60_CMD_RESET_MODULE);
}

// Z轴角度归零
void JY60_ZeroZAxis(void)
{
    JY60_SendCommand(0xFF, 0xAA, JY60_CMD_ZERO_Z_AXIS);
}

// 休眠与解休眠
void JY60_ToggleSleep(void)
{
    JY60_SendCommand(0xFF, 0xAA, JY60_CMD_SLEEP_WAKE);
}

// 开始加速度计校准
void JY60_StartAccCalibration(void)
{
    JY60_SendCommand(0xFF, 0xAA, JY60_CMD_CALI_ACC_START);
}

// 结束加速度计校准
void JY60_EndAccCalibration(void)
{
    JY60_SendCommand(0xFF, 0xAA, JY60_CMD_CALI_ACC_END);
    JY60_SaveSettings();
}

// 执行完整的加速度计六面校准
void JY60_ExecuteFullAccCalibration(void)
{
    // 1. 发送开始校准命令
    JY60_StartAccCalibration();
    
    // 2. 用户需要将模块六个面依次朝下静止放置
    // 每个面建议静止2-3秒
    // 这里可以添加延时或由用户控制
    
    // 3. 发送结束校准命令
    JY60_EndAccCalibration();
}

