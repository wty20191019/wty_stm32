//===================================================================================================
//#include
//===================================================================================================

#include "stm32f10x.h"                  //Device header
#include "systick_scheduler.h"          //Base    systick
#include "DWT_Delay.h"                  //Base    DWT
#include "math.h"
#include "string.h"
#include "stdlib.h"

#include "key.h"                        //Base    B12 B13

#include "PC13_LED.h"                   //Base    PC13

#include "hardware_I2C.h"
#include "OLED.h"                       //Base    hardware_I2C2.h  B6 B7

#include "Serial.h"                     //Base    hardware_Serial1   USART   TTL     A9  A10
#include "Serial_2.h"                   //Base    hardware_Serial2   USART   TTL     A2  A3
#include "Serial_3.h"                   //Base    hardware_Serial3   USART   TTL     B10 B11

#include "jy60.h"                       //Base    Serial_3.h

#include "PWM.h"                        //Base    TIM2_CH1(PA0)_CH2(PA1)
#include "Motor.h"                      //Base    PWM.h  TIM2_    H1(PA0)PB8 PB9   CH2(PA1PA14 PB15

#include "PID_system.h"                 //base
#include "LightSensor.h"                //base    A4 A5 A6 A7 B1 B0 C15 C14 


//===================================================================================================
// 变量定义
//===================================================================================================




uint8_t RunState_APP_track_line = 0;
uint8_t RunState_APP_track_Pose = 0;
uint8_t keyState_key12 = 0;
uint8_t keyState_key13 = 0;



// 串口接收帧解析状态变量
uint8_t     rxBuffer[64];                   // 帧解析缓冲区大小 64
uint8_t     inFrame;                        // 帧接收状态：0-未在帧内，1-正在接收帧  
uint16_t    rxIndex;                        // 帧数据索引

int16_t LH ;
int16_t LV ;
int16_t RH ;
int16_t RV ;

JY60_AngleData_t* JY60_angle ;

int16_t recv_Yaw;
int16_t recv_Pitch; 

PID_t PID_differential_speed_track_line;
PID_t PID_differential_speed_track_Pose;

//===================================================================================================
// PID参数初始化
//===================================================================================================
void PID_System_Init(void)
{

    // PID_differential_speed_track_line
    PID_differential_speed_track_line.Target = 0.0f;       // 目标值
    PID_differential_speed_track_line.Actual = 0.0f;       // 实际值
    PID_differential_speed_track_line.Out = 0.0f;          // 输出值
    PID_differential_speed_track_line.Kp = 3.723f;         // 比例系数
    PID_differential_speed_track_line.Ki = 0.0002f;        // 积分系数
    PID_differential_speed_track_line.Kd = 17.33102f;      // 微分系数
    PID_differential_speed_track_line.Error0 = 0.0f;       // 本次误差
    PID_differential_speed_track_line.Error1 = 0.0f;       // 上次误差
    PID_differential_speed_track_line.ErrorInt = 0.0f;     // 误差积分
    PID_differential_speed_track_line.OutMax = 500.0f;     // 输出最大值
    PID_differential_speed_track_line.OutMin = -500.0f;    // 输出最小值
    
    
    
    PID_differential_speed_track_Pose.Target = 0.0f;       // 目标值
    PID_differential_speed_track_Pose.Actual = 0.0f;       // 实际值
    PID_differential_speed_track_Pose.Out = 0.0f;          // 输出值
    PID_differential_speed_track_Pose.Kp = 3.723f;         // 比例系数
    PID_differential_speed_track_Pose.Ki = 0.0002f;        // 积分系数
    PID_differential_speed_track_Pose.Kd = 17.33102f;      // 微分系数
    PID_differential_speed_track_Pose.Error0 = 0.0f;       // 本次误差
    PID_differential_speed_track_Pose.Error1 = 0.0f;       // 上次误差
    PID_differential_speed_track_Pose.ErrorInt = 0.0f;     // 误差积分
    PID_differential_speed_track_Pose.OutMax = 500.0f;     // 输出最大值
    PID_differential_speed_track_Pose.OutMin = -500.0f;    // 输出最小值
    
    
}



