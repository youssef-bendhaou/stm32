#ifndef BOOTLOADER_H_
#define BOOTLOADER_H_

#include "stm32f4xx_hal.h"
#include <stdint.h>
#include <string.h>

#define BOOTLOADER_VERSION      0x10

/* FLASH regions (STM32F401RE example)
 * Sector 0 : 0x08000000 (16 KB) → Bootloader
 * Sector 1 : 0x08004000 (16 KB) → Application
 * Sector 2 : 0x08008000 (16 KB) → New firmware (FOTA download)
 */

#define FLASH_SECTOR_APP        FLASH_SECTOR_1
#define FLASH_SECTOR_UPDATE     FLASH_SECTOR_2

#define FLASH_APP_ADDRESS       0x08004000
#define FLASH_UPDATE_ADDRESS    0x08008000

/* Address to store the update flag */
#define UPDATE_FLAG_ADDRESS     0x0800C000   // last sector small zone

void Bootloader_CheckAndUpdate(void);
void Bootloader_JumpToApplication(void);

void Flash_EraseSector(uint32_t Sector);
void Flash_Write(uint32_t Address, uint8_t *Data, uint32_t Length);
uint32_t Calculate_CRC(uint32_t *data, uint32_t length);
uint8_t Bootloader_VerifyCRC(uint32_t start_addr, uint32_t length, uint32_t expected_crc);

#endif /* BOOTLOADER_H_ */
