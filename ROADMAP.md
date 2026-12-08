# Roadmap — Práctica 3 (Cerradura Electrónica con FreeRTOS)

Guía paso a paso del desarrollo de la Práctica 3 sobre **STM32F411E-DISCO** con **FreeRTOS (CMSIS-RTOS v2)**.  
En cada hito se indica **qué se hace**, **qué se decide** y **qué debe quedar verificado** antes de pasar al siguiente.

---

## Estado general

- [x] **Hito 0:** Preparación del proyecto y configuración de FreeRTOS en CubeMX
- [x] **Hito 1:** Verificación de compilación y arranque del kernel (prueba de vida)
- [x] **Hito 2:** Prueba con dos tareas independientes y prioridades distintas
- [ ] **Hito 3:** Diseño de la arquitectura definitiva *(en curso)*
- [ ] **Hito 4:** Estructura del módulo RTOS + Mutex de buses compartidos (I2C y SPI) + inclusión de `lib/`
- [ ] **Hito 5:** Migración de periféricos a tareas (`AccelTask`, `ButtonTask`, `RfidTask`)
- [ ] **Hito 6:** Integración de `fsm_door` (`DoorTask`) y funciones de bajo nivel (`fsm_door_ll_*`)
- [ ] **Hito 7:** Señalización con LEDs (`LedTask` + `fsm_blink`) y logs obligatorios por ITM/SWV
- [ ] **Hito 8:** Estadísticas de CPU/pila (`DWT`), ajuste de stacks y capturas obligatorias
- [ ] **Hito 9:** Validación completa en placa y mejoras opcionales
- [ ] **Hito 10:** Redacción de memoria (`Practica3.pdf`) y entrega (`Practica3.zip`)

---

## Detalle de cada hito

### [x] Hito 0 — Preparación del proyecto y configuración base
- **Qué se hizo:**
  - Clonado del repositorio base de P2 en `SEMP_Practica3`, renombrado del proyecto y `.ioc` a `practica3.ioc`, y rescate de los módulos FSM terminados (`fsm_door`, `fsm_button`, `fsm_blink`, `fsm_sample`) y `flash_uid` desde la rama `juan-no-se-fia-de-mi`.
  - Configuración de FreeRTOS (CMSIS-RTOS v2) en CubeMX y documentación en `README3.md`.
- **Qué se decidió:**
  - Separar bases de tiempo: **HAL → TIM11**, **FreeRTOS → SysTick (1000 Hz)**.
  - Activar `USE_PREEMPTION`, `USE_MUTEXES`, `ENABLE_FPU`, `heap_4` (15 KiB), `CHECK_FOR_STACK_OVERFLOW = 2`, `GENERATE_RUN_TIME_STATS`, `USE_TRACE_FACILITY`, `RECORD_STACK_HIGH_ADDRESS` y `USE_NEWLIB_REENTRANT`.

---

### [x] Hito 1 — Arranque del kernel FreeRTOS (prueba de vida)
- **Qué se hizo:**
  - Unificación de `HAL_TIM_PeriodElapsedCallback` en `main.c` para que `TIM11` llame a `HAL_IncTick()` y `TIM10` mantenga su rama sin colisión.
  - Parpadeo simple de un LED dentro de `StartDefaultTask` usando `osDelay()`.
- **Verificación:** el proyecto compila sin errores, `HAL_Delay` antes del kernel no se bloquea y el planificador arranca.

---

### [x] Hito 2 — Dos tareas independientes y conceptos base de CMSIS-RTOS v2
- **Qué se hizo:**
  - Creación de una segunda tarea (`ledBlueTask`) con distinta prioridad y distinto periodo usando `osDelayUntil()`.
  - Activación de la vista **FreeRTOS Task List** en depuración (*Enable RTOS Proxy*).
- **Conceptos consolidados:**
  - *Handle* (`osThreadId_t`), TCB, pila independiente por tarea (en **bytes** en CMSIS-RTOS v2), prioridades con desalojo, `osDelay` vs `osDelayUntil` y por qué no usar `HAL_Delay` dentro de tareas.

---

### [ ] Hito 3 — Diseño de la arquitectura definitiva *(en curso)*
- **Qué se hace:**
  - Definir sobre papel el mapa completo del sistema antes de migrar la lógica de la cerradura.
- **Qué se decide en este hito:**
  1. **Lista de tareas** (mínimo 3, cada una con prioridad única), sus **periodos ($T_i$)**, **plazos estimados ($D_i$)** y **prioridades** siguiendo *Deadline Monotonic* (menor plazo → mayor prioridad).
  2. **Módulos TDD de P2 a reutilizar:** `fsm_door` (obligatorio) y elección sobre `fsm_button`, `fsm_blink` y `fsm_sample`.
  3. **Elementos de sincronización y comunicación:** mutex (I2C, SPI, botón), semáforo binario (ISR botón → tarea), cola (UIDs RFID → puerta) y *Event Flags* (activar/dormir sensores en `OFF` y señalizar vibración).
  4. **Organización del código y acceso a los recursos de sincronización:** encapsulación en módulo propio (`door_rtos.h/.c`) vs `main.c`/`freertos.c` (pregunta directa de la memoria).
- **Resultado esperado:** tabla de arquitectura cerrada y anotada en `README3.md`.

---

### [ ] Hito 4 — Módulo RTOS base, inclusión de `lib/` y Mutex de buses compartidos
- **Qué se hace:**
  - Configurar `lib/Inc` y `lib/Src` en el build de STM32CubeIDE (excluyendo `lib/ceedling/`).
  - Crear la estructura base del módulo RTOS (`door_rtos.h/.c` o lo decidido en Hito 3).
  - Crear los mutex con **herencia de prioridad (`osMutexPrioInherit`)** para **I2C1** y **SPI1**, y envolver las lecturas del acelerómetro y MFRC522 con `osMutexAcquire` / `osMutexRelease`.