//===================================================================================================
// 串口3接收jy60 任务            (50ms)
//===================================================================================================
void jy60_PoseTask(void)
{
    
    if(JY60_DataReady()) 
    
    {
        
        JY60_ParseData();
        
        JY60_angle = JY60_GetAngleData();
        
        //Serial_Printf("[plot,%.1f]\r\n",JY60_angle->yaw);
    }
    
}

//===================================================================================================
// 串口1接收处理任务
//===================================================================================================
void Serial_ProcessRxData(void)
{
    static uint8_t  rxBuffer[128];
    static uint16_t rxIndex = 0;
    static uint8_t  inFrame = 0;
    
    // 循环处理所有接收到的数据
    while(Serial_Available() > 0)
    {
        uint8_t ucRxData = Serial_ReceiveByte();
        
        // 检查是否为帧起始标记 '['
        if(ucRxData == '[')
        {
            inFrame = 1;
            rxIndex = 0;
            continue;
        }
        // 检查是否为帧结束标记 ']'
        else if (ucRxData == ']')
        {
            if (inFrame && rxIndex > 0)
            {
                rxBuffer[rxIndex] = '\0';
                
                // 打印接收到的完整帧内容
                Serial_Printf("[%s]\r\n", rxBuffer);
                //Serial3_Printf("[%s]\r\n", rxBuffer);
                
                // 解析帧内容
                char *Tag = strtok((char *)rxBuffer, ",");
                
                
                //=======key=======
                if (strcmp(Tag, "key") == 0)
                {
                    char *Name = strtok(NULL, ",");
                    char *Action = strtok(NULL, ",");
                    
                    if (strcmp(Name, "1") == 0 && strcmp(Action, "down") == 0)
                    {
                        Serial_Printf("key,1,down\r\n");
                        RunState_APP_track_line = 1 ;
                        Serial_Printf("%D\r\n",RunState_APP_track_line);

                    }
                    else if (strcmp(Name, "1") == 0 && strcmp(Action, "up") == 0)
                    {
                        Serial_Printf("key,1,up\r\n");
                        RunState_APP_track_line = 0 ;
                    }
                    else if (strcmp(Name, "2") == 0 && strcmp(Action, "down") == 0)
                    {
                        Serial_Printf("key,2,down\r\n");
                        RunState_APP_track_Pose = 1 ;
                    }
                    else if (strcmp(Name, "2") == 0 && strcmp(Action, "up") == 0)
                    {
                        Serial_Printf("key,2,up\r\n");
                        RunState_APP_track_Pose = 0 ;
                    }
                }
                
                
                //=======slider=======
                else if (strcmp(Tag, "slider") == 0)
                {
                    char *Name = strtok(NULL, ",");
                    char *Value = strtok(NULL, ",");
                    
                    if (strcmp(Name, "1") == 0)
                    {
                        //float FloatValue_1 = atoi(Value);
                        float FloatValue_1 = atoi(Value);
                        Serial_Printf("slider,1,%d\r\n", FloatValue_1);
                        
                        PID_differential_speed_track_Pose.Target=FloatValue_1;
                        
                    }
                    else if (strcmp(Name, "2") == 0)
                    {
                        float FloatValue_2 = atof(Value);
                        Serial_Printf("slider,2,%f\r\n", FloatValue_2);
                        
                        PID_differential_speed_track_line.Kp=FloatValue_2;
                        
                    }
                    else if (strcmp(Name, "3") == 0)
                    {
                        float FloatValue_3 = atof(Value);
                        Serial_Printf("slider,3,%f\r\n", FloatValue_3);
                        
                        PID_differential_speed_track_line.Ki = FloatValue_3;
                        
                    }
                    else if (strcmp(Name, "4") == 0)
                    {
                        float FloatValue_4 = atof(Value);
                        Serial_Printf("slider,4,%f\r\n", FloatValue_4);
                        
                        PID_differential_speed_track_line.Kd = FloatValue_4;
                        
                    }
                }
                
                
                
                //=======joystick=======
                else if (strcmp(Tag, "joystick") == 0)
                {
                    LH = atoi(strtok(NULL, ","));
                    LV = atoi(strtok(NULL, ","));
                    RH = atoi(strtok(NULL, ","));
                    RV = atoi(strtok(NULL, ","));
                    
                    Serial_Printf("joystick,%d,%d,%d,%d\r\n", LH, LV, RH, RV);
                }
                
                
                //=======Pose=======
                else if (strcmp(Tag, "Pose") == 0)
                {
                    recv_Yaw= atoi(strtok(NULL, ","));
                    recv_Pitch = atoi(strtok(NULL, ","));
                }
                
                inFrame = 0;
                rxIndex = 0;
            }
            else
            {
                inFrame = 0;
                rxIndex = 0;
            }
        }
        // 如果正在接收帧且不是帧结束标记，则存储数据
        else if (inFrame && rxIndex < (sizeof(rxBuffer) - 1))
        {
            rxBuffer[rxIndex++] = ucRxData;
        }
    }
}


