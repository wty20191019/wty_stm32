#ifndef __MYFLASH_H
#define __MYFLASH_H

#include "stm32f10x.h"

/* STM32F103C8T6: 64KB Flash, page size = 1KB */
#define MYFLASH_BASE_ADDR          ((uint32_t)0x08000000)
#define MYFLASH_TOTAL_SIZE         ((uint32_t)0x00010000)
#define MYFLASH_END_ADDR           (MYFLASH_BASE_ADDR + MYFLASH_TOTAL_SIZE)
#define MYFLASH_PAGE_SIZE          ((uint32_t)1024)

/* Default parameter storage area: the last page of 64KB Flash */
#define MYFLASH_PARAM_START_ADDR   ((uint32_t)0x0800FC00)
#define MYFLASH_PARAM_MAX_BYTES    (MYFLASH_PAGE_SIZE)

typedef enum
{
	MYFLASH_OK = 0,
	MYFLASH_ERR_PARAM,
	MYFLASH_ERR_ADDR,
	MYFLASH_ERR_FLASH
} MYFLASH_Status;

MYFLASH_Status MYFLASH_ErasePages(uint32_t start_addr, uint32_t length);
MYFLASH_Status MYFLASH_WriteBytes(uint32_t start_addr, const uint8_t *data, uint16_t length);
MYFLASH_Status MYFLASH_ReadBytes(uint32_t start_addr, uint8_t *data, uint16_t length);

MYFLASH_Status MYFLASH_Param_Write(const void *data, uint16_t length);
MYFLASH_Status MYFLASH_Param_Read(void *data, uint16_t length);


#endif





