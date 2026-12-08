#include "door_rtos.h"
#include "main.h"
#include "cmsis_os.h"
#include "FreeRTOS.h"
#include "message_buffer.h"
#include "stm32f411e_discovery_accelerometer.h"
#include "mfrc522.h"

#include <math.h>
#include <string.h>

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

/* Parámetros de AccelTask (200 Hz = 5 ms, ventana de 200 muestras = 1 s) */
#define ACCEL_PERIOD_MS         5U
#define ACCEL_WINDOW_SIZE       200U
#define ACCEL_TH_MAX            7000.0f

/* Parámetros de RfidTask */
#define RFID_PERIOD_MS          100U
#define RFID_ABSENCE_CYCLES     3U   /* 3 x 100 ms = 300 ms sin tarjeta para rearme */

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

//Tareas
static osThreadId_t accelTaskHandle = NULL;
static const osThreadAttr_t accelTask_attributes = {
  .name = "AccelTask",
  .stack_size = 256 * 4,
  .priority = (osPriority_t) osPriorityHigh,
};

static osThreadId_t rfidTaskHandle = NULL;
static const osThreadAttr_t rfidTask_attributes = {
  .name = "RfidTask",
  .stack_size = 256 * 4,
  .priority = (osPriority_t) osPriorityNormal,
};

static void StartAccelTask(void *argument);
static void StartRfidTask(void *argument);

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

	//Creación tareas
	accelTaskHandle = osThreadNew(StartAccelTask, NULL, &accelTask_attributes);
	rfidTaskHandle  = osThreadNew(StartRfidTask, NULL, &rfidTask_attributes);

	//Comprobar que la inicializacion se ha realizado correctamente
	if (
			i2cMutexHandle == NULL ||
			spiMutexHandle == NULL ||
	    	vibrationSemHandle == NULL ||
	    	buttonSemHandle == NULL ||
	    	rfidQueueHandle == NULL ||
	    	systemEventsHandle == NULL ||
	    	logMessageBufferHandle == NULL ||
			accelTaskHandle == NULL ||
			rfidTaskHandle == NULL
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

//Tarea Accelerometro
static void StartAccelTask(void *argument)
{
  (void)argument;

  static int16_t accel_window[ACCEL_WINDOW_SIZE][3];
  int16_t xyz[3];
  uint16_t sample_count = 0;
  float sum_x = 0.0f, sum_y = 0.0f, sum_z = 0.0f;

  for (;;)
  {
	//Si el flag está en 0, RTOS pondrá esta tarea en blocked y no consumirá CPU
    osEventFlagsWait(systemEventsHandle, EVT_ACCEL_ENABLE, osFlagsWaitAny | osFlagsNoClear, osWaitForever); //Flags no clear hace que no borre el bit del flag

    sample_count = 0;
    sum_x = 0.0f;
    sum_y = 0.0f;
    sum_z = 0.0f;
    uint32_t next_tick = osKernelGetTickCount();

    //Entra aquí solo si el flag de activación está en 1
    while ((osEventFlagsGet(systemEventsHandle) & EVT_ACCEL_ENABLE) != 0U)
    {
      if (Accel_ReadXYZ_Protected(xyz))
      {
        accel_window[sample_count][0] = xyz[0];
        accel_window[sample_count][1] = xyz[1];
        accel_window[sample_count][2] = xyz[2];

        sum_x += (float)xyz[0];
        sum_y += (float)xyz[1];
        sum_z += (float)xyz[2];
        sample_count++;

        if (sample_count >= ACCEL_WINDOW_SIZE)
        {
          float mean_x = sum_x / (float)ACCEL_WINDOW_SIZE;
          float mean_y = sum_y / (float)ACCEL_WINDOW_SIZE;
          float mean_z = sum_z / (float)ACCEL_WINDOW_SIZE;

          for (uint16_t i = 0; i < ACCEL_WINDOW_SIZE; i++)
          {
            float ax = (float)accel_window[i][0] - mean_x;
            float ay = (float)accel_window[i][1] - mean_y;
            float az = (float)accel_window[i][2] - mean_z;

            float accel_module = sqrtf(ax * ax + ay * ay + az * az);
            if (accel_module > ACCEL_TH_MAX)
            {
              //Pone el semaforo de la vibración de 0 a 1
              osSemaphoreRelease(vibrationSemHandle);
              break;
            }
          }

          sample_count = 0;
          sum_x = 0.0f;
          sum_y = 0.0f;
          sum_z = 0.0f;
        }
      }

      //Bloquea la ejecución hasta el siguiente periodo (5ms)
      next_tick += ACCEL_PERIOD_MS;
      osDelayUntil(next_tick);
    }
  }
}

//Tarea RFID
static void StartRfidTask(void *argument)
{
  (void)argument;

  uint8_t uid[10];
  uint8_t uid_length = 0;
  uint8_t last_uid[RFID_UID_SIZE] = {0};
  bool card_present = false;
  uint8_t miss_count = 0;

  for (;;)
  {
	//Si el flag está en 0, RTOS pondrá esta tarea en blocked y no consumirá CPU
    osEventFlagsWait(systemEventsHandle, EVT_RFID_ENABLE, osFlagsWaitAny | osFlagsNoClear, osWaitForever);

    card_present = false;
    miss_count = 0;
    uint32_t next_tick = osKernelGetTickCount();

    //Entra aquí solo si el flag de activación está en 1
    while ((osEventFlagsGet(systemEventsHandle) & EVT_RFID_ENABLE) != 0U)
    {
      if (Rfid_DetectAndReadUID_Protected(uid, &uid_length) == HAL_OK && uid_length == RFID_UID_SIZE)
      {
        miss_count = 0;

        if (!card_present || memcmp(uid, last_uid, RFID_UID_SIZE) != 0)
        {
          //Pone el UID en la cola
          osMessageQueuePut(rfidQueueHandle, uid, 0U, 0U);
          memcpy(last_uid, uid, RFID_UID_SIZE);
          card_present = true;
        }
      }
      else
      {
        if (card_present)
        {
          miss_count++;
          //Un umbral que considera que la tasrjeta esta retirada realmente cuando pasan 300 ms (3*100ms)
          if (miss_count >= RFID_ABSENCE_CYCLES)
          {
            card_present = false;
            miss_count = 0;
          }
        }
      }

      next_tick += RFID_PERIOD_MS;
      osDelayUntil(next_tick);
    }
  }
}