//===================================================================================================
// PC13 LED任务
//===================================================================================================
void Test_PC13_LED(void)
{
    PC13_LED_Turn();
    //Serial_Printf("%c\r\n", Serial3_ReceiveByte() );
    
}

//===================================================================================================
// APP 任务                     (50ms)
//===================================================================================================
void APP_track_line(int16_t speed)
{
    if(speed>0)
    {
        PID_differential_speed_track_line.Actual = LightSensor_GetPos();
        PID_Update(&PID_differential_speed_track_line);
        
        Motor_Set_TIM2_ch1_PWMA(speed + PID_differential_speed_track_line.Out);
        Motor_Set_TIM2_ch2_PWMB(speed - PID_differential_speed_track_line.Out);
     }
     else
     {
        Motor_Set_TIM2_ch1_PWMA(0);
        Motor_Set_TIM2_ch2_PWMB(0);
     }
}

void APP_track_Pose(int16_t speed)
{
    if(speed>0)
    {
        PID_differential_speed_track_Pose.Actual = JY60_angle->yaw;
        PID_Update(&PID_differential_speed_track_Pose);
        
        Motor_Set_TIM2_ch1_PWMA(speed + PID_differential_speed_track_Pose.Out);
        Motor_Set_TIM2_ch2_PWMB(speed - PID_differential_speed_track_Pose.Out);
     }
     else
     {
        Motor_Set_TIM2_ch1_PWMA(0);
        Motor_Set_TIM2_ch2_PWMB(0);
     }
}


void Read_Key(void)
{
    ReadInputDataBit_GPIOB_Pin_13();
    ReadInputDataBit_GPIOB_Pin_12();


}

/*
 * 函数名：APP_menu_OLED_Display
 * 作用：
 *   1) 处理菜单按键事件（Key12/Key13）
 *   2) 维护菜单状态机（硬件选择/参数选择/参数编辑/步进编辑）
 *   3) 在OLED上绘制当前菜单界面（带列表滚动）
 *   4) 将菜单参数回写到控制参数（如PID）
 *
 * 调用方式：
 *   - 建议在周期任务中高频调用（当前工程在 APP() 中调用）
 *   - 本函数只负责“绘制到显存”，请在外层统一调用 OLED_Clear()/OLED_Update()
 *
 * 前置条件：
 *   - 已调用 OLED_Init()
 *   - 已调用 Key_Init()
 *   - 调度器中已周期调用 Read_Key()，确保 Key12_state/Key13_state 有事件
 *
 * 按键定义（由 Key.c 上报）：
 *   - key_event == 1：短按
 *   - key_event == 2：长按
 *
 * 当前菜单交互规则：
 *   - Key12短按：减小/上移
 *   - Key13短按：增大/下移
 *   - Key12长按：进入下一层
 *   - Key13长按：返回上一层
 *
 * 菜单层级：
 *   - MENU_LEVEL_HARDWARE_SELECT：选择硬件
 *   - MENU_LEVEL_PARAM_SELECT：选择参数
 *   - MENU_LEVEL_PARAM_EDIT：编辑参数值
 *   - MENU_LEVEL_STEP_EDIT：编辑步进值
 *
 * 扩展配置入口（改菜单时优先改这里）：
 *   - MENU_HARDWARE_COUNT：硬件数量
 *   - MENU_PARAM_COUNT：每个硬件的参数数量
 *   - MENU_STEP_COUNT：步进档位数量
 *   - MENU_HARDWARE_VISIBLE_COUNT：硬件页可见行数（滚动窗口高度）
 *   - MENU_PARAM_VISIBLE_COUNT：参数页可见行数（滚动窗口高度）
 *   - hardware_names / param_names / param_values / step_options：菜单数据源
 */
