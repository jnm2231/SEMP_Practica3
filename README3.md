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