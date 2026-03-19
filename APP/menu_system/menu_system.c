#include "menu_system.h"
#include "key.h"
#include <string.h>
#include "OLED.h" 

// 显示参数
#define OLED_WIDTH 128
#define OLED_HEIGHT 64
#define LINE_HEIGHT 12
#define MAX_VISIBLE_ITEMS 5
#define TEXT_OFFSET_X 5
#define SCROLLBAR_WIDTH 3
#define VALUE_OFFSET_X 90

// 菜单状态变量
static const MenuItem* current_menu = NULL;      // 当前菜单
static int8_t current_index = 0;                 // 当前选中项索引
static MenuState menu_state = MENU_STATE_BROWSE; // 当前状态
static uint8_t refresh_needed = 1;              // 需要刷新显示标志
static uint8_t blink_counter = 0;                // 闪烁计数器（用于编辑模式）
static uint8_t blink_state = 0;                  // 闪烁状态

// 示例回调函数
static void Action_SaveSettings(void);
static void Action_Reboot(void);
static void Action_ShowVersion(void);

// 子菜单定义
static MenuItem settings_menu[4];
static MenuItem system_menu[4];

// 主菜单定义
static MenuItem main_menu[5];

// 初始化菜单项
static void Menu_InitItems(void) {
    // 初始化主菜单
    main_menu[0] = (MenuItem){"Start Test",  MENU_TYPE_ACTION, 0, 0, 0, 0, NULL, NULL, NULL, 0};
    main_menu[1] = (MenuItem){"Settings",    MENU_TYPE_PAGE, 0, 0, 0, 0, NULL, NULL, settings_menu, 4};
    main_menu[2] = (MenuItem){"System",      MENU_TYPE_PAGE, 0, 0, 0, 0, NULL, NULL, system_menu, 3};
    main_menu[3] = (MenuItem){"WiFi",        MENU_TYPE_TOGGLE, 0, 0, 1, 0, NULL, NULL, NULL, 0};
    main_menu[4] = (MenuItem){"Brightness",  MENU_TYPE_VALUE, 50, 0, 100, 1, NULL, NULL, NULL, 0};
    
    // 初始化设置菜单
    settings_menu[0] = (MenuItem){"Brightness",  MENU_TYPE_VALUE, 50, 0, 100, 5, NULL, main_menu + 1, NULL, 0};
    settings_menu[1] = (MenuItem){"Contrast",    MENU_TYPE_VALUE, 75, 0, 100, 5, NULL, main_menu + 1, NULL, 0};
    settings_menu[2] = (MenuItem){"Backlight",   MENU_TYPE_TOGGLE, 1, 0, 1, 0, NULL, main_menu + 1, NULL, 0};
    settings_menu[3] = (MenuItem){"Save & Back", MENU_TYPE_ACTION, 0, 0, 0, 0, Action_SaveSettings, main_menu + 1, NULL, 0};
    
    // 初始化系统菜单
    system_menu[0] = (MenuItem){"Reboot",      MENU_TYPE_ACTION, 0, 0, 0, 0, Action_Reboot, main_menu + 2, NULL, 0};
    system_menu[1] = (MenuItem){"Version",     MENU_TYPE_ACTION, 0, 0, 0, 0, Action_ShowVersion, main_menu + 2, NULL, 0};
    system_menu[2] = (MenuItem){"Factory Reset", MENU_TYPE_ACTION, 0, 0, 0, 0, NULL, main_menu + 2, NULL, 0};
    system_menu[3] = (MenuItem){"Back",        MENU_TYPE_PAGE, 0, 0, 0, 0, NULL, main_menu + 2, main_menu, 5};
    
    // 设置父菜单
    for (int i = 0; i < 5; i++) {
        if (main_menu[i].type == MENU_TYPE_PAGE) {
            if (i == 1) { // Settings
                for (int j = 0; j < 4; j++) {
                    settings_menu[j].parent = &main_menu[i];
                }
            } else if (i == 2) { // System
                for (int j = 0; j < 4; j++) {
                    system_menu[j].parent = &main_menu[i];
                }
            }
        }
    }
}

// 根菜单
static MenuItem root_menu = {
    "Main Menu", 
    MENU_TYPE_PAGE, 
    0, 0, 0, 0, 
    NULL, 
    NULL, 
    main_menu, 
    5
};

// 初始化菜单系统
void Menu_Init(void) {
    // 初始化菜单项
    Menu_InitItems();
    
    current_menu = &root_menu;
    current_index = 0;
    menu_state = MENU_STATE_BROWSE;
    refresh_needed = 1;
    blink_counter = 0;
    blink_state = 0;
    
    // 初始化按键
    Key_Init();
    OLED_Clear();
}

// 设置根菜单
void Menu_SetRoot(const MenuItem* root_menu) {
    current_menu = root_menu;
    current_index = 0;
    menu_state = MENU_STATE_BROWSE;
    refresh_needed = 1;
}

