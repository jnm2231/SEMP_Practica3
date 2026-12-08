#ifndef INC_DOOR_RTOS_H_
#define INC_DOOR_RTOS_H_

#include <stdint.h>
#include <stdbool.h>

/* Inicializa los objetos de sincronización y tareas del sistema de cerradura */
void DoorRTOS_Init(void);

/* Callback para invocar desde HAL_GPIO_EXTI_Callback cuando cambia PA0 */
void DoorRTOS_ButtonISRCallback(void);

#endif
