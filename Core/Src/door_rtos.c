#include "door_rtos.h"
#include "main.h"
#include "cmsis_os.h"
#include "FreeRTOS.h"
#include "message_buffer.h"
#include "stm32f411e_discovery_accelerometer.h"
#include "mfrc522.h"

/* ======================== Constantes ======================== */

/* Bits para habilitar/deshabilitar los sensores (RFID y Accelerometro)*/
#define EVT_ACCEL_ENABLE   (1U << 0)
#define EVT_RFID_ENABLE    (1U << 1)

/* Tamaño de la cola RFID: 4 mensajes de 4 bytes (UID estándar MIFARE de 4 bytes) */
#define RFID_QUEUE_LENGTH  4U
#define RFID_UID_SIZE      4U

/* Tamaño del MessageBuffer de logs (en bytes) */
#define LOG_BUFFER_SIZE    512U

/* Timeouts mutex de bus (1 tick = 1 ms) */
#define I2C_MUTEX_TIMEOUT_MS  4U
#define SPI_MUTEX_TIMEOUT_MS  50U

/* ======================== Objetos RTOS privados ======================== */

//Mutex i2c y spi
static osMutexId_t i2cMutexHandle = NULL;
static const osMutexAttr_t i2cMutex_attributes = {
		.name = "i2cMutex",
		.attr_bits = osMutexPrioInherit,
};

static osMutexId_t spiMutexHandle = NULL;
static const osMutexAttr_t spiMutex_attributes = {
		.name = "spiMutex",
		.attr_bits = osMutexPrioInherit,
};

//Semaforo binario aviso vibracion y pulsacion boton
static osSemaphoreId_t vibrationSemHandle = NULL;
static const osSemaphoreAttr_t vibrationSem_attributes = {
  .name = "vibrationSem",
};

static osSemaphoreId_t buttonSemHandle = NULL;
static const osSemaphoreAttr_t buttonSem_attributes = {
  .name = "buttonSem",
};

//Cola UID
static osMessageQueueId_t rfidQueueHandle = NULL;
static const osMessageQueueAttr_t rfidQueue_attributes = {
  .name = "rfidQueue",
};

//Flags para habilitar/deshabilitar sensores
static osEventFlagsId_t systemEventsHandle = NULL;
static const osEventFlagsAttr_t systemEvents_attributes = {
  .name = "systemEvents",
};

//Buffer para los logs
static MessageBufferHandle_t logMessageBufferHandle = NULL;

extern SPI_HandleTypeDef hspi1;

/* ======================== Acceso protegido a buses ======================== */

//En vez de llamar directamente a las fucniones de los sensores, las llamamos a través de aquí para que el mutex proteja los recursos
static bool Accel_ReadXYZ_Protected(int16_t xyz[3])
{
  if (osMutexAcquire(i2cMutexHandle, I2C_MUTEX_TIMEOUT_MS) != osOK)
  {
    return false;
  }

  BSP_ACCELERO_GetXYZ(xyz);

  osMutexRelease(i2cMutexHandle);
  return true;
}

static HAL_StatusTypeDef Rfid_DetectAndReadUID_Protected(uint8_t uid[10], uint8_t *uid_length)
{
  HAL_StatusTypeDef status;

  if (osMutexAcquire(spiMutexHandle, SPI_MUTEX_TIMEOUT_MS) != osOK)
  {
    return HAL_TIMEOUT;
  }

  status = MFRC522_DetectAndReadUID(&hspi1, uid, uid_length);

  osMutexRelease(spiMutexHandle);
  return status;
}

/* ======================== Funciones públicas ======================== */

void DoorRTOS_Init(void)
{
	i2cMutexHandle = osMutexNew(&i2cMutex_attributes);
	spiMutexHandle = osMutexNew(&spiMutex_attributes);

	// max_count = 1, initial count = 0
	vibrationSemHandle = osSemaphoreNew(1U, 0U, &vibrationSem_attributes);
	buttonSemHandle    = osSemaphoreNew(1U, 0U, &buttonSem_attributes);

	//Cola FIFO
	rfidQueueHandle = osMessageQueueNew(RFID_QUEUE_LENGTH, RFID_UID_SIZE, &rfidQueue_attributes);

	//Flags de eventos (todos empiezan en 0)
	systemEventsHandle = osEventFlagsNew(&systemEvents_attributes);

	//Buffer de mensajes
	logMessageBufferHandle = xMessageBufferCreate(LOG_BUFFER_SIZE);

	//Comprobar que la inicializacion se ha realizado correctamente
	if (
			i2cMutexHandle == NULL ||
			spiMutexHandle == NULL ||
	    	vibrationSemHandle == NULL ||
	    	buttonSemHandle == NULL ||
	    	rfidQueueHandle == NULL ||
	    	systemEventsHandle == NULL ||
	    	logMessageBufferHandle == NULL
		) Error_Handler();
}

//Atención a la interrupción del botón
void DoorRTOS_ButtonISRCallback(void)
{
  if (buttonSemHandle != NULL)
  {
    osSemaphoreRelease(buttonSemHandle);
  }
}
