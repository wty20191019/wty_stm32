#include "jy60.h"
#include "Serial_3.h"

// 模块全局变量
static JY60_Data_t jy60_data;
static JY60_RawData_t jy60_raw;
static uint8_t jy60_rx_buffer[11];
static uint8_t jy60_rx_index = 0;
static uint8_t jy60_rx_state = 0;
static uint8_t jy60_data_ready = 0;



// 接收并处理JY60数据（需要在主循环或中断中调用）
void JY60_ReceiveData(void)
{
    uint8_t rx_byte;
    
    // 尝试接收一个字节
    rx_byte = Serial3_ReceiveByte();
    
    switch (jy60_rx_state) {
        case 0: // 等待包头0x55
            if (rx_byte == 0x55)
            {
                jy60_rx_buffer[0] = rx_byte;
                jy60_rx_index = 1;
                jy60_rx_state = 1;
            }
            break;
            
        case 1: // 接收数据帧类型和后续数据
            jy60_rx_buffer[jy60_rx_index] = rx_byte;
            jy60_rx_index++;
            
            // 检查是否接收到完整数据包（11字节）
            if (jy60_rx_index >= 11)
            {
                // 计算校验和
                uint8_t checksum = 0;
                for (int i = 0; i < 10; i++)
                {
                    checksum += jy60_rx_buffer[i];
                }
                
                // 验证校验和
                if (checksum == jy60_rx_buffer[10])
                {
                    // 根据数据帧类型处理数据
                    switch (jy60_rx_buffer[1])
                    {
                        case 0x51: // 加速度数据
                            // 解析加速度原始数据（低字节在前）
                            for (int i = 0; i < 3; i++)
                            {
                                jy60_raw.Acc_S[i] = (int16_t)((jy60_rx_buffer[2*i+3] << 8) | jy60_rx_buffer[2*i+2]);
                                // 转换为实际值：±16g量程
                                jy60_data.Acc[i] = (float)jy60_raw.Acc_S[i] / 32768.0f * 16.0f;
                            }
                            break;
                            
                        case 0x52: // 角速度数据
                            // 解析角速度原始数据
                            for (int i = 0; i < 3; i++)
                            {
                                jy60_raw.Gyro_S[i] = (int16_t)((jy60_rx_buffer[2*i+3] << 8) | jy60_rx_buffer[2*i+2]);
                                // 转换为实际值：±2000°/s量程
                                jy60_data.Gyro[i] = (float)jy60_raw.Gyro_S[i] / 32768.0f * 2000.0f;
                            }
                            break;
                            
                        case 0x53: // 角度数据
                            // 解析角度原始数据
                            for (int i = 0; i < 3; i++)
                            {
                                jy60_raw.Angle_S[i] = (int16_t)((jy60_rx_buffer[2*i+3] << 8) | jy60_rx_buffer[2*i+2]);
                                // 转换为实际值：±180°量程
                                jy60_data.Angle[i] = (float)jy60_raw.Angle_S[i] / 32768.0f * 180.0f;
                            }
                            jy60_data_ready = 1; // 角度数据更新完成
                            break;
                    }
                }
                
                // 重置接收状态
                jy60_rx_index = 0;
                jy60_rx_state = 0;
            }
            break;
    }
}

// 检查是否有新数据可用
uint8_t JY60_DataReady(void)
{
    if (jy60_data_ready) {
        jy60_data_ready = 0;
        return 1;
    }
    return 0;
}

// 获取处理后的数据
void JY60_GetData(JY60_Data_t *data)
{
    if (data != NULL)
    {
        for (int i = 0; i < 3; i++)
        {
            data->Acc[i] = jy60_data.Acc[i];
            data->Gyro[i] = jy60_data.Gyro[i];
            data->Angle[i] = jy60_data.Angle[i];
        }
    }
}

// 发送命令到JY60模块
void JY60_SendCommand(uint8_t cmd1, uint8_t cmd2, uint8_t cmd3)
{
    Serial3_SendByte(cmd1);
    Serial3_SendByte(cmd2);
    Serial3_SendByte(cmd3);
}

//Z轴角度归零
void JY60_ZeroZAxis(void)
{
    JY60_SendCommand(0xFF, 0xAA, JY60_CMD_ZERO_Z_AXIS);
}

//休眠与解休眠
void JY60_ToggleSleep(void)
{
    JY60_SendCommand(0xFF, 0xAA, JY60_CMD_SLEEP_WAKE);
}

// 设置数据回传速率
void JY60_SetOutputRate(uint8_t rate_cmd)
{
    if (rate_cmd >= 0x01 && rate_cmd <= 0x0A)
    {
        JY60_SendCommand(0xFF, 0xAA, rate_cmd);
        // 注意：设置后通常需要发送保存命令使配置永久生效
        // JY60_SaveSettings();
    }
}

// 设置加速度计量程
void JY60_SetAccRange(uint8_t range_cmd)
{
    if (range_cmd >= 0x11 && range_cmd <= 0x14)
    {
        JY60_SendCommand(0xFF, 0xAA, range_cmd);
    }
}

// 设置陀螺仪量程
void JY60_SetGyroRange(uint8_t range_cmd)
{
    if (range_cmd >= 0x21 && range_cmd <= 0x24) 
    {
        JY60_SendCommand(0xFF, 0xAA, range_cmd);
    }
}

// 设置模块安装方位
void JY60_SetInstallDirection(uint8_t dir_cmd)
{
    if (dir_cmd >= 0x50 && dir_cmd <= 0x55)
    {
        JY60_SendCommand(0xFF, 0xAA, dir_cmd);
    }
}

// 设置回传的数据内容
void JY60_SetReturnContent(uint8_t content_cmd)
{
    if (content_cmd >= 0x60 && content_cmd <= 0x63)
    {
        JY60_SendCommand(0xFF, 0xAA, content_cmd);
    }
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

// 执行加速度计六面校准 (重要：需按说明操作)
void JY60_CalibrateAcceleration(void)
{
    // 1. 发送开始校准命令
    JY60_SendCommand(0xFF, 0xAA, JY60_CMD_CALI_ACC_START);
    // 2. 此处应延时，并按手册要求将模块六个面依次朝下静止放置
    // 3. 发送结束校准命令
    JY60_SendCommand(0xFF, 0xAA, JY60_CMD_CALI_ACC_END);
    // 4. 保存设置
    JY60_SaveSettings();
}


// 初始化JY60模块
void JY60_Init(void)
{
    // 初始化数据结构
    for (int i = 0; i < 3; i++)
    {
        jy60_data.Acc[i] = 0.0f;
        jy60_data.Gyro[i] = 0.0f;
        jy60_data.Angle[i] = 0.0f;
        jy60_raw.Acc_S[i] = 0;
        jy60_raw.Gyro_S[i] = 0;
        jy60_raw.Angle_S[i] = 0;
    }
    
    jy60_rx_index = 0;
    jy60_rx_state = 0;
    jy60_data_ready = 0;
    
    // 清空接收缓冲区
    for (int i = 0; i < 11; i++)
    {
        jy60_rx_buffer[i] = 0;
    }
    
    JY60_SetOutputRate(JY60_CMD_OUTPUT_RATE_50HZ);
    JY60_ZeroZAxis();
    JY60_SaveSettings();
    
}






