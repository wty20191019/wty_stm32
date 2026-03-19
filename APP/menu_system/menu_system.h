#ifndef __MENU_SYSTEM_H
#define __MENU_SYSTEM_H

#include <stdint.h>

// 按键定义
#define KEY_NONE     0
#define KEY_SHORT    1
#define KEY_LONG     2

// 菜单项类型定义
typedef enum {
    MENU_TYPE_NULL,     // 空项
    MENU_TYPE_PAGE,     // 页面项（可进入子菜单）
    MENU_TYPE_ACTION,   // 动作项（触发函数）
    MENU_TYPE_TOGGLE,   // 开关项
    MENU_TYPE_VALUE,    // 数值项（可增减）
} MenuItemType;

// 菜单项回调函数类型
typedef void (*MenuActionCallback)(void);

// 菜单项结构
typedef struct MenuItem_t {
    const char* text;                   // 显示文本
    MenuItemType type;                  // 类型
    int16_t value;                      // 当前值（用于TOGGLE/VALUE类型）
    int16_t min;                        // 最小值
    int16_t max;                        // 最大值
    int16_t step;                       // 步进值
    MenuActionCallback action;          // 动作回调（ACTION类型）
    const struct MenuItem_t* parent;    // 父菜单
    const struct MenuItem_t* children;  // 子菜单数组
    uint8_t children_count;             // 子菜单数量
} MenuItem;

// 菜单系统状态
typedef enum {
    MENU_STATE_BROWSE,  // 浏览模式
    MENU_STATE_EDIT,     // 编辑数值模式
} MenuState;

// 菜单系统初始化
void Menu_Init(void);

// 菜单系统主循环（需在main中调用）
void Menu_Update(void);

// 获取当前选中项
const MenuItem* Menu_GetCurrentItem(void);

// 设置菜单（外部调用）
void Menu_SetRoot(const MenuItem* root_menu);

#endif