// 菜单管理函数
void APP_menu_OLED_Display(void)
{

/*
 * 菜单修改说明：
 * 1) 修改硬件数量：改 MENU_HARDWARE_COUNT  ，并同步调整 hardware_names 项数
 * 2) 修改参数数量：改 MENU_PARAM_COUNT     ，并同步调整 param_names    每行项数
 * 3) 修改步进档位：改 MENU_STEP_COUNT      ，并同步调整 step_options   项数与默认 step_index
 */
#define MENU_LEVEL_HARDWARE_SELECT    0
#define MENU_LEVEL_PARAM_SELECT       1
#define MENU_LEVEL_PARAM_EDIT         2
#define MENU_LEVEL_STEP_EDIT          3

#define MENU_HARDWARE_COUNT           5
#define MENU_PARAM_COUNT              5
#define MENU_STEP_COUNT               8
#define MENU_NAME_LEN                 10
#define MENU_HARDWARE_VISIBLE_COUNT   4
#define MENU_PARAM_VISIBLE_COUNT      3


    // 静态变量存储菜单状态
    static uint8_t menu_level = MENU_LEVEL_HARDWARE_SELECT;    // 当前菜单级别
    static uint8_t hardware_index = 0;      // 当前选择的硬件索引
    static uint8_t param_index = 0;         // 当前选择的参数索引
    static uint8_t hardware_view_start = 0; // 硬件列表窗口起始索引
    static uint8_t param_view_start = 0;    // 参数列表窗口起始索引
    static float param_values[MENU_HARDWARE_COUNT][MENU_PARAM_COUNT]
    =   {
            {3.723f, 0.0002f, 17.33102f, 0.0f, 0.0f},
            {100.0f, 0.0f, 0.0f, 0.0f, 0.0f},
            {0.0f, 1.0f, 0.0f, 0.0f, 0.0f},
            {0.0f, 2.0f, 0.0f, 0.0f, 0.0f},
            {0.0f, 3.0f, 0.0f, 0.0f, 0.0f}
        };                                  // 各硬件各参数独立存储

    static uint8_t step_index = 4;          // 当前步进档位索引(默认0.1)
    static float step_value = 0.1f;         // 步进等级
    static uint8_t edit_param = 0;          // 是否编辑参数值
    static uint8_t edit_step = 0;           // 是否编辑步进值

    static const float step_options[MENU_STEP_COUNT] = {
                                            0.00001f,
                                            0.0001f,
                                            0.001f,
                                            0.01f,
                                            0.1f,
                                            1.0f,
                                            10.0f,
                                            100.0f};
    
    // 硬件名称
    static char hardware_names[MENU_HARDWARE_COUNT][MENU_NAME_LEN] 
    =   {   "fans",
            "motor",
            "sensor",
            "servo",
            "other"
        };
    
    // 参数名称
    static char param_names[MENU_HARDWARE_COUNT][MENU_PARAM_COUNT][MENU_NAME_LEN]
    =   {
            {"K_p", "K_i", "K_d", "K_f", "K_r"},
            {"speed", "torque", "pos", "vel", "acc"},
            {"offset", "gain", "filter", "threshold", "deadband"},
            {"offset", "gain", "filter", "threshold", "deadband"},
            {"offset", "gain", "filter", "threshold", "deadband"}
        };

    uint8_t key12_event = Key12_state;
    uint8_t key13_event = Key13_state;
    Key12_state = 0;
    Key13_state = 0;
    
    // 处理Key12按键
    switch (key12_event) {
        case 1: // 减小
            if (menu_level == MENU_LEVEL_HARDWARE_SELECT) { // 0级菜单：选择硬件
                if (hardware_index > 0) {
                    hardware_index--;
                }
            } 
            else if (menu_level == MENU_LEVEL_PARAM_SELECT) { // 1级菜单：选择参数
                if (param_index > 0) {
                    param_index--;
                }
            } 
            else if (menu_level == MENU_LEVEL_PARAM_EDIT) { // 2级菜单：调节参数
                if (edit_param) {
                    param_values[hardware_index][param_index] -= step_value;
                }
            } 
            else if (menu_level == MENU_LEVEL_STEP_EDIT) { // 3级菜单：步进等级设置
                if (edit_step) {
                    if (step_index > 0) {
                        step_index--;
                        step_value = step_options[step_index];
                    }
                }
            }
            break;
            
        case 2: // 进入
            if (menu_level == MENU_LEVEL_HARDWARE_SELECT) { // 0级菜单：进入1级菜单
                param_index = 0; // 重置参数索引
                param_view_start = 0;
                menu_level = MENU_LEVEL_PARAM_SELECT;
            } 
            else if (menu_level == MENU_LEVEL_PARAM_SELECT) { // 1级菜单：进入2级菜单
                edit_param = 1; // 进入参数编辑模式
                edit_step = 0;
                menu_level = MENU_LEVEL_PARAM_EDIT;
            } 
            else if (menu_level == MENU_LEVEL_PARAM_EDIT) { // 2级菜单：进入3级菜单
                if (edit_param) {
                    // 切换到步进编辑
                    edit_param = 0;
                    edit_step = 1;
                    menu_level = MENU_LEVEL_STEP_EDIT;
                }
            } 
            else if (menu_level == MENU_LEVEL_STEP_EDIT) { // 3级菜单：返回2级菜单
                if (edit_step) {
                    edit_step = 0;
                    edit_param = 1;
                    menu_level = MENU_LEVEL_PARAM_EDIT;
                }
            }
            break;
            
        default:
            break;
    }
    
    // 处理Key13按键
    switch (key13_event) {
        case 1: // 增大
            if (menu_level == MENU_LEVEL_HARDWARE_SELECT) { // 0级菜单：选择硬件
                if (hardware_index < (MENU_HARDWARE_COUNT - 1)) {
                    hardware_index++;
                }
            } 
            else if (menu_level == MENU_LEVEL_PARAM_SELECT) { // 1级菜单：选择参数
                if (param_index < (MENU_PARAM_COUNT - 1)) {
                    param_index++;
                }
            } 
            else if (menu_level == MENU_LEVEL_PARAM_EDIT) { // 2级菜单：调节参数
                if (edit_param) {
                    param_values[hardware_index][param_index] += step_value;
                }
            } 
            else if (menu_level == MENU_LEVEL_STEP_EDIT) { // 3级菜单：步进等级设置
                if (edit_step) {
                    if (step_index < (MENU_STEP_COUNT - 1)) {
                        step_index++;
                        step_value = step_options[step_index];
                    }
                }
            }
            break;
            
        case 2: // 退出
            if (menu_level == MENU_LEVEL_PARAM_SELECT) { // 1级菜单：返回0级菜单
                menu_level = MENU_LEVEL_HARDWARE_SELECT;
            } 
            else if (menu_level == MENU_LEVEL_PARAM_EDIT) { // 2级菜单：返回1级菜单
                edit_param = 0;
                menu_level = MENU_LEVEL_PARAM_SELECT;
            } 
            else if (menu_level == MENU_LEVEL_STEP_EDIT) { // 3级菜单：返回2级菜单
                edit_step = 0;
                edit_param = 1;
                menu_level = MENU_LEVEL_PARAM_EDIT;
            }
            break;
            
        default:
            break;
    }
    
    // 临时缓冲区用于字符串格式化
    char buffer[30];

    if (hardware_index < hardware_view_start) {
        hardware_view_start = hardware_index;
    } else if (hardware_index >= (hardware_view_start + MENU_HARDWARE_VISIBLE_COUNT)) {
        hardware_view_start = hardware_index - MENU_HARDWARE_VISIBLE_COUNT + 1;
    }

    if (param_index < param_view_start) {
        param_view_start = param_index;
    } else if (param_index >= (param_view_start + MENU_PARAM_VISIBLE_COUNT)) {
        param_view_start = param_index - MENU_PARAM_VISIBLE_COUNT + 1;
    }

    // 将菜单参数写回实际控制参数
    PID_differential_speed_track_line.Kp = param_values[0][0];
    PID_differential_speed_track_line.Ki = param_values[0][1];
    PID_differential_speed_track_line.Kd = param_values[0][2];
    PID_differential_speed_track_Pose.Target = param_values[1][0];
    
    // 根据菜单级别显示不同界面
    if (menu_level == MENU_LEVEL_HARDWARE_SELECT) { // 0级菜单：选择硬件
        OLED_ShowString(0, 0, "Select Hardware:", OLED_8X16);
        
        // 显示当前窗口内的硬件选项
        for (int row = 0; row < MENU_HARDWARE_VISIBLE_COUNT; row++) {
            uint8_t i = hardware_view_start + row;
            if (i >= MENU_HARDWARE_COUNT) {
                break;
            }

            if (hardware_names[i][0] == '\0') {
                sprintf(buffer, "HW%u", (unsigned int)i + 1);
            } else {
                strcpy(buffer, hardware_names[i]);
            }

            if (i == hardware_index) {
                // 显示">"符号
                OLED_ShowChar(5, 16 + row * 12, '>', OLED_6X8);
                // 显示硬件名称
                OLED_ShowString(13, 16 + row * 12, buffer, OLED_6X8);
            } else {
                // 显示空格
                OLED_ShowChar(5, 16 + row * 12, ' ', OLED_6X8);
                // 显示硬件名称
                OLED_ShowString(13, 16 + row * 12, buffer, OLED_6X8);
            }
        }
    } 
    else if (menu_level == MENU_LEVEL_PARAM_SELECT) { // 1级菜单：选择参数
        OLED_ShowString(0, 0, "Select Parameter", OLED_8X16);
        
        // 显示当前硬件名称
        sprintf(buffer, "Dev:%s", hardware_names[hardware_index]);
        OLED_ShowString(0, 16, buffer, OLED_6X8);
        
        // 显示当前窗口内的参数
        for (int row = 0; row < MENU_PARAM_VISIBLE_COUNT; row++) {
            uint8_t i = param_view_start + row;
            if (i >= MENU_PARAM_COUNT) {
                break;
            }

            if (param_names[hardware_index][i][0] == '\0') {
                sprintf(buffer, "P%u", (unsigned int)i + 1);
            } else {
                strcpy(buffer, param_names[hardware_index][i]);
            }

            if (i == param_index) {
                // 显示">"符号
                OLED_ShowChar(5, 28 + row * 12, '>', OLED_6X8);
                // 显示参数名
                OLED_ShowString(13, 28 + row * 12, buffer, OLED_6X8);
                // 显示"="
                OLED_ShowString(40, 28 + row * 12, "=", OLED_6X8);
                // 显示参数值
                OLED_ShowFloatNum(48, 28 + row * 12, param_values[hardware_index][i], 5, 5, OLED_6X8);
            } else {
                // 显示空格
                OLED_ShowChar(5, 28 + row * 12, ' ', OLED_6X8);
                // 显示参数名
                OLED_ShowString(13, 28 + row * 12, buffer, OLED_6X8);
                // 显示"="
                OLED_ShowString(40, 28 + row * 12, "=", OLED_6X8);
                // 显示参数值
                OLED_ShowFloatNum(48, 28 + row * 12, param_values[hardware_index][i], 5, 5, OLED_6X8);
            }
        }
    } 
    else if (menu_level == MENU_LEVEL_PARAM_EDIT) { // 2级菜单：调节参数
        // 第一行：参数名
        OLED_ShowString(0, 0, param_names[hardware_index][param_index], OLED_8X16);
        
        // 第二行：参数值
        if (edit_param) {
            // 显示">"符号
            OLED_ShowChar(0, 20, '>', OLED_8X16);
            // 显示参数值
            OLED_ShowFloatNum(8, 20, param_values[hardware_index][param_index], 5, 5, OLED_8X16);
        } else {
            // 显示空格
            OLED_ShowChar(0, 20, ' ', OLED_8X16);
            // 显示参数值
            OLED_ShowFloatNum(8, 20, param_values[hardware_index][param_index], 5, 5, OLED_8X16);
        }
        
        // 第三行：步进值
        OLED_ShowString(0, 40, "Step: ", OLED_6X8);
        OLED_ShowFloatNum(36, 40, step_value, 5, 5, OLED_6X8);
    } 
    else if (menu_level == MENU_LEVEL_STEP_EDIT) { // 3级菜单：步进等级设置
        // 第一行：参数名
        OLED_ShowString(0, 0, param_names[hardware_index][param_index], OLED_8X16);
        
        // 第二行：参数值
        OLED_ShowFloatNum(0, 20, param_values[hardware_index][param_index], 5, 5, OLED_8X16);
        
        // 第三行：步进值
        if (edit_step) {
            // 显示">"符号
            OLED_ShowChar(0, 40, '>', OLED_6X8);
            // 显示"Step: "
            OLED_ShowString(8, 40, "Step: ", OLED_6X8);
            // 显示步进值
            OLED_ShowFloatNum(44, 40, step_value, 5, 5, OLED_6X8);
        } else {
            // 显示空格
            OLED_ShowChar(0, 40, ' ', OLED_6X8);
            // 显示"Step: "
            OLED_ShowString(8, 40, "Step: ", OLED_6X8);
            // 显示步进值
            OLED_ShowFloatNum(44, 40, step_value, 5, 5, OLED_6X8);
        }
    }
}




