#include "MYflash.h"
#include "stm32f10x.h"
#include "stm32f10x_flash.h"

static uint8_t s_page_buffer[MYFLASH_PAGE_SIZE];

static uint8_t MYFLASH_IsAddrRangeValid(uint32_t start_addr, uint32_t length)
{
	uint32_t end_addr;

	if (length == 0)
	{
		return 0;
	}

	if (start_addr < MYFLASH_BASE_ADDR)
	{
		return 0;
	}

	end_addr = start_addr + length;
	if (end_addr < start_addr)
	{
		return 0;
	}

	if (end_addr > MYFLASH_END_ADDR)
	{
		return 0;
	}

	return 1;
}

static uint32_t MYFLASH_PageAlignDown(uint32_t addr)
{
	return addr - (addr % MYFLASH_PAGE_SIZE);
}

MYFLASH_Status MYFLASH_ErasePages(uint32_t start_addr, uint32_t length)
{
	uint32_t page_addr;
	uint32_t page_end;

	if (!MYFLASH_IsAddrRangeValid(start_addr, length))
	{
		return MYFLASH_ERR_ADDR;
	}

	page_addr = MYFLASH_PageAlignDown(start_addr);
	page_end = MYFLASH_PageAlignDown(start_addr + length - 1);

	FLASH_Unlock();
	FLASH_ClearFlag(FLASH_FLAG_EOP | FLASH_FLAG_PGERR | FLASH_FLAG_WRPRTERR);

	while (page_addr <= page_end)
	{
		if (FLASH_ErasePage(page_addr) != FLASH_COMPLETE)
		{
			FLASH_Lock();
			return MYFLASH_ERR_FLASH;
		}
		page_addr += MYFLASH_PAGE_SIZE;
	}

	FLASH_Lock();
	return MYFLASH_OK;
}

MYFLASH_Status MYFLASH_ReadBytes(uint32_t start_addr, uint8_t *data, uint16_t length)
{
	uint16_t i;

	if ((data == 0) || (length == 0))
	{
		return MYFLASH_ERR_PARAM;
	}

	if (!MYFLASH_IsAddrRangeValid(start_addr, length))
	{
		return MYFLASH_ERR_ADDR;
	}

	for (i = 0; i < length; i++)
	{
		data[i] = *(__IO uint8_t *)(start_addr + i);
	}

	return MYFLASH_OK;
}

MYFLASH_Status MYFLASH_WriteBytes(uint32_t start_addr, const uint8_t *data, uint16_t length)
{
	uint32_t page_addr;
	uint32_t page_end;
	uint32_t addr;
	uint32_t write_start;
	uint32_t write_end;
	uint32_t i;
	uint16_t halfword;

	if ((data == 0) || (length == 0))
	{
		return MYFLASH_ERR_PARAM;
	}

	if (!MYFLASH_IsAddrRangeValid(start_addr, length))
	{
		return MYFLASH_ERR_ADDR;
	}

	page_addr = MYFLASH_PageAlignDown(start_addr);
	page_end = MYFLASH_PageAlignDown(start_addr + length - 1);

	FLASH_Unlock();
	FLASH_ClearFlag(FLASH_FLAG_EOP | FLASH_FLAG_PGERR | FLASH_FLAG_WRPRTERR);

	while (page_addr <= page_end)
	{
		for (i = 0; i < MYFLASH_PAGE_SIZE; i++)
		{
			s_page_buffer[i] = *(__IO uint8_t *)(page_addr + i);
		}

		write_start = (start_addr > page_addr) ? start_addr : page_addr;
		write_end = ((start_addr + length) < (page_addr + MYFLASH_PAGE_SIZE)) ? (start_addr + length) : (page_addr + MYFLASH_PAGE_SIZE);

		for (addr = write_start; addr < write_end; addr++)
		{
			s_page_buffer[addr - page_addr] = data[addr - start_addr];
		}

		if (FLASH_ErasePage(page_addr) != FLASH_COMPLETE)
		{
			FLASH_Lock();
			return MYFLASH_ERR_FLASH;
		}

		for (i = 0; i < MYFLASH_PAGE_SIZE; i += 2)
		{
			halfword = (uint16_t)s_page_buffer[i] | ((uint16_t)s_page_buffer[i + 1] << 8);
			if (FLASH_ProgramHalfWord(page_addr + i, halfword) != FLASH_COMPLETE)
			{
				FLASH_Lock();
				return MYFLASH_ERR_FLASH;
			}
		}

		page_addr += MYFLASH_PAGE_SIZE;
	}

	FLASH_Lock();
	return MYFLASH_OK;
}

MYFLASH_Status MYFLASH_Param_Write(const void *data, uint16_t length)
{
	if (length > MYFLASH_PARAM_MAX_BYTES)
	{
		return MYFLASH_ERR_PARAM;
	}

	return MYFLASH_WriteBytes(MYFLASH_PARAM_START_ADDR, (const uint8_t *)data, length);
}

MYFLASH_Status MYFLASH_Param_Read(void *data, uint16_t length)
{
	if (length > MYFLASH_PARAM_MAX_BYTES)
	{
		return MYFLASH_ERR_PARAM;
	}

	return MYFLASH_ReadBytes(MYFLASH_PARAM_START_ADDR, (uint8_t *)data, length);
}



