# All_data_t Flash 使用说明

本文说明如何使用当前工程中的 Flash 参数保存功能，将 All_data_t 结构体整体读写到 STM32F103C8T6 片内 Flash。

## 1. 功能位置

- Flash 底层接口声明：System/MYflash.h
- Flash 底层实现：System/MYflash.c
- 业务同步函数：User/main.c 中的 AllData_FlashSync
- 业务数据结构：User/main.c 中的 All_data_t

## 2. 已实现能力

- 支持将 All_data_t 整体保存到 Flash
- 支持开机从 Flash 加载 All_data_t
- 使用 magic + checksum 做有效性校验
- 校验失败时自动保留 RAM 中默认参数（不会覆盖）

## 3. 启动加载（读）

工程当前已在 main 初始化流程中调用：

    AllData_FlashSync(ALL_DATA_FLASH_LOAD);

建议顺序：

1. 先调用 PID_System_Init，写入默认值
2. 再调用 AllData_FlashSync(ALL_DATA_FLASH_LOAD)
3. 若 Flash 数据有效，默认值会被历史参数覆盖

## 4. 参数保存（写）

当你确认参数修改完成时，调用：

    AllData_FlashSync(ALL_DATA_FLASH_SAVE);

常见触发时机：

- 菜单退出参数编辑页面时
- 按键长按“保存”时
- 串口收到 save 命令时

## 5. 保存内容

当前保存的是 All_data_t 整个结构体，包含两组 PID：

- PID_differential_speed_track_line
- PID_differential_speed_track_Pose

因此其成员中的 Target、Kp、Ki、Kd、误差项、限幅等字段都会一起保存。

## 6. 底层存储地址

在 System/MYflash.h 中定义：

- 参数区起始地址：0x0801FC00
- 参数区大小：1KB（最后一页）

注意：该页中的其他数据会被同一写流程影响，不要在同一页混放不相关配置。

## 7. 失败与异常行为

- 读失败或校验失败：继续使用默认参数
- 写失败：当前 AllData_FlashSync 未返回错误码，若要增强可改为返回状态并串口打印

## 8. 最小使用流程

1. 修改 All_data 中目标参数
2. 调用 AllData_FlashSync(ALL_DATA_FLASH_SAVE)
3. 重新上电
4. 启动阶段自动调用 AllData_FlashSync(ALL_DATA_FLASH_LOAD)
5. 验证参数是否恢复

## 9. 调试建议

- 保存后通过串口打印关键参数（如 Kp/Ki/Kd）
- 上电后再次打印同一组参数，确认持久化成功
- 若数据始终无效，优先检查：
  - 是否误改 magic
  - 结构体定义是否变更（字段顺序或类型变化）
  - 是否在其他代码中再次覆盖了加载结果
