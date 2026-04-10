//===================================================================================================
//#include
//===================================================================================================
#include "stm32f10x.h"                  //Device header
#include "stm32f10x_flash.h"            //Base    Flash
#include "MYflash.h"                    //base    flash storage
#include "systick_scheduler.h"          //Base    systick
#include "DWT_Delay.h"                  //Base    DWT
#include "math.h"
#include "string.h"
#include "stdlib.h"

#include "key.h"                        //Base    B12 B13

#include "PC13_LED.h"                   //Base    PC13

#include "hardware_I2C.h"
    #include "OLED.h"                       //Base    hardware_I2C2.h  B6  B7
//    #include "mpu6050.h"                    //Base    hardware_I2C2.h  B10 B11
//    #include "inv_mpu.h" 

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

//===========key列举=============
#define NO_key      0
#define Short_key   1
#define Long_key    2


//===========任务列举=============
#define RNN_state_stop          0
#define RNN_state_track_line    1
#define RNN_state_track_Pose    2

int16_t RNN_state = RNN_state_stop;

int16_t Ready_to_RNN = 0 ;


// 串口1接收帧解析状态变量
uint8_t     rxBuffer[64];                   // 帧解析缓冲区大小 64
uint8_t     inFrame;                        // 帧接收状态：0-未在帧内，1-正在接收帧  
uint16_t    rxIndex;                        // 帧数据索引

int16_t LH ;
int16_t LV ;
int16_t RH ;
int16_t RV ;


int16_t recv_Yaw;
int16_t recv_Pitch; 


static JY60_AccData_t*   jy60_acc_data = NULL;
// static JY60_GyroData_t*  jy60_gyro_data = NULL;
static JY60_AngleData_t* jy60_angle_data = NULL;



typedef struct {
    PID_t PID_differential_speed_track_line;
    PID_t PID_differential_speed_track_Pose;
} All_data_t;

static All_data_t All_data;

typedef struct {
    uint32_t magic;
    All_data_t data;
    uint32_t checksum;
} AllData_Flash_t;

#define ALL_DATA_FLASH_MAGIC ((uint32_t)0x414C4C44)
#define ALL_DATA_FLASH_LOAD  ((uint8_t)0)
#define ALL_DATA_FLASH_SAVE  ((uint8_t)1)





static uint32_t AllData_FlashChecksum(const AllData_Flash_t *p)
{
    const uint32_t *word = (const uint32_t *)p;
    uint32_t sum = 0;
    uint8_t i;

    for (i = 0; i < (sizeof(AllData_Flash_t) / 4) - 1; i++)
    {
        sum ^= word[i];
    }

    return sum;
}


void AllData_FlashSync(uint8_t mode)
{
    AllData_Flash_t block;

    if (mode == ALL_DATA_FLASH_SAVE)
    {
        block.magic = ALL_DATA_FLASH_MAGIC;
        block.data = All_data;
        block.checksum = AllData_FlashChecksum(&block);
        (void)MYFLASH_Param_Write(&block, (uint16_t)sizeof(block));
    }
    else
    {
        if (MYFLASH_Param_Read(&block, (uint16_t)sizeof(block)) == MYFLASH_OK)
        {
            if ((block.magic == ALL_DATA_FLASH_MAGIC) && (block.checksum == AllData_FlashChecksum(&block)))
            {
                All_data = block.data;
            }
        }
    }
}