void APP_OLED_Display(void)
{
    
    // OLED显示数字滚动
    static uint16_t i = 0;
    OLED_ShowNum(i*6, 0, i, 2, OLED_6X8);
    i++;
    i = (i > 20 ? 0 : i);

}


void APP (void)
{
//-------------
OLED_Clear();// 
//-------------
    APP_menu_OLED_Display();
    APP_OLED_Display();
//--------------
OLED_Update();//
//--------------



}







int main(void)
{
// 设置NVIC优先级分组================================================================================
NVIC_PriorityGroupConfig(NVIC_PriorityGroup_4);

//===================================================================================================
// 模块初始化
//===================================================================================================

    DWT_Delay_Init();
    SCH_Init();
    PC13_LED_Init();
    Key_Init();
    
    I2C_QuickInit(I2C1,400000);
    OLED_Init();
    
    Serial_Init();
    Serial2_Init();
    Serial3_Init();
    
    JY60_Init();
    
    TIM2_PWM_Init();
    Motor_Init();
    PID_System_Init();
    LightSensor_Init();


//    Encoder1_TIM3_Init();           OLED_ShowNum(0, 3, 8, 2, OLED_8X16);OLED_Update();
//    Encoder2_TIM4_Init();           OLED_ShowNum(0, 3, 9, 2, OLED_8X16);OLED_Update();
//    MPU6050_Init();                 OLED_ShowNum(0, 3, 3, 2, OLED_8X16);OLED_Update();
//    MPU6050_DMP_Init();             OLED_ShowNum(0, 3, 4, 2, OLED_8X16);OLED_Update();
//    I2C_QuickInit(I2C2, 400*1000);
//    OLED_Init();                    OLED_ShowNum(0, 3, 1, 2, OLED_8X16);OLED_Update();


//===================================================================================================
//systick 调度器                                (0->1->2->14)
//=============|函数====================|周期===|优先级=|============================================

    SCH_AddTask(jy60_PoseTask           ,10     ,7      );
    SCH_AddTask(Serial_ProcessRxData    ,10     ,8      );
    SCH_AddTask(APP                     ,20     ,9      );
    SCH_AddTask(Test_PC13_LED           ,20     ,10     ); 
    SCH_AddTask(Read_Key                ,1      ,7     );
    

//===================================================================================================

    while(1)
    {
        
        //启动调度器=================
        SCH_Dispatch();
        //__WFI();
        //===========================
        
    }
}







