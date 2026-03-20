#include "SYN6288.h"

#include "serial_2.h"


// 模块内部状态变量
static uint8_t encode_format = SYN6288_ENCODE_GBK;  // 默认编码格式
static uint8_t default_bgm = SYN6288_BGM_NONE;      // 默认背景音乐
static uint8_t volume_level = 10;                   // 默认音量10级

/**
 * @brief SYN6288初始化函数
 */
void SYN6288_Init(void)
{
    // 清空串口接收缓冲区
    Serial2_Flush();
    
    // 可以在这里添加一些初始化命令
    // 例如：等待芯片初始化完成
    uint32_t timeout = 1000; // 1秒超时
    while (timeout--)
    {
        if (Serial2_Available())
        {
            uint8_t response = Serial2_ReceiveByte();
            if (response == SYN6288_RESPONSE_INIT_OK)
            {
                // 芯片初始化成功
                break;
            }
        }
    }
}

/**
 * @brief 发送语音合成命令帧
 * @param frame 命令帧数据
 * @param length 命令帧长度
 */
void SYN6288_send_command_frame(uint8_t *frame, uint16_t length)
{
    Serial2_SendArray(frame, length);
}

/**
 * @brief 计算异或校验码
 * @param data 数据指针
 * @param length 数据长度
 * @return 异或校验结果
 */
uint8_t SYN6288_calculate_xor(uint8_t *data, uint16_t length)
{
    uint8_t xor_result = 0;
    for (uint16_t i = 0; i < length; i++)
    {
        xor_result ^= data[i];
    }
    return xor_result;
}

/**
 * @brief 等待芯片回传响应
 * @param timeout_ms 超时时间(毫秒)
 * @return 芯片响应状态
 */
uint8_t SYN6288_wait_for_response(uint32_t timeout_ms)
{
    // 简单实现，实际应用中需要更精确的延时
    for (uint32_t i = 0; i < timeout_ms; i++)
    {
        if (Serial2_Available())
        {
            return Serial2_ReceiveByte();
        }
    }
    return 0xFF; // 超时
}

/**
 * @brief 设置编码格式
 * @param format 编码格式
 */
void SYN6288_set_encode_format(uint8_t format)
{
    if (format <= SYN6288_ENCODE_UNICODE)
    {
        encode_format = format;
    }
}

/**
 * @brief 设置默认背景音乐
 * @param bgm_num 背景音乐编号(0-15)
 */
void SYN6288_set_default_bgm(uint8_t bgm_num)
{
    if (bgm_num <= 15)
    {
        default_bgm = bgm_num;
    }
}

/**
 * @brief 设置音量级别
 * @param volume_level 音量级别(0-16)
 */
void SYN6288_set_volume(uint8_t vol)
{
    if (vol <= 16)
    {
        volume_level = vol;
    }
}

/**
 * @brief 合成并播放语音（使用默认编码和背景音乐）
 * @param text 要朗读的文本
 * @return 芯片响应状态
 */
uint8_t SYN6288_sound(const char *text)
{
    return SYN6288_sound_encoded(text, encode_format, default_bgm);
}

/**
 * @brief 合成并播放语音（指定背景音乐）
 * @param text 要朗读的文本
 * @param bgm_num 背景音乐编号
 * @return 芯片响应状态
 */
uint8_t SYN6288_sound_with_bgm(const char *text, uint8_t bgm_num)
{
    return SYN6288_sound_encoded(text, encode_format, bgm_num);
}

/**
 * @brief 合成并播放语音（完整参数）
 * @param text 要朗读的文本
 * @param encode_format 编码格式
 * @param bgm_num 背景音乐编号
 * @return 芯片响应状态
 */