//===================================================================================================
// PID参数初始化
//===================================================================================================
void PID_System_Init(void)
{
    All_data.PID_differential_speed_track_line.Target = 0.0f;
    All_data.PID_differential_speed_track_line.Actual = 0.0f;
    All_data.PID_differential_speed_track_line.Out = 0.0f;
    All_data.PID_differential_speed_track_line.Kp = 3.723f;
    All_data.PID_differential_speed_track_line.Ki = 0.0002f;
    All_data.PID_differential_speed_track_line.Kd = 17.33102f;
    All_data.PID_differential_speed_track_line.Error0 = 0.0f;
    All_data.PID_differential_speed_track_line.Error1 = 0.0f;
    All_data.PID_differential_speed_track_line.ErrorInt = 0.0f;
    All_data.PID_differential_speed_track_line.OutMax = 500.0f;
    All_data.PID_differential_speed_track_line.OutMin = -500.0f;

    All_data.PID_differential_speed_track_Pose.Target = 0.0f;
    All_data.PID_differential_speed_track_Pose.Actual = 0.0f;
    All_data.PID_differential_speed_track_Pose.Out = 0.0f;
    All_data.PID_differential_speed_track_Pose.Kp = 3.723f;
    All_data.PID_differential_speed_track_Pose.Ki = 0.0002f;
    All_data.PID_differential_speed_track_Pose.Kd = 17.33102f;
    All_data.PID_differential_speed_track_Pose.Error0 = 0.0f;
    All_data.PID_differential_speed_track_Pose.Error1 = 0.0f;
    All_data.PID_differential_speed_track_Pose.ErrorInt = 0.0f;
    All_data.PID_differential_speed_track_Pose.OutMax = 500.0f;
    All_data.PID_differential_speed_track_Pose.OutMin = -500.0f;
}