// 获取当前选中项
const MenuItem* Menu_GetCurrentItem(void) {
    if (current_menu && current_menu->children && 
        current_index < current_menu->children_count) {
        return &current_menu->children[current_index];
    }
    return NULL;
}

// 绘制菜单项
static void Menu_DrawItem(uint8_t line, const MenuItem* item, uint8_t is_selected, uint8_t is_editing) {
    uint8_t y = line * LINE_HEIGHT;
    
    // 清除该行区域
    OLED_ClearArea(0, y, OLED_WIDTH, LINE_HEIGHT);
    
    // 绘制选择指示器
    if (is_selected) {
        if (is_editing && (blink_state == 0)) {
            // 编辑模式下闪烁
            OLED_DrawRectangle(0, y, 3, LINE_HEIGHT - 1, 0);
        } else {
            OLED_DrawRectangle(0, y, 3, LINE_HEIGHT - 1, 1);
        }
    }
    
    // 绘制文本
    OLED_ShowString(TEXT_OFFSET_X, y, (char*)item->text, 12);
    
    // 根据类型绘制右侧内容
    switch (item->type) {
        case MENU_TYPE_PAGE:
            OLED_ShowString(VALUE_OFFSET_X, y, ">", 12);
            break;
            
        case MENU_TYPE_TOGGLE:
            OLED_ShowString(VALUE_OFFSET_X, y, item->value ? "ON " : "OFF", 12);
            break;
            
        case MENU_TYPE_VALUE:
            if (is_selected && is_editing && (blink_state == 0)) {
                // 编辑模式下闪烁显示数值
                OLED_ClearArea(VALUE_OFFSET_X, y, 30, LINE_HEIGHT);
            } else {
                OLED_ShowNum(VALUE_OFFSET_X, y, item->value, 3, 12);
            }
            break;
            
        case MENU_TYPE_ACTION:
            OLED_ShowString(VALUE_OFFSET_X, y, "OK", 12);
            break;
            
        default:
            break;
    }
}

// 绘制滚动条
static void Menu_DrawScrollbar(void) {
    if (!current_menu || current_menu->children_count <= MAX_VISIBLE_ITEMS) {
        return;
    }
    
    uint8_t total_items = current_menu->children_count;
    uint8_t visible_items = MAX_VISIBLE_ITEMS;
    uint8_t bar_height = (visible_items * OLED_HEIGHT) / total_items;
    uint8_t bar_pos = (current_index * OLED_HEIGHT) / total_items;
    
    // 绘制滚动条背景
    OLED_DrawRectangle(OLED_WIDTH - SCROLLBAR_WIDTH, 0, 
                      SCROLLBAR_WIDTH, OLED_HEIGHT, 0);
    
    // 绘制滚动条滑块
    OLED_DrawRectangle(OLED_WIDTH - SCROLLBAR_WIDTH, bar_pos, 
                      SCROLLBAR_WIDTH, bar_height, 1);
}

// 刷新整个菜单显示
static void Menu_RefreshDisplay(void) {
    if (!current_menu || !current_menu->children) return;
    
    // 清除屏幕
    OLED_Clear();
    
    // 绘制菜单标题
    if (current_menu->text) {
        OLED_ShowString(0, 0, (char*)current_menu->text, 12);
        // 修正：OLED_DrawLine只有4个参数
        OLED_DrawLine(0, 11, OLED_WIDTH, 11);
    }
    
    // 计算显示范围
    uint8_t start_idx = 0;
    uint8_t display_line = 1;  // 从第1行开始显示菜单项
    
    if (current_menu->children_count > MAX_VISIBLE_ITEMS) {
        if (current_index >= MAX_VISIBLE_ITEMS) {
            start_idx = current_index - MAX_VISIBLE_ITEMS + 1;
        }
    }
    
    // 绘制可见项
    for (uint8_t i = 0; i < MAX_VISIBLE_ITEMS; i++) {
        uint8_t actual_idx = start_idx + i;
        if (actual_idx < current_menu->children_count) {
            const MenuItem* item = &current_menu->children[actual_idx];
            uint8_t is_selected = (actual_idx == current_index);
            uint8_t is_editing = is_selected && (menu_state == MENU_STATE_EDIT);
            
            Menu_DrawItem(display_line + i, item, is_selected, is_editing);
        }
    }
    
    // 绘制滚动条
    Menu_DrawScrollbar();
    
    // 更新OLED显示
    OLED_Update();
    
    refresh_needed = 0;
}

