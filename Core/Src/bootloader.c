#include "bootloader.h"

static void Set_UpdateFlag(void);
static void Clear_UpdateFlag(void);
static uint8_t Get_UpdateFlag(void);

/* ============================================================
 *                  BOOTLOADER ENTRY FUNCTION
 * ============================================================*/
void Bootloader_CheckAndUpdate(void)
{
    if (Get_UpdateFlag() == 1)
    {
        // 1. Erase application sector
        Flash_EraseSector(FLASH_SECTOR_APP);

        // 2. Copy firmware from update area
        uint32_t *src = (uint32_t *)FLASH_UPDATE_ADDRESS;
        uint32_t *dest = (uint32_t *)FLASH_APP_ADDRESS;

        // Copy 16 KB sector -> adjust as you need
        for (uint32_t i = 0; i < 0x4000; i += 4)
        {
            Flash_Write((uint32_t)dest + i, (uint8_t*)src + i, 4);
        }

        // 3. Optionally verify CRC
        // if (!Bootloader_VerifyCRC(...)) { error handling }

        // 4. Clear flag
        Clear_UpdateFlag();
    }

    // Jump to application in all cases
    Bootloader_JumpToApplication();
}

/* ============================================================
 *                  FLASH HANDLING
 * ============================================================*/
void Flash_EraseSector(uint32_t Sector)
{
    HAL_FLASH_Unlock();

    FLASH_EraseInitTypeDef erase;
    uint32_t sector_error = 0;

    erase.TypeErase     = FLASH_TYPEERASE_SECTORS;
    erase.Sector        = Sector;
    erase.NbSectors     = 1;
    erase.VoltageRange  = FLASH_VOLTAGE_RANGE_3;

    HAL_FLASHEx_Erase(&erase, &sector_error);

    HAL_FLASH_Lock();
}

void Flash_Write(uint32_t Address, uint8_t *Data, uint32_t Length)
{
    HAL_FLASH_Unlock();

    for (uint32_t i = 0; i < Length; i++)
    {
        HAL_FLASH_Program(FLASH_TYPEPROGRAM_BYTE, Address + i, Data[i]);
    }

    HAL_FLASH_Lock();
}

/* ============================================================
 *                  CRC CHECK
 * ============================================================*/
uint32_t Calculate_CRC(uint32_t *data, uint32_t length)
{
//    CRC_HandleTypeDef hcrc;
//    hcrc.Instance = CRC;
//
//    HAL_CRC_Init(&hcrc);
//    uint32_t crc = HAL_CRC_Calculate(&hcrc, data, length);
//    HAL_CRC_DeInit(&hcrc);
//
//    return crc;
	 return 0;
}

uint8_t Bootloader_VerifyCRC(uint32_t start_addr, uint32_t length, uint32_t expected_crc)
{
//    uint32_t computed_crc = Calculate_CRC((uint32_t *)start_addr, length/4);
//    return (computed_crc == expected_crc);
	 return 1;
}

/* ============================================================
 *                  UPDATE FLAG MANAGEMENT
 * ============================================================*/
static void Set_UpdateFlag(void)
{
    Flash_EraseSector(FLASH_SECTOR_3); // sector containing flag

    uint8_t flag = 1;
    Flash_Write(UPDATE_FLAG_ADDRESS, &flag, 1);
}

static void Clear_UpdateFlag(void)
{
    Flash_EraseSector(FLASH_SECTOR_3);

    uint8_t flag = 0;
    Flash_Write(UPDATE_FLAG_ADDRESS, &flag, 1);
}

static uint8_t Get_UpdateFlag(void)
{
    return *(uint8_t *)UPDATE_FLAG_ADDRESS;
}

/* ============================================================
 *                  JUMP TO APPLICATION
 * ============================================================*/
void Bootloader_JumpToApplication(void)
{
    uint32_t app_stack = *((volatile uint32_t *)FLASH_APP_ADDRESS);

    void (*app_reset_handler)(void);
    app_reset_handler = (void (*)(void))(*((volatile uint32_t *)(FLASH_APP_ADDRESS + 4)));

    __set_MSP(app_stack);
    app_reset_handler();
}