//===================================================================================================
// 串口3接收jy60 任务            (50ms)
//===================================================================================================
void jy60_PoseTask(void)
{
    
    if(JY60_DataReady()) 
    {
        
        JY60_ParseData();

        jy60_acc_data = JY60_GetAccData();
        // jy60_gyro_data = JY60_GetGyroData();
        jy60_angle_data = JY60_GetAngleData();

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
                    if ((Name == NULL) || (Value == NULL))
                    {
                        inFrame = 0;
                        rxIndex = 0;
                        continue;
                    }
                    
                    if (strcmp(Name, "1") == 0)
                    {
                        //float FloatValue_1 = atoi(Value);
                        float FloatValue_1 = atoi(Value);
                        Serial_Printf("slider,1,%d\r\n", FloatValue_1);
                        
                        All_data.PID_differential_speed_track_Pose.Target=FloatValue_1;
                        
                    }
                    else if (strcmp(Name, "2") == 0)
                    {
                        float FloatValue_2 = atof(Value);
                        Serial_Printf("slider,2,%f\r\n", FloatValue_2);
                        
                        All_data.PID_differential_speed_track_line.Kp=FloatValue_2;
                        
                    }
                    else if (strcmp(Name, "3") == 0)
                    {
                        float FloatValue_3 = atof(Value);
                        Serial_Printf("slider,3,%f\r\n", FloatValue_3);
                        
                        All_data.PID_differential_speed_track_line.Ki = FloatValue_3;
                        
                    }
                    else if (strcmp(Name, "4") == 0)
                    {
                        float FloatValue_4 = atof(Value);
                        Serial_Printf("slider,4,%f\r\n", FloatValue_4);
                        
                        All_data.PID_differential_speed_track_line.Kd = FloatValue_4;
                        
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
    }
}

////===================================================================================================
//// MPU6050任务            (50ms)
////===================================================================================================
//void MPU6050_PoseTask(void)
//{
//    static uint8_t dmp_read_error_reported = 0;
//    
//    MPU_Get_Accelerometer(  
//                            &mpu6050_data.ax,
//                            &mpu6050_data.ay,
//                            &mpu6050_data.az
//                                        );
//                                        
//    
//    MPU_Get_Gyroscope(      &mpu6050_data.gx,
//                            &mpu6050_data.gy,
//                            &mpu6050_data.gz
//                                        );
//                                        
//                                        
//    if (MPU6050_DMP_Get_Data(   &mpu6050_data.pitch,
//                                &mpu6050_data.roll,
//                                &mpu6050_data.yaw) != 0)
//    {
//        if (!dmp_read_error_reported)
//        {
//            dmp_read_error_reported = 1;
//        }
//        return;
//    }

//    dmp_read_error_reported = 0;
//}

//===================================================================================================
// PC13 LED任务
//===================================================================================================
void Test_PC13_LED(void)
{
    PC13_LED_Turn();
    //Serial_Printf("%c\r\n", Serial3_ReceiveByte() );
    
}

//===================================================================================================
// Read_Key 任务
//===================================================================================================
void Read_Key(void)
{
    ReadInputDataBit_GPIOB_Pin_13();
    ReadInputDataBit_GPIOB_Pin_12();
}




//===================================================================================================
// APP 任务                     (50ms)
//===================================================================================================
void APP_track_line(int16_t speed)
{
    if(speed>0)
    {
        All_data.PID_differential_speed_track_line.Actual = LightSensor_GetPos();
        PID_Update(&All_data.PID_differential_speed_track_line);
        
        Motor_Set_TIM2_ch1_PWMA(speed + All_data.PID_differential_speed_track_line.Out);
        Motor_Set_TIM2_ch2_PWMB(speed - All_data.PID_differential_speed_track_line.Out);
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
        if (jy60_angle_data != NULL)
        {
            All_data.PID_differential_speed_track_Pose.Actual = jy60_angle_data->yaw;
        }
        PID_Update(&All_data.PID_differential_speed_track_Pose);
        
        Motor_Set_TIM2_ch1_PWMA(speed + All_data.PID_differential_speed_track_Pose.Out);
        Motor_Set_TIM2_ch2_PWMB(speed - All_data.PID_differential_speed_track_Pose.Out);
     }
     else
     {
        Motor_Set_TIM2_ch1_PWMA(0);
        Motor_Set_TIM2_ch2_PWMB(0);
     }
}

void APP_track_stop(void)
{
        Motor_Set_TIM2_ch1_PWMA(0);
        Motor_Set_TIM2_ch2_PWMB(0);
}




// 菜单管理函数
void APP_menu_OLED_Display(void)
{
/*
 * 菜单修改说明：
 * 1) 修改硬件数量：改 MENU_HARDWARE_COUNT  ，并同步调整 hardware_names 项数
 * 2) 修改参数数量：改 MENU_PARAM_COUNT     ，并同步调整 param_names    每行项数
 * 3) 修改步进档位：改 MENU_STEP_COUNT      ，并同步调整 step_options   项数与默认 step_index
 */
#define MENU_LEVEL_0    0
#define MENU_LEVEL_1    1
#define MENU_LEVEL_2    2
#define MENU_LEVEL_3    3
#define MENU_LEVEL_MPU  4
#define MENU_LEVEL_MPU_2 5

#define MENU_HARDWARE_COUNT           5
#define MENU_PARAM_COUNT              5
#define MENU_STEP_COUNT               10
#define MENU_NAME_LEN                 16
#define MENU_HARDWARE_VISIBLE_COUNT   4
#define MENU_PARAM_VISIBLE_COUNT      3


    // 静态变量存储菜单状态
    static uint8_t menu_level = MENU_LEVEL_MPU_2;    // 当前菜单级别
    static uint8_t hardware_index = 0;      // 当前选择的硬件索引
    static uint8_t param_index = 0;         // 当前选择的参数索引
    static uint8_t hardware_view_start = 0; // 硬件列表窗口起始索引
    static uint8_t param_view_start = 0;    // 参数列表窗口起始索引
    static uint8_t save_request = 0;        // 退出编辑后触发一次Flash保存
    static uint8_t jy60_view_entered = 0;   // JY60页面进入标记，用于记录初始方位
    static float jy60_yaw_ref = 0.0f;       // JY60页面初始方位角
    static float param_values[MENU_HARDWARE_COUNT][MENU_PARAM_COUNT];// 各硬件各参数独立存储
    
    //===============================
    // 读取实时参数用于显示
    // 说明：每次刷新都从实际控制参数同步，避免串口改参后菜单显示滞后
    //===============================
    param_values[0][0] = RNN_state;

    param_values[1][0] = All_data.PID_differential_speed_track_line.Kp;
    param_values[1][1] = All_data.PID_differential_speed_track_line.Ki;
    param_values[1][2] = All_data.PID_differential_speed_track_line.Kd;
    param_values[1][3] = All_data.PID_differential_speed_track_line.OutMax;
    param_values[1][4] = All_data.PID_differential_speed_track_line.OutMin;

    param_values[2][0] = All_data.PID_differential_speed_track_Pose.Kp;
    param_values[2][1] = All_data.PID_differential_speed_track_Pose.Ki;
    param_values[2][2] = All_data.PID_differential_speed_track_Pose.Kd;
    param_values[2][3] = All_data.PID_differential_speed_track_Pose.OutMax;
    param_values[2][4] = All_data.PID_differential_speed_track_Pose.OutMin;

    static uint8_t step_index = 5;          // 当前步进档位索引(默认1.0)
    static uint8_t edit_param = 0;          // 是否编辑参数值
    static uint8_t edit_step = 0;           // 是否编辑步进值

    static const float step_options[MENU_STEP_COUNT]
                                         = {
                                            0.00001f,
                                            0.0001f,
                                            0.001f,
                                            0.01f,
                                            0.1f,
                                            1.0f,
                                            10.0f,
                                            100.0f,
                                            1000.0f,
                                            10000.0f
                                            };

    /* 运行时统一按索引同步当前步进，避免显示指示与实际步进不一致 */
    
    // 硬件名称
    static char hardware_names[MENU_HARDWARE_COUNT][MENU_NAME_LEN] 
    =   {   
            "RUN_state",
            "track_line",
            "track_Pose",
            "jy60_view",
            "jy60_acc"
            
        };
    
    // 参数名称
    static char param_names[MENU_HARDWARE_COUNT][MENU_PARAM_COUNT][MENU_NAME_LEN]
    =   {
            {"RUN_state", ""    , ""    , ""    ,   ""      },
            {"K_p"      , "K_i" , "K_d" , "OMax" , "OMin"   },
            {"K_p"      , "K_i" , "K_d" , "OMax" , "OMin"   }
        };

    uint8_t key12_event = Key12_state;
    uint8_t key13_event = Key13_state;
    uint8_t local_param_changed = 0;
    Key12_state = 0;
    Key13_state = 0;
    
    // 处理Key12按键
    switch (key12_event)
    {
        case Short_key: // 减小
            Ready_to_RNN = 0 ;
            if (menu_level == MENU_LEVEL_0)
            { // 0级菜单：选择硬件
                if (hardware_index > 0)
                {
                    hardware_index--;
                }
                //Ready_to_RNN = 0 ;
            } 
            else if (menu_level == MENU_LEVEL_1)
            { // 1级菜单：选择参数
                if (param_index > 0)
                {
                    param_index--;
                }
                //Ready_to_RNN = 0 ;
            } 
            else if (menu_level == MENU_LEVEL_2)
            { // 2级菜单：调节参数
                if (edit_param)
                {
                    param_values[hardware_index][param_index] -= step_options[step_index];
                    local_param_changed = 1;
                    save_request = 1;
                }
                //Ready_to_RNN = 0 ;
            } 
            else if (menu_level == MENU_LEVEL_3)
            { // 3级菜单：步进等级设置
                if (edit_step)
                {
                    if (step_index < (MENU_STEP_COUNT - 1))
                {
                        step_index++;
                    }
                }
                // Ready_to_RNN = 0 ;
            }
            break;
            
        case Long_key: // 进入
            Ready_to_RNN = 0 ;
            if (menu_level == MENU_LEVEL_0)
            { // 0级菜单：进入1级菜单
                if (hardware_index == 3)
                {
                    menu_level = MENU_LEVEL_MPU;
                }
                else if (hardware_index == 4)
                {
                    menu_level = MENU_LEVEL_MPU_2;
                }
                else
                {
                    param_index = 0; // 重置参数索引
                    param_view_start = 0;
                    menu_level = MENU_LEVEL_1;
                }
                // Ready_to_RNN = 0 ;
            } 
            else if (menu_level == MENU_LEVEL_1)
            { // 1级菜单：进入2级菜单
                edit_param = 1; // 进入参数编辑模式
                edit_step = 0;
                menu_level = MENU_LEVEL_2;
                // Ready_to_RNN = 0 ;
            } 
            else if (menu_level == MENU_LEVEL_2)
            { // 2级菜单：进入3级菜单
                if (edit_param)
                {
                    // 切换到步进编辑
                    edit_param = 0;
                    edit_step = 1;
                    menu_level = MENU_LEVEL_3;
                    
                }
                // Ready_to_RNN = 0 ;
            } 
            else if (menu_level == MENU_LEVEL_3)
            { // 3级菜单：返回2级菜单
                if (edit_step)
                {
                    edit_step = 0;
                    edit_param = 1;
                    menu_level = MENU_LEVEL_2;
                    
                }
                // Ready_to_RNN = 0 ;
            }
            break;
            
        default:
            break;
    }
    
    // 处理Key13按键
    switch (key13_event)
    {
        case Short_key: // 增大
            Ready_to_RNN = 0 ;
            if (menu_level == MENU_LEVEL_0)
            { // 0级菜单：选择硬件'
                if (hardware_index < (MENU_HARDWARE_COUNT - 1))
                {
                    hardware_index++;
                }
                // Ready_to_RNN = 0 ;
            } 
            else if (menu_level == MENU_LEVEL_1)
            { // 1级菜单：选择参数
                if (param_index < (MENU_PARAM_COUNT - 1))
                {
                    param_index++;
                }
                // Ready_to_RNN = 0 ;
            } 
            else if (menu_level == MENU_LEVEL_2)
            { // 2级菜单：调节参数
                if (edit_param)
                {
                    param_values[hardware_index][param_index] += step_options[step_index];
                    local_param_changed = 1;
                    save_request = 1;
                }
                // Ready_to_RNN = 0 ;
            } 
            else if (menu_level == MENU_LEVEL_3)
            { // 3级菜单：步进等级设置
                if (edit_step)
                {
                    if (step_index > 0)
                    {
                        step_index--;
                    }
                }
                // Ready_to_RNN = 0 ;
            }
            break;
            
        case Long_key: // 退出
            Ready_to_RNN = 0 ;
            if (menu_level == MENU_LEVEL_1)
            { // 1级菜单：返回0级菜单
                menu_level = MENU_LEVEL_0;
                if( hardware_index==0 )
                {
                    Ready_to_RNN = 1 ;
                }
                
            } 
            else if (menu_level == MENU_LEVEL_2)
            { // 2级菜单：返回1级菜单
                edit_param = 0;
                menu_level = MENU_LEVEL_1;
                save_request = 1;
                // Ready_to_RNN = 0 ;
            } 
            else if (menu_level == MENU_LEVEL_3)
            { // 3级菜单：返回2级菜单
                edit_step = 0;
                edit_param = 1;
                menu_level = MENU_LEVEL_2;
                // Ready_to_RNN = 0 ;
            }
            else if (menu_level == MENU_LEVEL_MPU)
            { // JY60显示页：返回0级菜单
                menu_level = MENU_LEVEL_0;
                jy60_view_entered = 0;
            }
            else if (menu_level == MENU_LEVEL_MPU_2)
            { // JY60加速度页：返回0级菜单
                menu_level = MENU_LEVEL_0;
            }
            break;
            
        default:
            break;
    }
    
    // 临时缓冲区用于字符串格式化
    char buffer[30];
    uint8_t step_cursor_x;

    if (step_index >= 5)
    {
        step_cursor_x = (uint8_t)(48 - (step_index - 5) * 8); // 个位到高位整数
    }
    else
    {
        step_cursor_x = (uint8_t)(64 + (4 - step_index) * 8); // 小数第一位到第五位
    }



    if (hardware_index < hardware_view_start)
    {
        hardware_view_start = hardware_index;
    }
    else if (hardware_index >= (hardware_view_start + MENU_HARDWARE_VISIBLE_COUNT))
    {
        hardware_view_start = hardware_index - MENU_HARDWARE_VISIBLE_COUNT + 1;
    }



    if (param_index < param_view_start)
    {
        param_view_start = param_index;
    }
    else if (param_index >= (param_view_start + MENU_PARAM_VISIBLE_COUNT))
    {
        param_view_start = param_index - MENU_PARAM_VISIBLE_COUNT + 1;
    }
    
    //===============================
    // 仅在菜单按键实际改参时写回控制参数
    //===============================
    if (local_param_changed)
    {
        RNN_state                                           = param_values[0][0];
        
        All_data.PID_differential_speed_track_line.Kp       = param_values[1][0];
        All_data.PID_differential_speed_track_line.Ki       = param_values[1][1];
        All_data.PID_differential_speed_track_line.Kd       = param_values[1][2];
        All_data.PID_differential_speed_track_line.OutMax   = param_values[1][3];
        All_data.PID_differential_speed_track_line.OutMin   = param_values[1][4];

        All_data.PID_differential_speed_track_Pose.Kp       = param_values[2][0];
        All_data.PID_differential_speed_track_Pose.Ki       = param_values[2][1];
        All_data.PID_differential_speed_track_Pose.Kd       = param_values[2][2];
        All_data.PID_differential_speed_track_Pose.OutMax   = param_values[2][3];
        All_data.PID_differential_speed_track_Pose.OutMin   = param_values[2][4];
    }
    

    if (save_request)
    {
        AllData_FlashSync(ALL_DATA_FLASH_SAVE);
        save_request = 0;
    }
    
    // 根据菜单级别显示不同界面
    if (menu_level == MENU_LEVEL_0)                           // 0级菜单：选择硬件
    { 
        OLED_ShowString(0, 0, "Select Hardware:", OLED_8X16);               
        
        // 显示当前窗口内的硬件选项
        for (int row = 0; row < MENU_HARDWARE_VISIBLE_COUNT; row++)
        {
            uint8_t i = hardware_view_start + row;
            if (i >= MENU_HARDWARE_COUNT) 
            {
                break;
            }

            if (hardware_names[i][0] == '\0')
                {
                sprintf(buffer, "HW%u", (unsigned int)i + 1);
            } else {
                strcpy(buffer, hardware_names[i]);
            }

            if (i == hardware_index)
                {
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
    else if (menu_level == MENU_LEVEL_1)                         // 1级菜单：选择参数
    { 
        OLED_ShowString(0, 0, "Select Parameter", OLED_8X16);
        
        // 显示当前硬件名称
        sprintf(buffer, "Dev:%s", hardware_names[hardware_index]);
        OLED_ShowString(0, 16, buffer, OLED_6X8);
        
        // 显示当前窗口内的参数
        for (int row = 0; row < MENU_PARAM_VISIBLE_COUNT; row++)
        {
            uint8_t i = param_view_start + row;
            if (i >= MENU_PARAM_COUNT)
            {
                break;
            }

            if (param_names[hardware_index][i][0] == '\0')
            {
                sprintf(buffer, "P%u", (unsigned int)i + 1);
            }
            else
            {
                strcpy(buffer, param_names[hardware_index][i]);
            }

            if (i == param_index)
            {
                // 显示">"符号
                OLED_ShowChar(5, 28 + row * 12, '>', OLED_6X8);
                // 显示参数名
                OLED_ShowString(13, 28 + row * 12, buffer, OLED_6X8);
                // 显示"="
                OLED_ShowString(40, 28 + row * 12, "=", OLED_6X8);
                // 显示参数值
                OLED_ShowFloatNum(48, 28 + row * 12, param_values[hardware_index][i], 5, 5, OLED_6X8);
            }
            else
            {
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
    else if (menu_level == MENU_LEVEL_2)                           // 2级菜单：调节参数
    { 
        // 第一行：参数名
        OLED_ShowString(0, 0, param_names[hardware_index][param_index], OLED_8X16);
        
        // 第二行：参数值
        if (edit_param) 
        {
            // 显示">"符号
            OLED_ShowChar(0, 20, '>', OLED_8X16);
            // 显示参数值
            OLED_ShowFloatNum(8, 20, param_values[hardware_index][param_index], 5, 5, OLED_8X16);
        }
        else
        {
            // 显示空格
            OLED_ShowChar(0, 20, ' ', OLED_8X16);
            // 显示参数值
            OLED_ShowFloatNum(8, 20, param_values[hardware_index][param_index], 5, 5, OLED_8X16);
        }
        if (edit_param)
        {
            // OLED_ShowChar(step_cursor_x, 36, '^', OLED_8X16);
            OLED_ReverseArea(step_cursor_x, 20, 8, 16);
        }
        
    } 
    else if (menu_level == MENU_LEVEL_3)                            // 3级菜单：步进等级设置
    {   // 第一行：参数名
        OLED_ShowString(0, 0, param_names[hardware_index][param_index], OLED_8X16);
        
        // 第二行：参数值
        OLED_ShowFloatNum(8, 20, param_values[hardware_index][param_index], 5, 5, OLED_8X16);
        
        // 第三行：仅显示步进档位光标
        if (edit_step)
        {
            OLED_ShowChar(step_cursor_x, 36, '^', OLED_8X16);
            // OLED_ReverseArea(step_cursor_x, 20, 8, 16);

        }
    }
    else if (menu_level == MENU_LEVEL_MPU)
    {
        float pitch = 0.0f;
        float roll = 0.0f;
        float yaw = 0.0f;
        float yaw_ref_rad;
        int16_t bubble_x;
        int16_t bubble_y;
        int16_t yaw_ref_x;
        int16_t yaw_ref_y;

        if (jy60_angle_data != NULL)
        {
            pitch = jy60_angle_data->pitch;
            roll = jy60_angle_data->roll;
            yaw = jy60_angle_data->yaw;
        }

        if (!jy60_view_entered)
        {
            jy60_yaw_ref = yaw;
            jy60_view_entered = 1;
        }

        OLED_ShowString(48, 0, "JY60", OLED_6X8);
        OLED_ShowString(0, 10, "P:", OLED_6X8);
        OLED_ShowFloatNum(12, 10, pitch, 2, 2, OLED_6X8);
        OLED_ShowString(0, 20, "R:", OLED_6X8);
        OLED_ShowFloatNum(12, 20, roll, 2, 2, OLED_6X8);
        OLED_ShowString(0, 30, "Y:", OLED_6X8);
        OLED_ShowFloatNum(12, 30, yaw, 2, 2, OLED_6X8);
        OLED_ShowString(0, 40, "IN_Y:", OLED_6X8);
        OLED_ShowFloatNum(24, 40, jy60_yaw_ref, 3, 1, OLED_6X8);

        OLED_DrawCircle(98, 31, 14, OLED_UNFILLED);
        OLED_DrawLine(84, 31, 112, 31);
        OLED_DrawLine(98, 17, 98, 45);

        yaw_ref_rad = (yaw - jy60_yaw_ref) * 0.0174532925f;
        yaw_ref_x = 98 + (int16_t)(sinf(yaw_ref_rad) * 11.0f);
        yaw_ref_y = 31 - (int16_t)(cosf(yaw_ref_rad) * 11.0f);
        OLED_DrawLine(98, 31, yaw_ref_x, yaw_ref_y);

        bubble_x = 98 + (int16_t)(roll * 0.5f);
        bubble_y = 31 - (int16_t)(pitch * 0.5f);

        if (bubble_x < 86) bubble_x = 86;
        if (bubble_x > 110) bubble_x = 110;
        if (bubble_y < 19) bubble_y = 19;
        if (bubble_y > 43) bubble_y = 43;

        OLED_DrawCircle((uint8_t)bubble_x, (uint8_t)bubble_y, 2, OLED_FILLED);
    }
    else if (menu_level == MENU_LEVEL_MPU_2)
    {
        float ax = 0.0f;
        float ay = 0.0f;
        float az = 0.0f;
        float z_norm;
        int16_t vec_x;
        int16_t vec_y;
        int16_t plot_y;
        int16_t prev_x;
        int16_t prev_y;
        uint8_t i;
        static float z_history[48];
        static uint8_t z_history_ready = 0;
        const int16_t xy_cx = 16;
        const int16_t xy_cy = 30;
        const int16_t xy_r = 12;
        const int16_t plot_x = 34;
        const int16_t plot_y_top = 10;
        const int16_t plot_w = 92;
        const int16_t plot_h = 44;
        const int16_t plot_y_mid = plot_y_top + plot_h / 2;

        if (jy60_acc_data != NULL)
        {
            ax = jy60_acc_data->ax;
            ay = jy60_acc_data->ay;
            az = jy60_acc_data->az;
        }

        if (!z_history_ready)
        {
            for (i = 0; i < 48; i++)
            {
                z_history[i] = az;
            }
            z_history_ready = 1;
        }

        for (i = 0; i < 47; i++)
        {
            z_history[i] = z_history[i + 1];
        }
        z_history[47] = az;

        OLED_ShowString(30, 0, "ACC XY/Z", OLED_6X8);

        OLED_DrawCircle(xy_cx, xy_cy, (uint8_t)xy_r, OLED_UNFILLED);
        OLED_DrawLine(xy_cx - xy_r, xy_cy, xy_cx + xy_r, xy_cy);
        OLED_DrawLine(xy_cx, xy_cy - xy_r, xy_cx, xy_cy + xy_r);

        vec_x = xy_cx + (int16_t)(ay * 4.0f);
        vec_y = xy_cy - (int16_t)(ax * 4.0f);
        if (vec_x < (xy_cx - xy_r + 1)) vec_x = xy_cx - xy_r + 1;
        if (vec_x > (xy_cx + xy_r - 1)) vec_x = xy_cx + xy_r - 1;
        if (vec_y < (xy_cy - xy_r + 1)) vec_y = xy_cy - xy_r + 1;
        if (vec_y > (xy_cy + xy_r - 1)) vec_y = xy_cy + xy_r - 1;

        OLED_DrawLine(xy_cx, xy_cy, vec_x, vec_y);
        OLED_DrawCircle((uint8_t)vec_x, (uint8_t)vec_y, 2, OLED_FILLED);

        OLED_DrawRectangle(plot_x, plot_y_top, (uint8_t)plot_w, (uint8_t)plot_h, OLED_UNFILLED);
        OLED_DrawLine(plot_x + 1, plot_y_mid, plot_x + plot_w - 2, plot_y_mid);

        prev_x = plot_x + 1;
        z_norm = (z_history[0] - 9.8f) / 20.0f;
        if (z_norm > 1.0f) z_norm = 1.0f;
        if (z_norm < -1.0f) z_norm = -1.0f;
        prev_y = plot_y_mid - (int16_t)(z_norm * ((plot_h - 4) / 2.0f));

        for (i = 1; i < 48; i++)
        {
            int16_t cur_x = plot_x + 1 + (int16_t)((i * (plot_w - 3)) / 47);
            z_norm = (z_history[i] - 9.8f) / 20.0f;
            if (z_norm > 1.0f) z_norm = 1.0f;
            if (z_norm < -1.0f) z_norm = -1.0f;
            plot_y = plot_y_mid - (int16_t)(z_norm * ((plot_h - 4) / 2.0f));
            OLED_DrawLine(prev_x, prev_y, cur_x, plot_y);
            prev_x = cur_x;
            prev_y = plot_y;
        }

        OLED_ShowFloatNum(0, 48, az, 1, 2, OLED_6X8);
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
    OLED_ShowFloatNum(0,0, jy60_angle_data->pitch, 2, 2, OLED_6X8);
//--------------
OLED_Update();//
//--------------

    switch (RNN_state)
    {
        case RNN_state_stop:
            APP_track_stop();
            break;

        case RNN_state_track_line:
            if(1==Ready_to_RNN)
            {
                APP_track_line(500);
            }
            else
            {
                APP_track_stop();
            }
            break;
           
        case RNN_state_track_Pose:
            if (1==Ready_to_RNN)
            {
                APP_track_Pose(500);
            }
            else
            {
                APP_track_stop();
            }
            break;
            
        default:
                
                break;
    }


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
//    MPU6050_Init();
//    MPU6050_DMP_Init();
    
    Serial_Init();
//    Serial2_Init();
    Serial3_Init();
    
    JY60_Init();
    
    TIM2_PWM_Init();
    Motor_Init();
    //PID_System_Init();
    LightSensor_Init();
    
    AllData_FlashSync(ALL_DATA_FLASH_LOAD);    //从falsh读取参数
    
    
//    Encoder1_TIM3_Init();           OLED_ShowNum(0, 3, 8, 2, OLED_8X16);OLED_Update();
//    Encoder2_TIM4_Init();           OLED_ShowNum(0, 3, 9, 2, OLED_8X16);OLED_Update();
//    MPU6050_Init();                 OLED_ShowNum(0, 3, 3, 2, OLED_8X16);OLED_Update();
//    MPU6050_DMP_Init();             OLED_ShowNum(0, 3, 4, 2, OLED_8X16);OLED_Update();

//===================================================================================================
//systick 调度器                                (0->1->2->14)
//=============|函数====================|周期===|优先级=|============================================

//    SCH_AddTask(jy60_PoseTask           ,10     ,7      );
    SCH_AddTask(Serial_ProcessRxData    ,10     ,8      );
    SCH_AddTask(APP                     ,20     ,9      );
    SCH_AddTask(Test_PC13_LED           ,20     ,10     ); 
    SCH_AddTask(Read_Key                ,1      ,7      );
    SCH_AddTask(jy60_PoseTask           ,5      ,7      );

//===================================================================================================

    while(1)
    {
        
        //启动调度器=================
        SCH_Dispatch();
        //__WFI();
        //===========================
        
    }
}






















