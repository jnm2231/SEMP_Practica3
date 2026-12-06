#include "flash_uid.h"
#include <string.h>

/* Dirección del sector reservado en el script del linker. */
extern uint32_t __uid_flash_start__;

HAL_StatusTypeDef FLASH_GuardarUID(const uint8_t uid[4])
{
    const uint32_t direccion = (uint32_t)&__uid_flash_start__;
    const volatile uint32_t *clave_guardada =
        (const volatile uint32_t *)direccion;
    uint32_t clave;
    uint32_t sector_error;
    HAL_StatusTypeDef status;
    FLASH_EraseInitTypeDef erase = {0};

    memcpy(&clave, uid, sizeof(clave));

    if (*clave_guardada == clave)
        return HAL_OK;

    status = HAL_FLASH_Unlock();
    if (status != HAL_OK)
        return status;

    __HAL_FLASH_CLEAR_FLAG(FLASH_FLAG_EOP | FLASH_FLAG_OPERR |
                          FLASH_FLAG_WRPERR | FLASH_FLAG_PGAERR |
                          FLASH_FLAG_PGPERR | FLASH_FLAG_PGSERR);

    erase.TypeErase = FLASH_TYPEERASE_SECTORS;
    erase.Sector = FLASH_SECTOR_7;
    erase.NbSectors = 1;
    erase.VoltageRange = FLASH_VOLTAGE_RANGE_3;
    status = HAL_FLASHEx_Erase(&erase, &sector_error);

    if (status == HAL_OK)
        status = HAL_FLASH_Program(FLASH_TYPEPROGRAM_WORD, direccion, clave);

    if (HAL_FLASH_Lock() != HAL_OK && status == HAL_OK)
        status = HAL_ERROR;

    if (status == HAL_OK && *clave_guardada != clave)
        status = HAL_ERROR;

    return status;
}