- **Qué se decide:** timeouts adecuados para adquirir los mutex y política ante fallo de bus.
- **Verificación:** compila con `lib/` integrado y los mutex se crean y liberan correctamente.

---

### [ ] Hito 5 — Migración progresiva de sensores y entradas a tareas
Se implementa y prueba **uno por uno** para aislar posibles fallos:
- **5a. Acelerómetro (`AccelTask`):** muestreo periódico a **200 Hz** (`osDelayUntil(5)`), acceso a I2C1 protegido por `i2cMutex`, ventana de 200 muestras, eliminación de gravedad y cálculo del módulo con FPU (`sqrtf`), bloqueo total cuando el sistema está en `OFF`.
- **5b. Botón (`ButtonTask`):** configuración de interrupción `EXTI0` (flanco subida y bajada si usamos `fsm_button`), sincronización ISR → tarea con **semáforo binario**, integración de `fsm_button` protegido con `buttonMutex` para medir pulsaciones cortas (<1 s), medias (≥1 s) y largas (≥5 s).
- **5c. RFID (`RfidTask`):** sondeo periódico del MFRC522 por SPI1 protegido por `spiMutex`, envío del UID leído por **cola (`rfidQueue`)** con antirepetición, bloqueo total en `OFF`.
- **Verificación:** cada subsistema funciona de forma aislada antes de unirlos a `fsm_door`.

---

### [ ] Hito 6 — Integración de `fsm_door` (`DoorTask`) y capa de bajo nivel
- **Qué se hace:**
  - Implementar todas las funciones `fsm_door_ll_*` conectándolas con los objetos de FreeRTOS (cola RFID, `buttonMutex`, `systemEvents`, gestión de lista de UIDs válidos y guardado en Flash).
  - Crear `DoorTask` ejecutando `fsm_fire(fsm_door_getInstance())`.
- **Qué se decide:**
  - Tamaño máximo de la lista de UIDs válidos y persistencia (RAM / Flash).
  - Política al activar/desactivar alarma y al borrar identificadores en `MANAGEMENT`.
- **Verificación:** transiciones completas `OFF ↔ ARMED ↔ ALARM` y `OFF ↔ MANAGEMENT` (añadir y borrar tarjetas, desactivar alarma solo con RFID válido).

---

### [ ] Hito 7 — Señalización con LEDs (`LedTask`) y logs obligatorios por ITM/SWV
- **Qué se hace:**
  - Implementar `LedTask` con `fsm_blink` para el LED azul (`STATUS_OFF`, `STATUS_ON` 1 s/1 s, `STATUS_MANAGEMENT` 100 ms/100 ms), el LED verde (`LED4`, 2 s al abrir/cerrar) y el LED rojo (`LED5`, alarma).
  - Implementar `__io_putchar()` con `ITM_SendChar()` y configurar SWV en STM32CubeIDE.
  - Añadir los **5 mensajes de log obligatorios**:
    1. Alerta detectada.
    2. Nuevo identificador añadido.
    3. Borrado de identificadores.
    4. Apertura del candado.
    5. Cierre del candado.
- **Verificación:** los 4 LEDs reflejan exactamente el estado del sistema y los 5 logs aparecen en la *SWV ITM Data Console*.

---

### [ ] Hito 8 — Estadísticas de CPU/pila, ajuste de stacks y capturas obligatorias
- **Qué se hace:**
  - Implementar `configureTimerForRunTimeStats()` y `getRunTimeCounterValue()` (usando `DWT->CYCCNT` o un timer dedicado) en `freertos.c`.
  - Implementar `vApplicationStackOverflowHook()` para detectar desbordamientos.
  - Medir el uso real de pila (*Stack Usage* / *High Water Mark*) de cada tarea y ajustar los tamaños con margen de seguridad justificado.
  - Tomar las **2 capturas obligatorias de *FreeRTOS Task List***:
    1. Sistema en `OFF` (desactivado).
    2. Sistema en `ARMED` (activo tras pulsar el botón).
- **Verificación:** `Run Time (%)` muestra valores coherentes (casi 100% `IDLE` en `OFF`, reparto medible en `ARMED`) y ninguna pila se acerca al límite.

---

### [ ] Hito 9 — Validación integral y mejoras opcionales
- **Qué se hace:**
  - Batería completa de pruebas funcionales sobre la placa (todos los requisitos de P1 + P2 + P3).
  - Selección e implementación de **mejoras opcionales** del enunciado, por ejemplo:
    - Tarea dedicada de logs con **MessageBuffer** (`LogTask`).
    - **Reserva estática de memoria** en tareas y objetos RTOS.
    - Medición del **WCET ($C_i$)** de cada tarea y comprobación de planificabilidad ($R_i \le D_i$).
    - **Ahorro energético** (*Sleep* / *Tickless Idle*).
    - Impresión configurable por varias interfaces mediante macros (ITM / UART / USB).
    - Trazado avanzado (*Tracealyzer* / *SystemView*).
- **Qué se decide:** qué mejoras aportan más valor según el tiempo disponible.

---

### [ ] Hito 10 — Memoria y entrega final
- **Qué se hace:**
  - Redactar `Practica3.pdf` respondiendo de forma concisa a todas las preguntas del enunciado + las 2 capturas obligatorias.
  - Limpiar carpetas autogeneradas (`Debug/`, `Release/`, `lib/ceedling/build/`) y empaquetar `Practica3.zip` (incluyendo configuración de depuración `.launch`).
- **Verificación:** entrega compuesta únicamente por `Practica3.zip` y `Practica3.pdf`.
