#include "fota.h"
#include "string.h"
#include "bootloader.h"
#include "ESP8266_STM32.h"
#include <stdio.h>
#include "fota.h"

static uint32_t fw_offset = 0;



FOTA_Status FOTA_HTTP_StartDownload(const char *url) {
    char cmd[256];

    if (!url) return FOTA_ERROR;

    snprintf(cmd, sizeof(cmd), "AT+HTTPCLIENT=GET,\"%s\",80\r\n", url);
    if (ESP_SendCommand(cmd, "OK", 5000) != ESP8266_OK) {
        return FOTA_ERROR;
    }

    USER_LOG("HTTP download started for URL: %s", url);

    // Ici tu devrais lire les données reçues et les écrire dans FLASH_UPDATE_ADDRESS
    // Si tout est OK :
    return FOTA_OK;
}


void FOTA_HTTP_ProcessChunk(uint8_t *data, uint32_t len) {
    if (len == 0) return;
    Flash_Write(FLASH_UPDATE_ADDRESS + fw_offset, data, len);
    fw_offset += len;
}

void FOTA_HTTP_Finish(void) {
    // Vérifier CRC si besoin
    // uint32_t crc = Calculate_CRC((uint32_t*)FLASH_UPDATE_ADDRESS, fw_offset);
    // if (!Bootloader_VerifyCRC(FLASH_UPDATE_ADDRESS, fw_offset, crc)) return;

    // Set update flag
    uint32_t flag = 0xA5A5A5A5;
    Flash_Write(UPDATE_FLAG_ADDRESS, (uint8_t*)&flag, sizeof(flag));

    // Redémarrage pour exécuter le nouveau firmware
    NVIC_SystemReset();
}
