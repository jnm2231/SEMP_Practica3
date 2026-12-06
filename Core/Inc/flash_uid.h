#ifndef FLASH_UID_H
#define FLASH_UID_H

#include "stm32f4xx_hal.h"

HAL_StatusTypeDef FLASH_GuardarUID(const uint8_t uid[4]);

#endif
