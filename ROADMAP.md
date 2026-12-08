# Roadmap — Práctica 3 (Cerradura Electrónica con FreeRTOS)

Guía de diseño e implementación de la Práctica 3 sobre **STM32F411E-DISCO** con **FreeRTOS (CMSIS-RTOS v2)**.

---

## Arquitectura acordada

### 1. Tareas (planificación *Deadline Monotonic*)

| Tarea | Periodo / Activación | Deadline ($D_i$) | Prioridad (CMSIS-RTOS v2) | Responsabilidad |
|---|---:|---:|---|---|
| **`AccelTask`** | Híbrida: 5 ms (200 Hz) activa / bloqueada en `OFF` | 5 ms | `osPriorityHigh` | Muestreo acelerómetro por I2C1, ventana 200 muestras, resta de gravedad, módulo FPU (`sqrtf`) y aviso de vibración (> `TH_MAX`). |
| **`DoorTask`** | Periódica: 20 ms (`osDelayUntil`) | 20 ms | `osPriorityAboveNormal` | Ejecuta secuencialmente `fsm_button`, `fsm_door` y `fsm_blink`; gestiona LEDs, lista de UIDs válidos, FLASH y envío de logs. |
| **`RfidTask`** | Híbrida: 100 ms activa / bloqueada en `OFF` | 100 ms | `osPriorityNormal` | Sondeo del MFRC522 por SPI1 y envío del UID leído a `DoorTask` (sin validar permisos). |
| **`LogTask`** | Por eventos (bloqueada sin mensajes) | 250 ms | `osPriorityBelowNormal` | Recepción de mensajes desde `MessageBuffer` e impresión por ITM/SWV. |

### 2. Mecanismos de comunicación y sincronización

| Recurso / Comunicación | Mecanismo | Detalles de diseño |
|---|---|---|
| Bus **I2C1** (acelerómetro) | Mutex (`osMutexPrioInherit`) | Obligatorio por enunciado; herencia de prioridad. |
| Bus **SPI1** (MFRC522) | Mutex (`osMutexPrioInherit`) | Obligatorio por enunciado; herencia de prioridad. |
| Aviso de vibración | Semáforo binario (`max=1, init=0`) | `osSemaphoreGetCount` para consultar, `osSemaphoreAcquire(..., 0)` para limpiar. |
| Transferencia de UID | Cola FIFO (`rfidQueue`, 4 × 4 B) | `RfidTask` produce, `DoorTask` consume. |
| Cambio de estado del botón | Semáforo binario (`max=1, init=0`) | `EXTI0` ISR notifica vía `DoorRTOS_ButtonISRCallback()`; `DoorTask` consulta/limpia en su ciclo de 20 ms. |
| Habilitación acelerómetro y RFID | Event Flags (`systemEvents`) | 1 grupo con 2 bits persistentes (`EVT_ACCEL_ENABLE`, `EVT_RFID_ENABLE`), usando `osFlagsNoClear`. |
| Mensajes de log | `MessageBuffer` (API nativa FreeRTOS) | Longitud variable (512 B) de `DoorTask` a `LogTask`. |

### 3. Módulos TDD de P2 reutilizados
- **`fsm_door`** (obligatorio): lógica principal de la cerradura (`OFF`, `ARMED`, `ALARM`, `MANAGEMENT`).
- **`fsm_button`**: antirrebote, estado consolidado, `pressed_id` y duración de pulsación.
- **`fsm_blink`**: parpadeos temporizados sin bloqueo (`STATUS_ON` 1 s/1 s, `STATUS_MANAGEMENT` 100 ms/100 ms).
- *(No se utiliza `fsm_sample`: el muestreo periódico a 200 Hz se gestiona directamente con `osDelayUntil` en `AccelTask`).*

### 4. Organización modular
- **`Core/Inc/door_rtos.h`**: interfaz pública mínima (`DoorRTOS_Init()`, `DoorRTOS_ButtonISRCallback()`).
- **`Core/Src/door_rtos.c`**: objetos RTOS privados (`static`), wrappers de bus, tareas y funciones de bajo nivel (`fsm_*_ll_*`).
- **`Core/Src/main.c`**: inicialización de hardware generada por CubeMX, llamada a `DoorRTOS_Init()` y `osKernelStart()`.

---

## Estado general de hitos

### Fase previa (preparación)
- [x] **Hito 0:** Configuración base de FreeRTOS en CubeMX (`TIM11` para HAL, `SysTick` para FreeRTOS), rescate de módulos de P2 y renombrado a `practica3.ioc`.
- [x] **Hito 0.1:** Prueba de vida del kernel (`HAL_TIM_PeriodElapsedCallback` unificado + parpadeo en `StartDefaultTask`).
- [x] **Hito 0.2:** Prueba con dos tareas independientes (`osDelayUntil`, prioridades distintas y *FreeRTOS Task List*).

### Hoja de ruta de implementación
- [x] **Paso 1:** Creación de la estructura modular `door_rtos.h` y `door_rtos.c` (conectada en `main.c`).
- [x] **Paso 2:** Creación de los objetos de sincronización y protección de buses I2C1 y SPI1 mediante wrappers con mutex.
- [ ] **Paso 3:** Implementación y prueba aislada de **`AccelTask`** (200 Hz, ventana 200 muestras, FPU, semáforo de vibración, bloqueo en `OFF`) *(siguiente)*.
- [ ] **Paso 4:** Implementación y prueba aislada de **`RfidTask`** (sondeo 100 ms, SPI1 protegido, cola FIFO, antirepetición, bloqueo en `OFF`).
- [ ] **Paso 5:** Integración de `lib/` en el build, implementación de **`DoorTask`** (20 ms) e integración de **`fsm_button`** (con `EXTI0` en ambos flancos) y **`fsm_door`** (UIDs válidos, FLASH, alarma).
- [ ] **Paso 6:** Integración de **`fsm_blink`** y gestión completa de LEDs (azul de estado, verde 2 s al abrir/cerrar, rojo de alarma).
- [ ] **Paso 7:** Implementación de **`LogTask`**, `MessageBuffer`, `__io_putchar()` por ITM/SWV y los 5 logs obligatorios.
- [ ] **Paso 8:** Integración completa y validación funcional en placa (todos los requisitos de P1 + P2 + P3).
- [ ] **Paso 9:** Verificación temporal, estadísticas de CPU (`DWT->CYCCNT`), `vApplicationStackOverflowHook`, ajuste de stacks y **2 capturas obligatorias** (*FreeRTOS Task List* en `OFF` y `ARMED`).
- [ ] **Paso 10:** Mejoras opcionales (reserva estática, WCET, ahorro energético, etc.), memoria (`Practica3.pdf`) y entrega (`Practica3.zip`).

---

## Aspectos críticos a verificar durante los pasos
- Tamaños reales de stacks, cola RFID y `MessageBuffer`.
- Cumplimiento real de los deadlines ($R_i \le D_i$).
- Impacto de las escrituras/borrados de FLASH en el resto de tareas.
- Tiempo de cómputo de la ventana de 200 muestras del acelerómetro (con FPU).
- Prevención de lecturas repetidas cuando una tarjeta permanece sobre el MFRC522.
- Limpieza de avisos de vibración e identificadores obsoletos al cambiar de modo.
- Detección de ambos flancos del botón (`PA0`) y gestión del antirrebote.
- Tratamiento no bloqueante de colas y buffers llenos para no frenar tareas críticas.