uint8_t SYN6288_sound_encoded(const char *text, uint8_t encode_fmt, uint8_t bgm_num)
{
    uint16_t text_len = strlen(text);
    
    // 检查文本长度（根据文档，最大200字节）
    if (text_len > 200)
    {
        // 文本过长，可以截断或返回错误
        text_len = 200; // 这里简单截断
    }
    
    // 构建命令帧
    // 帧结构：帧头(1) + 数据区长度(2) + 数据区(命令字1 + 命令参数1 + 文本 + 校验1)
    uint8_t frame[1 + 2 + 1 + 1 + 200 + 1]; // 最大帧长度
    
    // 1. 帧头
    frame[0] = 0xFD;
    
    // 2. 数据区长度 = 1(命令字) + 1(命令参数) + text_len + 1(校验)
    uint16_t data_area_len = 1 + 1 + text_len + 1;
    frame[1] = (data_area_len >> 8) & 0xFF;  // 高字节
    frame[2] = data_area_len & 0xFF;         // 低字节
    
    // 3. 命令字
    frame[3] = SYN6288_CMD_PLAY;
    
    // 4. 命令参数
    // 高5位: 背景音乐编号(0-15)，低3位: 编码格式
    uint8_t cmd_param = 0;
    cmd_param = (bgm_num << 3) & 0xF8;  // 背景音乐编号放在高5位
    cmd_param |= (encode_fmt & 0x07);   // 编码格式放在低3位
    frame[4] = cmd_param;
    
    // 5. 文本内容
    memcpy(&frame[5], text, text_len);
    
    // 6. 计算异或校验码（从帧头到文本最后一个字节）
    // 需要校验的字节数: 1(帧头) + 2(数据区长度) + 1(命令字) + 1(命令参数) + text_len
    uint16_t xor_length = 1 + 2 + 1 + 1 + text_len;
    uint8_t xor_result = SYN6288_calculate_xor(frame, xor_length);
    frame[5 + text_len] = xor_result;
    
    // 7. 总帧长度
    uint16_t total_frame_len = 1 + 2 + data_area_len; // 帧头 + 数据区长度 + 数据区
    
    // 8. 发送命令帧
    SYN6288_send_command_frame(frame, total_frame_len);
    
    // 9. 等待并返回芯片响应
    return SYN6288_wait_for_response(100); // 100ms超时
}

/**
 * @brief 设置通信波特率
 * @param baudrate 波特率设置
 * @return 芯片响应状态
 */
uint8_t SYN6288_set_baudrate(uint8_t baudrate)
{
    uint8_t frame[] = {
        0xFD,           // 帧头
        0x00, 0x03,     // 数据区长度: 3字节
        0x31,           // 命令字: 设置波特率
        baudrate,       // 命令参数: 波特率设置
        0x00            // 校验位(临时)
    };
    
    // 计算校验码（帧头 + 数据区长度 + 命令字 + 命令参数）
    frame[5] = SYN6288_calculate_xor(frame, 5);
    
    // 发送命令帧
    SYN6288_send_command_frame(frame, 6);
    
    // 等待并返回芯片响应
    return SYN6288_wait_for_response(100);
}

/**
 * @brief 停止合成
 * @return 芯片响应状态
 */
uint8_t SYN6288_stop(void)
{
    uint8_t frame[] = {
        0xFD,           // 帧头
        0x00, 0x02,     // 数据区长度: 2字节
        0x02,           // 命令字: 停止合成
        0xFD            // 校验码(0xFD ^ 0x00 ^ 0x02 ^ 0x02 = 0xFD)
    };
    
    SYN6288_send_command_frame(frame, 5);
    return SYN6288_wait_for_response(100);
}

/**
 * @brief 暂停合成
 * @return 芯片响应状态
 */
uint8_t SYN6288_pause(void)
{
    uint8_t frame[] = {
        0xFD,           // 帧头
        0x00, 0x02,     // 数据区长度: 2字节
        0x03,           // 命令字: 暂停合成
        0xFC            // 校验码(0xFD ^ 0x00 ^ 0x02 ^ 0x03 = 0xFC)
    };
    
    SYN6288_send_command_frame(frame, 5);
    return SYN6288_wait_for_response(100);
}

/**
 * @brief 恢复合成
 * @return 芯片响应状态
 */
uint8_t SYN6288_resume(void)
{
    uint8_t frame[] = {
        0xFD,           // 帧头
        0x00, 0x02,     // 数据区长度: 2字节
        0x04,           // 命令字: 恢复合成
        0xFB            // 校验码(0xFD ^ 0x00 ^ 0x02 ^ 0x04 = 0xFB)
    };
    
    SYN6288_send_command_frame(frame, 5);
    return SYN6288_wait_for_response(100);
}

/**
 * @brief 查询芯片状态
 * @return 芯片响应状态
 */
uint8_t SYN6288_query_status(void)
{
    uint8_t frame[] = {
        0xFD,           // 帧头
        0x00, 0x02,     // 数据区长度: 2字节
        0x21,           // 命令字: 状态查询
        0xDE            // 校验码(0xFD ^ 0x00 ^ 0x02 ^ 0x21 = 0xDE)
    };
    
    SYN6288_send_command_frame(frame, 5);
    return SYN6288_wait_for_response(100);
}

/**
 * @brief 进入Power Down模式
 * @return 芯片响应状态
 */
uint8_t SYN6288_power_down(void)
{
    uint8_t frame[] = {
        0xFD,           // 帧头
        0x00, 0x02,     // 数据区长度: 2字节
        0x88,           // 命令字: Power Down
        0x77            // 校验码(0xFD ^ 0x00 ^ 0x02 ^ 0x88 = 0x77)
    };
    
    SYN6288_send_command_frame(frame, 5);
    return SYN6288_wait_for_response(100);
}



