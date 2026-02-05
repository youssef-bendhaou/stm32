/*
 * fota.h
 *
 *  Created on: Nov 27, 2025
 *      Author: hendb
 */

#ifndef INC_FOTA_H_
#define INC_FOTA_H_
#include "stm32f4xx_hal.h"
#include <stdint.h>



#define NEW_FW_ADDRESS   0x08020000   // Bank 2 (128 KB après)
#define FLASH_PAGE_SIZE  0x4000       // 16 KB

typedef enum {
    FOTA_OK = 0,
    FOTA_ERROR = 1
} FOTA_Status;

FOTA_Status FOTA_HTTP_StartDownload(const char *url);
void FOTA_HTTP_ProcessChunk(uint8_t *data, uint32_t len);
void FOTA_HTTP_Finish(void);

#endif /* INC_FOTA_H_ */