// 处理浏览模式下的按键
static void Menu_HandleBrowseMode(void) {
    uint8_t key_up = ReadInputDataBit_GPIOB_Pin_12();
    uint8_t key_ok = ReadInputDataBit_GPIOB_Pin_13();
    const MenuItem* item = Menu_GetCurrentItem();
    
    if (!item) return;
    
    // 处理上下导航键
    if (key_up == KEY_SHORT) {  // 短按：向下
        if (current_index < current_menu->children_count - 1) {
            current_index++;
            refresh_needed = 1;
        }
    } 
    else if (key_up == KEY_LONG) {  // 长按：向上
        if (current_index > 0) {
            current_index--;
            refresh_needed = 1;
        }
    }
    
    // 处理确认键
    if (key_ok == KEY_SHORT) {  // 短按：确认/进入
        switch (item->type) {
            case MENU_TYPE_PAGE:
                if (item->children && item->children_count > 0) {
                    // 进入子菜单
                    current_menu = item;
                    current_index = 0;
                    refresh_needed = 1;
                }
                break;
                
            case MENU_TYPE_ACTION:
                if (item->action) {
                    // 暂时移除const限定来执行回调
                    MenuItem* non_const_item = (MenuItem*)item;
                    if (non_const_item->action) {
                        non_const_item->action();
                    }
                }
                refresh_needed = 1;
                break;
                
            case MENU_TYPE_TOGGLE:
                // 切换开关状态
                {
                    MenuItem* non_const_item = (MenuItem*)item;
                    non_const_item->value = !non_const_item->value;
                }
                refresh_needed = 1;
                break;
                
            case MENU_TYPE_VALUE:
                // 进入数值编辑模式
                menu_state = MENU_STATE_EDIT;
                blink_counter = 0;
                blink_state = 0;
                refresh_needed = 1;
                break;
                
            default:
                break;
        }
    } 
    else if (key_ok == KEY_LONG) {  // 长按：返回
        if (current_menu->parent) {
            // 找到当前菜单在父菜单中的索引
            for (uint8_t i = 0; i < current_menu->parent->children_count; i++) {
                if (&current_menu->parent->children[i] == current_menu) {
                    current_index = i;
                    break;
                }
            }
            current_menu = current_menu->parent;
            refresh_needed = 1;
        }
    }
}

// 处理编辑模式下的按键
static void Menu_HandleEditMode(void) {
    uint8_t key_up = ReadInputDataBit_GPIOB_Pin_12();
    uint8_t key_ok = ReadInputDataBit_GPIOB_Pin_13();
    MenuItem* item = (MenuItem*)Menu_GetCurrentItem();
    
    if (!item) return;
    
    // 处理数值增减
    if (key_up == KEY_SHORT) {  // 短按：增加
        if (item->value < item->max) {
            item->value += item->step;
            if (item->value > item->max) item->value = item->max;
            refresh_needed = 1;
        }
    } 
    else if (key_up == KEY_LONG) {  // 长按：快速增加
        int16_t new_value = item->value + (item->step * 5);
        if (new_value <= item->max) {
            item->value = new_value;
        } else {
            item->value = item->max;
        }
        refresh_needed = 1;
    }
    
    // 处理确认键
    if (key_ok == KEY_SHORT) {  // 短按：确认修改
        menu_state = MENU_STATE_BROWSE;
        refresh_needed = 1;
    } 
    else if (key_ok == KEY_LONG) {  // 长按：取消修改
        // 恢复原始值（这里需要保存原始值，简化处理）
        menu_state = MENU_STATE_BROWSE;
        refresh_needed = 1;
    }
}

// 处理闪烁效果
static void Menu_HandleBlink(void) {
    if (menu_state == MENU_STATE_EDIT) {
        blink_counter++;
        if (blink_counter >= 5) {  // 每5次调用切换一次状态
            blink_counter = 0;
            blink_state = !blink_state;
            refresh_needed = 1;
        }
    }
}

// 菜单系统主更新函数
void Menu_Update(void) {
    // 处理闪烁效果
    Menu_HandleBlink();
    
    // 根据当前状态处理按键
    if (menu_state == MENU_STATE_BROWSE) {
        Menu_HandleBrowseMode();
    } else {
        Menu_HandleEditMode();
    }
    
    // 如果需要刷新显示
    if (refresh_needed) {
        Menu_RefreshDisplay();
    }
}

// 示例回调函数实现
static void Action_SaveSettings(void) {
    OLED_Clear();
    OLED_ShowString(20, 20, "Settings Saved!", 16);
    OLED_Update();
    

    refresh_needed = 1;
}

static void Action_Reboot(void) {
    OLED_Clear();
    OLED_ShowString(20, 20, "Rebooting...", 16);
    OLED_Update();
    

    // 这里应该执行系统复位
    // NVIC_SystemReset();
}

static void Action_ShowVersion(void) {
    OLED_Clear();
    OLED_ShowString(20, 20, "Version: 1.0", 16);
    OLED_ShowString(20, 40, "2026-03-19", 12);
    OLED_Update();
    

    
    refresh_needed = 1;
}



