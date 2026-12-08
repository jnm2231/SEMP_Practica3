**CONFIGURACIÓN EN STM32CUBEMX**

Activamos FreeRTOS en CubeMX con CMSIS_V2

Hasta ahora, estabamos usando SysTick para la HAL. Sin embargo, como ahora vamos a usar un RTOS, este también necesita un contador para poder saber cuando despertar
disitnos hilos y poder contabilizar el paso del tiempo. Por tanto, cambiamos el contador de la HAL a TIM11 y dejamos SysTick para FreeRTOS.

USE_PREEMPTION -> ENABLED (permitir desalojo de tareas)
TICK_RATE_HZ -> 1000 (cada 1ms se genera una interrupción de SysTick para FreeRTOS)
USE_MUTEXES -> ENABLED (para proteger recursos cuando son utilizados por varias tareas)
Memory Allocation -> Dynamic / Static (permite realizar reservas de memoria tanto estáticas como dinámicas para las tareas y los distintos elementos del RTOS).
TOTAL_HEAP_SIZE -> 15360 Bytes (reservamos 15 KiB de RAM para la creación dinámica de tareas, stacks, TCBs, mutex, semáforos, colas, etc.).
Memory Management scheme -> heap_4 (algoritmo que gestiona las reservas y liberaciones de memoria del heap, permitiendo fusionar bloques de memoria libres adyacentes para reducir la fragmentación).
ENABLE_FPU -> ENABLED (permite gestionar el contexto de la unidad de coma flotante durante los cambios de tarea. Necesario para las operaciones matemáticas del acelerómetro que utilicen la FPU).
CHECK_FOR_STACK_OVERFLOW -> Option 2 (permite detectar desbordamientos de las pilas de las tareas).
GENERATE_RUN_TIME_STATS -> ENABLED (permite contabilizar el tiempo de CPU que consume cada tarea).
USE_TRACE_FACILITY -> ENABLED (habilita información adicional del RTOS para la depuración y monitorización de las tareas).
USE_STATS_FORMATTING_FUNCTIONS -> ENABLED (habilita funciones para presentar las estadísticas de las tareas en un formato legible).
RECORD_STACK_HIGH_ADDRESS -> ENABLED (permite registrar la dirección superior de la pila de cada tarea para facilitar su monitorización).
USE_NEWLIB_REENTRANT -> ENABLED (Nos lo ha recomendado STM, permite que cada tarea tenga su propia estructura de datos internos de la biblioteca estándar de C, Newlib, evitando determinados problemas de concurrencia a costa de aumentar el consumo de RAM).

---

**ARQUITECTURA DEL SISTEMA (FREERTOS / CMSIS-RTOS V2)**

Se diseña el sistema con **4 tareas** con prioridades fijas distintas asignadas mediante **Deadline Monotonic** (menor plazo → mayor prioridad):

| Tarea | Activación / Periodo | Deadline | Prioridad | Responsabilidad |
|---|---|---:|---|---|
| `AccelTask` | Híbrida (5 ms / 200 Hz activa; bloqueada en `OFF`) | 5 ms | `osPriorityHigh` | Muestreo acelerómetro (I2C1), ventana de 200 muestras, eliminación de gravedad, módulo con FPU y aviso de vibración (> `TH_MAX`). |
| `DoorTask` | Periódica (20 ms, `osDelayUntil`) | 20 ms | `osPriorityAboveNormal` | Ejecución secuencial de `fsm_button`, `fsm_door` y `fsm_blink`; LEDs, lista de UIDs válidos, FLASH y generación de logs. |
| `RfidTask` | Híbrida (100 ms activa; bloqueada en `OFF`) | 100 ms | `osPriorityNormal` | Sondeo periódico del MFRC522 (SPI1) y envío de UIDs detectados a `DoorTask`. |
| `LogTask` | Por eventos (bloqueada sin mensajes) | 250 ms | `osPriorityBelowNormal` | Recepción de mensajes de longitud variable e impresión por ITM/SWV. |

**Módulos de P2 reutilizados:** `fsm_door` (obligatorio), `fsm_button` y `fsm_blink` (ejecutados secuencialmente en `DoorTask`). No se utiliza `fsm_sample` al gestionarse el muestreo periódico directamente con `osDelayUntil` en FreeRTOS.

---

**ORGANIZACIÓN MODULAR Y OBJETOS DE SINCRONIZACIÓN (`door_rtos.h` / `door_rtos.c`)**

