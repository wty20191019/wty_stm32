#ifndef __SYN6288_H
#define __SYN6288_H

#include <stdint.h>
#include <string.h>

// SYN6288命令字定义
#define SYN6288_CMD_PLAY          0x01  // 语音合成播放命令
#define SYN6288_CMD_SET_BAUDRATE  0x31  // 设置波特率命令
#define SYN6288_CMD_STOP          0x02  // 停止合成命令
#define SYN6288_CMD_PAUSE         0x03  // 暂停合成命令
#define SYN6288_CMD_RESUME        0x04  // 恢复合成命令
#define SYN6288_CMD_QUERY_STATUS  0x21  // 芯片状态查询命令
#define SYN6288_CMD_POWER_DOWN    0x88  // 芯片进入Power Down模式命令

// 编码格式定义 (命令参数的低3位)
#define SYN6288_ENCODE_GB2312     0x00  // GB2312编码格式
#define SYN6288_ENCODE_GBK        0x01  // GBK编码格式
#define SYN6288_ENCODE_BIG5       0x02  // BIG5编码格式
#define SYN6288_ENCODE_UNICODE    0x03  // UNICODE编码格式

// 背景音乐定义 (命令参数的高5位)
#define SYN6288_BGM_NONE          0x00  // 无背景音乐
#define SYN6288_BGM_1             0x01  // 背景音乐1
#define SYN6288_BGM_2             0x02  // 背景音乐2
// ... 其他背景音乐编号 0x03-0x0F

// 波特率设置定义
#define SYN6288_BAUD_9600         0x00
#define SYN6288_BAUD_19200        0x01
#define SYN6288_BAUD_38400        0x02

// 芯片回传状态定义
#define SYN6288_RESPONSE_SUCCESS      0x41  // 接收成功
#define SYN6288_RESPONSE_FAIL         0x45  // 接收失败
#define SYN6288_RESPONSE_BUSY         0x4E  // 芯片正在播音
#define SYN6288_RESPONSE_IDLE         0x4F  // 芯片空闲
#define SYN6288_RESPONSE_INIT_OK      0x4A  // 初始化成功

// 函数声明
void SYN6288_Init(void);
uint8_t SYN6288_sound(const char *text);
uint8_t SYN6288_sound_with_bgm(const char *text, uint8_t bgm_num);
uint8_t SYN6288_sound_encoded(const char *text, uint8_t encode_format, uint8_t bgm_num);
uint8_t SYN6288_set_baudrate(uint8_t baudrate);
uint8_t SYN6288_stop(void);
uint8_t SYN6288_pause(void);
uint8_t SYN6288_resume(void);
uint8_t SYN6288_query_status(void);
uint8_t SYN6288_power_down(void);
uint8_t SYN6288_wait_for_response(uint32_t timeout_ms);
void SYN6288_set_encode_format(uint8_t format);
void SYN6288_set_default_bgm(uint8_t bgm_num);
void SYN6288_set_volume(uint8_t volume_level);
void SYN6288_send_command_frame(uint8_t *frame, uint16_t length);
uint8_t SYN6288_calculate_xor(uint8_t *data, uint16_t length);

#endif




/*





#include "SYN6288.h"
#include <stdio.h>

int main(void)
{
    // 初始化串口2（假设已实现）
    // 初始化SYN6288模块
    SYN6288_Init();
    
    // 设置编码格式为GBK
    SYN6288_set_encode_format(SYN6288_ENCODE_GBK);
    
    // 设置默认音量
    SYN6288_set_volume(10);
    
    // 示例1: 简单使用
    SYN6288_sound("欢迎使用语音合成芯片");
    
    // 示例2: 带背景音乐
    SYN6288_sound_with_bgm("现在播放背景音乐1", SYN6288_BGM_1);
    
    // 示例3: 完整参数控制
    SYN6288_sound_encoded("语音天下", SYN6288_ENCODE_GBK, SYN6288_BGM_NONE);
    
    // 示例4: 控制功能
    SYN6288_pause();   // 暂停播放
    SYN6288_resume();  // 恢复播放
    SYN6288_stop();    // 停止播放
    
    // 示例5: 查询状态
    uint8_t status = SYN6288_query_status();
    if (status == SYN6288_RESPONSE_BUSY)
    {
        // 芯片忙
    }
    else if (status == SYN6288_RESPONSE_IDLE)
    {
        // 芯片空闲
    }
    
    // 示例6: 设置波特率
    SYN6288_set_baudrate(SYN6288_BAUD_19200);
    
    return 0;
}






*/

























