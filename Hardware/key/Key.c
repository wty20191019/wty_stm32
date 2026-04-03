#include "key.h"                  // Device header


// 常量定义
#define DEBOUNCE_COUNT_THRESHOLD    10                                  // 消抖阈值
#define LONG_PRESS_THRESHOLD        DEBOUNCE_COUNT_THRESHOLD*3          // 长按阈值
#define KEY_PRESSED_LEVEL           0                                   // 上拉输入时，按下为低电平
#define KEY_RELEASED_LEVEL          1                                   // 上拉输入时，松开为高电平

uint8_t Key12_state = 0;
uint8_t Key13_state = 0;

           
void Key_Init(void)
{
    /*开启时钟*/
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB, ENABLE);        //开启GPIOB的时钟
    
    /*GPIO初始化：上拉输入，按下为低电平*/
    GPIO_InitTypeDef GPIO_InitStructure;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU;
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_12 | GPIO_Pin_13;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOB, &GPIO_InitStructure);                        
}

void ReadInputDataBit_GPIOB_Pin_12(void)
{
    typedef enum {
        KEY_STATE_RELEASED = 0,
        KEY_STATE_DEBOUNCE,
        KEY_STATE_PRESSED,
        KEY_STATE_LONG_PRESS
    } KeyState;

    static uint8_t debounce_count = 0;
    static uint16_t press_duration = 0;
    static KeyState key_state = KEY_STATE_RELEASED;
    static uint8_t last_pin_state = KEY_RELEASED_LEVEL;

    uint8_t current_pin_state = GPIO_ReadInputDataBit(GPIOB, GPIO_Pin_12);
    uint8_t key_result = 0; // 0=无动作，1=短按，2=长按

    switch (key_state)
    {
        case KEY_STATE_RELEASED:
            if (current_pin_state == KEY_PRESSED_LEVEL && last_pin_state == KEY_RELEASED_LEVEL)
            {
                key_state = KEY_STATE_DEBOUNCE;
                debounce_count = 0;
                press_duration = 0;
            }
            break;

        case KEY_STATE_DEBOUNCE:
            if (current_pin_state == KEY_PRESSED_LEVEL)
            {
                debounce_count++;
                if (debounce_count >= DEBOUNCE_COUNT_THRESHOLD)
                {
                    key_state = KEY_STATE_PRESSED;
                }
            }
            else
            {
                key_state = KEY_STATE_RELEASED;
            }
            break;

        case KEY_STATE_PRESSED:
            if (current_pin_state == KEY_PRESSED_LEVEL)
            {
                press_duration++;
                if (press_duration >= LONG_PRESS_THRESHOLD)
                {
                    key_state = KEY_STATE_LONG_PRESS;
                    key_result = 2;
                }
            }
            else
            {
                if (press_duration < LONG_PRESS_THRESHOLD)
                {
                    key_result = 1;
                }
                key_state = KEY_STATE_RELEASED;
                debounce_count = 0;
                press_duration = 0;
            }
            break;

        case KEY_STATE_LONG_PRESS:
            if (current_pin_state == KEY_RELEASED_LEVEL)
            {
                key_state = KEY_STATE_RELEASED;
                debounce_count = 0;
                press_duration = 0;
            }
            break;

        default:
            key_state = KEY_STATE_RELEASED;
            debounce_count = 0;
            press_duration = 0;
            break;
    }

    last_pin_state = current_pin_state;
    Key12_state = key_result;
}

void ReadInputDataBit_GPIOB_Pin_13(void)
{
    typedef enum {
        KEY_STATE_RELEASED = 0,
        KEY_STATE_DEBOUNCE,
        KEY_STATE_PRESSED,
        KEY_STATE_LONG_PRESS
    } KeyState;

    static uint8_t debounce_count = 0;
    static uint16_t press_duration = 0;
    static KeyState key_state = KEY_STATE_RELEASED;
    static uint8_t last_pin_state = KEY_RELEASED_LEVEL;

    uint8_t current_pin_state = GPIO_ReadInputDataBit(GPIOB, GPIO_Pin_13);
    uint8_t key_result = 0; // 0=无动作，1=短按，2=长按

    switch (key_state)
    {
        case KEY_STATE_RELEASED:
            if (current_pin_state == KEY_PRESSED_LEVEL && last_pin_state == KEY_RELEASED_LEVEL)
            {
                key_state = KEY_STATE_DEBOUNCE;
                debounce_count = 0;
                press_duration = 0;
            }
            break;

        case KEY_STATE_DEBOUNCE:
            if (current_pin_state == KEY_PRESSED_LEVEL)
            {
                debounce_count++;
                if (debounce_count >= DEBOUNCE_COUNT_THRESHOLD)
                {
                    key_state = KEY_STATE_PRESSED;
                }
            }
            else
            {
                key_state = KEY_STATE_RELEASED;
            }
            break;

        case KEY_STATE_PRESSED:
            if (current_pin_state == KEY_PRESSED_LEVEL)
            {
                press_duration++;
                if (press_duration >= LONG_PRESS_THRESHOLD)
                {
                    key_state = KEY_STATE_LONG_PRESS;
                    key_result = 2;
                }
            }
            else
            {
                if (press_duration < LONG_PRESS_THRESHOLD)
                {
                    key_result = 1;
                }
                key_state = KEY_STATE_RELEASED;
                debounce_count = 0;
                press_duration = 0;
            }
            break;

        case KEY_STATE_LONG_PRESS:
            if (current_pin_state == KEY_RELEASED_LEVEL)
            {
                key_state = KEY_STATE_RELEASED;
                debounce_count = 0;
                press_duration = 0;
            }
            break;

        default:
            key_state = KEY_STATE_RELEASED;
            debounce_count = 0;
            press_duration = 0;
            break;
    }

    last_pin_state = current_pin_state;
    Key13_state = key_result;
}



