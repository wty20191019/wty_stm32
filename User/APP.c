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
// Global state
//===================================================================================================

uint8_t RunState_APP_track_line = 0;
uint8_t RunState_APP_track_Pose = 0;
uint8_t keyState_key12 = 0;
uint8_t keyState_key13 = 0;


typedef enum 
{
    RNN_state_stop = 0,
    RNN_state_track_line,
    RNN_state_track_Pose,
} RNN_state_t;

RNN_state_t RNN_state = RNN_state_stop;

int16_t Ready_to_RNN = 0 ;


uint8_t     rxBuffer[64];
uint8_t     inFrame;
uint16_t    rxIndex;

int16_t LH ;
int16_t LV ;
int16_t RH ;
int16_t RV ;

JY60_AngleData_t* JY60_angle ;

int16_t recv_Yaw;
int16_t recv_Pitch; 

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
// PID init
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
// JY60 pose task (periodic)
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
// Serial frame parser task
//===================================================================================================
void Serial_ProcessRxData(void)
{
    static uint8_t  rxBuffer[128];
    static uint16_t rxIndex = 0;
    static uint8_t  inFrame = 0;
    
    while(Serial_Available() > 0)
    {
        uint8_t ucRxData = Serial_ReceiveByte();
        
        if(ucRxData == '[')
        {
            inFrame = 1;
            rxIndex = 0;
            continue;
        }
        else if (ucRxData == ']')
        {
            if (inFrame && rxIndex > 0)
            {
                rxBuffer[rxIndex] = '\0';
                
                Serial_Printf("[%s]\r\n", rxBuffer);
                //Serial3_Printf("[%s]\r\n", rxBuffer);
                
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
        else if (inFrame && rxIndex < (sizeof(rxBuffer) - 1))
        {
            rxBuffer[rxIndex++] = ucRxData;
        }
    }
}


//===================================================================================================
// PC13 LED test task
//===================================================================================================
void Test_PC13_LED(void)
{
    PC13_LED_Turn();
    //Serial_Printf("%c\r\n", Serial3_ReceiveByte() );
    
}

//===================================================================================================
// Key scan task
//===================================================================================================
void Read_Key(void)
{
    ReadInputDataBit_GPIOB_Pin_13();
    ReadInputDataBit_GPIOB_Pin_12();
}




//===================================================================================================
// Motion control helpers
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
        All_data.PID_differential_speed_track_Pose.Actual = JY60_angle->yaw;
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




void APP_menu_OLED_Display(void)
{
/* Menu configuration notes */
#define MENU_LEVEL_HARDWARE_SELECT    0
#define MENU_LEVEL_PARAM_SELECT       1
#define MENU_LEVEL_PARAM_EDIT         2
#define MENU_LEVEL_STEP_EDIT          3

#define MENU_HARDWARE_COUNT           3
#define MENU_PARAM_COUNT              5
#define MENU_STEP_COUNT               10
#define MENU_NAME_LEN                 16
#define MENU_HARDWARE_VISIBLE_COUNT   4
#define MENU_PARAM_VISIBLE_COUNT      3


    static uint8_t menu_level = MENU_LEVEL_HARDWARE_SELECT;
    static uint8_t hardware_index = 0;
    static uint8_t param_index = 0;
    static uint8_t hardware_view_start = 0;
    static uint8_t param_view_start = 0;
    static uint8_t save_request = 0;
    static float param_values[MENU_HARDWARE_COUNT][MENU_PARAM_COUNT];
    static uint8_t menu_inited = 0;

    if (menu_inited == 0)
    {   
        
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

        menu_inited = 1;
    }

    static uint8_t step_index = 5;
    static uint8_t edit_param = 0;
    static uint8_t edit_step = 0;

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

    /* Step value table for parameter editing */
    
    static char hardware_names[MENU_HARDWARE_COUNT][MENU_NAME_LEN] 
    =   {   
            "RUN_state",
            "track_line",
            "track_Pose"
            
        };
    
    static char param_names[MENU_HARDWARE_COUNT][MENU_PARAM_COUNT][MENU_NAME_LEN]
    =   {
            {"RUN_state", ""    , ""    , ""    ,   ""      },
            {"K_p"      , "K_i" , "K_d" , "OMax" , "OMin"   },
            {"K_p"      , "K_i" , "K_d" , "OMax" , "OMin"   }
        };

    uint8_t key12_event = Key12_state;
    uint8_t key13_event = Key13_state;
    Key12_state = 0;
    Key13_state = 0;
    
    switch (key12_event)
    {
        case 1:
            if (menu_level == MENU_LEVEL_HARDWARE_SELECT)
                {
                if (hardware_index > 0)
                {
                    hardware_index--;
                }
            } 
            else if (menu_level == MENU_LEVEL_PARAM_SELECT)
                {
                if (param_index > 0)
                {
                    param_index--;
                }
            } 
            else if (menu_level == MENU_LEVEL_PARAM_EDIT)
                {
                if (edit_param)
                {
                    param_values[hardware_index][param_index] -= step_options[step_index];
                    save_request = 1;
                }
            } 
            else if (menu_level == MENU_LEVEL_STEP_EDIT)
                {
                if (edit_step)
                {
                    if (step_index < (MENU_STEP_COUNT - 1))
                {
                        step_index++;
                    }
                }
            }
            break;
            
        case 2:
            if (menu_level == MENU_LEVEL_HARDWARE_SELECT)
                {
                param_index = 0;
                param_view_start = 0;
                menu_level = MENU_LEVEL_PARAM_SELECT;
                Ready_to_RNN = 0 ;
            } 
            else if (menu_level == MENU_LEVEL_PARAM_SELECT)
                {
                edit_param = 1;
                edit_step = 0;
                menu_level = MENU_LEVEL_PARAM_EDIT;
                Ready_to_RNN = 0 ;
            } 
            else if (menu_level == MENU_LEVEL_PARAM_EDIT)
                {
                if (edit_param)
                {
                    edit_param = 0;
                    edit_step = 1;
                    menu_level = MENU_LEVEL_STEP_EDIT;
                    Ready_to_RNN = 0 ;
                }
            } 
            else if (menu_level == MENU_LEVEL_STEP_EDIT)
                {
                if (edit_step)
                {
                    edit_step = 0;
                    edit_param = 1;
                    menu_level = MENU_LEVEL_PARAM_EDIT;
                    Ready_to_RNN = 0 ;
                }
            }
            break;
            
        default:
            break;
    }
    
    switch (key13_event)
    {
        case 1:
            if (menu_level == MENU_LEVEL_HARDWARE_SELECT)
                {
                if (hardware_index < (MENU_HARDWARE_COUNT - 1))
                {
                    hardware_index++;
                }
            } 
            else if (menu_level == MENU_LEVEL_PARAM_SELECT)
                {
                if (param_index < (MENU_PARAM_COUNT - 1))
                {
                    param_index++;
                }
            } 
            else if (menu_level == MENU_LEVEL_PARAM_EDIT)
                {
                if (edit_param)
                {
                    param_values[hardware_index][param_index] += step_options[step_index];
                    save_request = 1;
                }
            } 
            else if (menu_level == MENU_LEVEL_STEP_EDIT)
                {
                if (edit_step)
                {
                    if (step_index > 0)
                {
                        step_index--;
                    }
                }
            }
            break;
            
        case 2:
            if (menu_level == MENU_LEVEL_PARAM_SELECT)
                {
                menu_level = MENU_LEVEL_HARDWARE_SELECT;
                Ready_to_RNN = 1 ;
            } 
            else if (menu_level == MENU_LEVEL_PARAM_EDIT)
                {
                edit_param = 0;
                menu_level = MENU_LEVEL_PARAM_SELECT;
                save_request = 1;
                Ready_to_RNN = 0 ;
            } 
            else if (menu_level == MENU_LEVEL_STEP_EDIT)
                {
                edit_step = 0;
                edit_param = 1;
                menu_level = MENU_LEVEL_PARAM_EDIT;
                Ready_to_RNN = 0 ;
            }
            break;
            
        default:
            break;
    }
    
    char buffer[30];
    uint8_t step_cursor_x;

    if (step_index >= 5)
    {
        step_cursor_x = (uint8_t)(48 - (step_index - 5) * 8);
    }
    else
    {
        step_cursor_x = (uint8_t)(64 + (4 - step_index) * 8);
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
    

    if (save_request)
    {
        AllData_FlashSync(ALL_DATA_FLASH_SAVE);
        save_request = 0;
    }
    
    if (menu_level == MENU_LEVEL_HARDWARE_SELECT)
    { 
        OLED_ShowString(0, 0, "Select Hardware:", OLED_8X16);               
        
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
                OLED_ShowChar(5, 16 + row * 12, '>', OLED_6X8);
                OLED_ShowString(13, 16 + row * 12, buffer, OLED_6X8);
            } else {
                OLED_ShowChar(5, 16 + row * 12, ' ', OLED_6X8);
                OLED_ShowString(13, 16 + row * 12, buffer, OLED_6X8);
            }
        }
    } 
    else if (menu_level == MENU_LEVEL_PARAM_SELECT)
    { 
        OLED_ShowString(0, 0, "Select Parameter", OLED_8X16);
        
        sprintf(buffer, "Dev:%s", hardware_names[hardware_index]);
        OLED_ShowString(0, 16, buffer, OLED_6X8);
        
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
                OLED_ShowChar(5, 28 + row * 12, '>', OLED_6X8);
                OLED_ShowString(13, 28 + row * 12, buffer, OLED_6X8);
                OLED_ShowString(40, 28 + row * 12, "=", OLED_6X8);
                OLED_ShowFloatNum(48, 28 + row * 12, param_values[hardware_index][i], 5, 5, OLED_6X8);
            }
            else
            {
                OLED_ShowChar(5, 28 + row * 12, ' ', OLED_6X8);
                OLED_ShowString(13, 28 + row * 12, buffer, OLED_6X8);
                OLED_ShowString(40, 28 + row * 12, "=", OLED_6X8);
                OLED_ShowFloatNum(48, 28 + row * 12, param_values[hardware_index][i], 5, 5, OLED_6X8);
            }
        }
    } 
    else if (menu_level == MENU_LEVEL_PARAM_EDIT)
    { 
        OLED_ShowString(0, 0, param_names[hardware_index][param_index], OLED_8X16);
        
        if (edit_param) 
        {
            OLED_ShowChar(0, 20, '>', OLED_8X16);
            OLED_ShowFloatNum(8, 20, param_values[hardware_index][param_index], 5, 5, OLED_8X16);
        }
        else
        {
            OLED_ShowChar(0, 20, ' ', OLED_8X16);
            OLED_ShowFloatNum(8, 20, param_values[hardware_index][param_index], 5, 5, OLED_8X16);
        }
        if (edit_param)
        {
            // OLED_ShowChar(step_cursor_x, 36, '^', OLED_8X16);
            OLED_ReverseArea(step_cursor_x, 20, 8, 16);
        }
        
    } 
    else if (menu_level == MENU_LEVEL_STEP_EDIT)
    {
        OLED_ShowString(0, 0, param_names[hardware_index][param_index], OLED_8X16);
        
        OLED_ShowFloatNum(8, 20, param_values[hardware_index][param_index], 5, 5, OLED_8X16);
        
        if (edit_step)
        {
            OLED_ShowChar(step_cursor_x, 36, '^', OLED_8X16);
            // OLED_ReverseArea(step_cursor_x, 20, 8, 16);

        }
    }
}
    

void APP_OLED_Display(void)
{
    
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

    switch (RNN_state)
    {
        case RNN_state_stop:
            APP_track_stop();
            break;


        case RNN_state_track_line:
            if(Ready_to_RNN)
            {
                APP_track_line(500);
            }
            break;
           

        case RNN_state_track_Pose:
                if (Ready_to_RNN)
                {
                    APP_track_Pose(500);
                }
                break;
            
        default:
                
                break;
    }


}


