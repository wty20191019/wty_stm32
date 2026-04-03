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





void APP_OLED_Display(void)
{
    OLED_Clear(); 
//------------------------------------
    // OLED显示数字滚动                                                                         
    static uint16_t i = 0;
    static uint16_t J = 0;

    OLED_ShowNum(i*6, 0, i, 2, OLED_6X8);
    i++;
    i = (i > 20 ? 0 : i);
    

    OLED_ShowNum(0, 6, J, 1, OLED_6X8);
    
    if (Key12_state==1)
    {
        
        J++;
        
    }
    else if (Key12_state==2)
    {
        
        J--;
        
    }
    
    
    
//------------------------------------
    OLED_Update();
}



void APP (void)
{
    
    APP_OLED_Display();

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
    SCH_AddTask(Read_Key                ,2      ,11     );
    

//===================================================================================================

    while(1)
    {
        
        //启动调度器=================
        SCH_Dispatch();
        //__WFI();
        //===========================
        
    }
}