- Toda la lógica RTOS se encapsula en `Core/Inc/door_rtos.h` y `Core/Src/door_rtos.c`, manteniendo `main.c` limpio y compatible con regeneraciones de CubeMX.
- Los handles de sincronización se declaran `static` (privados al módulo `door_rtos.c`). La única interfaz pública hacia `main.c` es `DoorRTOS_Init()` (llamada tras `osKernelInitialize()` y antes de `osKernelStart()`) y `DoorRTOS_ButtonISRCallback()` (para notificar `EXTI0` sin exponer el semáforo como `extern`).
- Objetos creados y verificados en `DoorRTOS_Init()` (comprobando fallos de reserva en `heap_4` con `Error_Handler()`):
  - **Mutex `i2cMutex` y `spiMutex`** con herencia de prioridad (`osMutexPrioInherit`) para proteger los buses compartidos I2C1 y SPI1.
  - **Semáforos binarios `vibrationSem` y `buttonSem`** (`max_count = 1`, `initial_count = 0`) para avisos de vibración y cambios del botón desde ISR.
  - **Cola FIFO `rfidQueue`** (4 elementos × 4 bytes) para transferir UIDs desde `RfidTask` a `DoorTask`.
  - **Event Flags `systemEvents`** con dos bits persistentes (`EVT_ACCEL_ENABLE`, `EVT_RFID_ENABLE`) para bloquear `AccelTask` y `RfidTask` en estado `OFF` (~0% CPU).
  - **`MessageBuffer` `logMessageBuffer`** (512 bytes, API nativa de FreeRTOS) para enviar logs de longitud variable a `LogTask`.

**Protección de buses compartidos (I2C1 y SPI1):**
- Se encapsulan las lecturas en funciones *wrapper* privadas (`Accel_ReadXYZ_Protected` y `Rfid_DetectAndReadUID_Protected`) que garantizan la liberación del mutex en todos los caminos de salida y usan timeouts acotados (`I2C_MUTEX_TIMEOUT_MS = 4 ms`, `SPI_MUTEX_TIMEOUT_MS = 50 ms`) coherentes con los deadlines de `AccelTask` y `RfidTask` para evitar bloqueos indefinidos.

---

**IMPLEMENTACIÓN DE TAREAS DE SENSORES (`AccelTask` y `RfidTask`)**

Ambas tareas siguen un **patrón de activación híbrida**:
- Cuando su bit de habilitación en `systemEvents` está a `0` (sistema en `OFF`), se bloquean indefinidamente con `osEventFlagsWait(..., osFlagsWaitAny | osFlagsNoClear, osWaitForever)` consumiendo ~0% de CPU. Se usa `osFlagsNoClear` porque el bit representa un estado persistente controlado por `DoorTask`.
- Al despertar, reinician su referencia temporal (`next_tick = osKernelGetTickCount()`) y su estado interno para evitar ráfagas de recuperación de `osDelayUntil` y datos obsoletos de sesiones anteriores.

- **`AccelTask` (`osPriorityHigh`, stack inicial 1024 B, periodo 5 ms / 200 Hz):**
  - Muestrea el LSM303 a través de `Accel_ReadXYZ_Protected()` y almacena ventanas de 200 muestras (1 s) en `static int16_t accel_window[200][3]` (ubicada en `.bss` para no consumir 1200 B de la pila de la tarea).
  - Calcula la media por eje para eliminar la componente gravitatoria y evalúa el módulo dinámico con `sqrtf()` (FPU). Si supera `TH_MAX = 7000.0f`, libera `vibrationSemHandle`.
  - Sustituye al muestreo por interrupción de `TIM10` de P1 (se deja de arrancar `TIM10` en `main.c`).
- **`RfidTask` (`osPriorityNormal`, stack inicial 1024 B, periodo 100 ms):**
  - Sondea el MFRC522 a través de `Rfid_DetectAndReadUID_Protected()` y envía cualquier UID válido de 4 bytes a `rfidQueueHandle` con timeout `0` (no bloqueante), delegando la validación de permisos a `DoorTask`.
  - Incluye filtrado antirepetición basado en presencia (`card_present`, `last_uid` y `miss_count` con umbral `RFID_ABSENCE_CYCLES = 3`, equivalente a 300 ms de ausencia continua) para evitar lecturas múltiples mientras la etiqueta permanece apoyada o ante microfallos RF puntuales.
- **Validación en placa:** comprobado el bloqueo en `OFF` y la detección real de vibración (acelerómetro) y de tarjetas/llaveros con antirepetición (MFRC522).

