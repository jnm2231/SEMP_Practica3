fsm_door.c

Coordina:

El botón de usuario (pulsación corta / larga de 1 s / larga de 5 s).
El LED de estado (STATUS_OFF, STATUS_ON, STATUS_MANAGEMENT).
El lector RFID (encender/apagar, leer tarjeta, borrar lectura, comprobar/añadir/resetear tarjetas válidas).
El candado (leer si está abierto o cerrado, abrirlo o cerrarlo).
El detector de vibración y la alarma.

Tiene cuatro estados:

OFF (0): Apagado. Solo vigila el botón para saber si tiene que encenderse o entrar en gestión.
ARMED (1): Sistema encendido normal. Vigila vibraciones, botón y lector RFID.
ALARM (2): Ha saltado una vibración anómala. La alarma está encendida, ignora el botón y solo vigila el lector RFID esperando una tarjeta válida que apague la alarma.
MANAGEMENT (3): Modo gestión de claves. Vigila el botón (para borrar todas las claves o salir a OFF) y el lector RFID (para añadir tarjetas nuevas).

fsm_door_t

fsm_t f -> Estructura general que define la máquina de estados. Ponerla la primera en el struct permite hacer cast (fsm_door_t *instance = (fsm_door_t *)p_fsm;)
handled_press_id -> Guarda el id de la ultima pulsación procesada
press_id, press_duration, pressed, userid -> Variables para pasar lo que se leyó de las variables de condición a las variables de acción


Funciones de condición (entrada): Devuelven true o false, solo "leen"

has_new_press

Devuelve true si el botón está siendo pulsado y false si nno

management_press_ready

Si el botón esta siendo pulsado y lleva siendo pulsado mas de 5000 ms (DOOR_RESET_IDS_PRESSED_DURATION) borra las claves devolviendo true, si no devuelve false (apaga el sistema)

vibration_detected

Devuelve directamente lo que devuelva fsm_door_ll_check_vibration(). (void)p_fsm es para que no saque warning

has_userid

Actualiza el userid con fsm_door_ll_get_read_userid() y devuelve true si no es null

Funciones de acción (salida): Realizan una acción, "actúan"

switch_off

Iguala handled_press_id a press_id y apaga el indicador de estado (STATUS_OFF), el lector RFID (false) y el monitor de vibración (false).

handle_activation

Si press duration es mayor que 1000 (DOOR_MGMT_PRESSED_DURATION):
	Iguala handled_press_id a press_id, va al estado management, pone el led en modo management y activa el lector rfid.
	
Si no se cumple lo anterior y el botón no está pulsado
	Iguala handled_press_id a press_id, va al estado armado, pone el led en modo on, activa el rfid y activa el lector de vibraciones.
	
handle_management_press

Si la pulsada es mayor de 5000ms, borra las claves, si no va al estado OFF.

toggle_locker_if_valid

Comprueba si la tarjeta leida es valida y limpia la tarjeta del lector. Si es válida pone el candado al contrario de lo que ya tenía.

raise_alarm

Solo enciende el indicador de alarma poniendolo a true

check_alarm_tag

Si el rfid es válido, pone el indicador de alarma en false, liempa el userid, y limpia el flag de vibracion y pasa al estado armado.

add_userid

Añade la tarjeta leída a la lista de válidas y limpia la lectura pendiente.

fsm_trans_t door_transitions

Tabla de transiciones con las transiciones entre estados.

Funciones públicas

fsm_door_getInstance

Devuelve la dirección de static fsm_door_t door declarado al inicio.

fsm_door_init

Inicializa la maquina de estados de door, pone el press id a 0, pone el estado en off y desactiva el indicador de alrma

fsm_blink.c

Coordina:

El parpadeo periódico de una salida (como el LED de estado). 
El periodo total (period) y el tiempo encendido (on_time), permitiendo cambiarlos en marcha para que se apliquen cuando termine el ciclo actual. 
La función configurable de salida (set) con sus argumentos (set_args) y el modo invertido (invert). Permite varias instancias funcionando a la vez.

Tiene dos estados:

IDLE (0): Parado. Espera a que se pida empezar a parpadear (start_requested). BLINKING (1): Parpadeando. Controla el tiempo transcurrido del ciclo actual para encender o apagar la salida y aplicar cambios de periodo u on_time cuando acaba cada periodo.

fsm_blink_t

fsm_t f -> Estructura general que define la máquina de estados. Ponerla la primera en el struct permite hacer cast (fsm_blink_t *blink = (fsm_blink_t *)p_fsm;) fsm_blink_args_t args -> Copia propia de la configuración actual (set, set_args, period, on_time, invert) next_period, next_on_time -> Guardan los nuevos valores de period y on_time cuando se cambian en marcha, para aplicarlos al terminar el ciclo actual cycle_start -> Guarda el instante (tick) en el que empezó el ciclo de parpadeo actual start_requested, first_phase -> Flags internos para saber si se ha pedido arrancar el parpadeo y si estamos todavía en la primera parte del ciclo (antes de on_time)

Funciones de condición (entrada): Devuelven true o false, solo "leen"

start_requested

Devuelve true si se ha pedido empezar a parpadear (start_requested a true) y false si no.

always

Devuelve siempre true para que en estado BLINKING se compruebe el ciclo en cada fsm_fire. (void)p_fsm es para que no saque warning.

Funciones de acción (salida): Realizan una acción, "actúan"

set_phase

Función auxiliar interna. Calcula si elapsed es menor que on_time para actualizar first_phase y llama a args.set pasándole args.set_args y el valor first_phase != invert (si invert es true invierte la salida).

start_cycle

Pone start_requested a false, actualiza period y on_time con next_period y next_on_time, guarda la hora actual en cycle_start y llama a set_phase(blink, 0) para empezar el ciclo.

check_cycle

Calcula el tiempo transcurrido desde cycle_start (elapsed = fsm_blink_ll_get_time() - cycle_start).

Si elapsed es mayor o igual que period: Actualiza cycle_start, aplica los valores pendientes next_period y next_on_time, salta los ciclos perdidos usando elapsed % period manteniendo la fase sincronizada y llama a set_phase con esa fase.

Si no se cumple lo anterior y está en first_phase con elapsed mayor o igual que on_time: Llama a set_phase(blink, elapsed) para pasar a la segunda parte del ciclo.

fsm_trans_t blink_transitions

Tabla de transiciones con las transiciones entre estados.

Funciones públicas

fsm_blink_new

Comprueba que args y args->set no sean NULL y que period no sea 0. Reserva memoria con fsm_malloc, copia la configuración, inicializa next_period, next_on_time y start_requested a false, llama a fsm_init y devuelve &blink->f.

fsm_blink_destroy

Libera la memoria reservada llamando a fsm_free(p_fsm).

fsm_blink_set_period

Si period no es 0, guarda el nuevo valor en next_period para aplicarlo cuando termine el ciclo actual.

fsm_blink_set_on_time

Guarda el nuevo valor en next_on_time para aplicarlo cuando termine el ciclo actual.

fsm_blink_start_blinking

Si el estado actual es IDLE, pone start_requested a true. Si ya está parpadeando no hace nada.

fsm_blink_stop_blinking

Pone start_requested a false y pasa el estado a IDLE.

fsm_button.c

Coordina:

El estado consolidado de un botón con tiempo de anti-rebote (debounce_time). La detección de cambios tanto por polling (fsm_button_ll_is_pressed) como por flag de interrupción (fsm_button_ll_is_flag y fsm_button_ll_clear_flag). El identificador incremental de cada pulsación (pressed_id) y la duración de la pulsación actual o de la última terminada. Un callback opcional (change_cb) que avisa cuando hay un cambio fuera del anti-rebote. Permite varias instancias funcionando a la vez.

Tiene dos estados:

DEBOUNCING (0): Anti-rebote. Ignora cambios durante debounce_time desde la inicialización o desde el último cambio detectado. READY (1): Listo. En cada fsm_fire comprueba el flag y el estado del botón por si ha habido algún cambio.

fsm_button_t (definido en fsm_button.h)

fsm_t f -> Estructura general que define la máquina de estados. Ponerla la primera en el struct permite hacer cast (fsm_button_t *button = (fsm_button_t *)p_fsm;) button_id, debounce_time -> Identificador del botón y tiempo de anti-rebote last_change, now -> Instante del último cambio y tiempo actual leído para calcular duraciones y debounce pressed_id, duration, pressed -> Id incremental de la pulsación (empieza en 0), duración de la última pulsación terminada y estado consolidado actual del botón change_cb -> Puntero a la función callback opcional que se llama cuando cambia el botón

Funciones de condición (entrada): Devuelven true o false, solo "leen"

debounce_elapsed

Lee la hora actual en button->now y devuelve true si now - last_change es mayor o igual que debounce_time.

always

Devuelve siempre true para que en estado READY se llame a poll_button en cada fsm_fire. (void)p_fsm es para que no saque warning.

Funciones de acción (salida): Realizan una acción, "actúan"

read_button

Función auxiliar interna. Lee el flag (edge) y el estado actual del botón (level). Si acaba de terminar el debounce o edge está activo, limpia el flag. Si no hay flag y level coincide con pressed, sale sin hacer nada.

Si sí ha habido cambio: Invierte button->pressed. Si pasa a pulsado incrementa pressed_id y pone duration a 0; si pasa a suelto guarda en duration el tiempo now - last_change. Actualiza last_change = now, pasa al estado DEBOUNCING y, si change_cb no es NULL, llama a change_cb(button).

finish_debounce

Llama a read_button indicando que acaba de terminar el debounce (true), para limpiar el flag y comprobar si el botón ha cambiado.

poll_button

Actualiza button->now con fsm_button_ll_get_time() y llama a read_button con false.

fsm_trans_t button_transitions

Tabla de transiciones con las transiciones entre estados.

Funciones públicas

fsm_button_new

Reserva memoria con fsm_malloc para fsm_button_t y, si no es NULL, llama a fsm_button_init. Devuelve el puntero.

fsm_button_destroy

Libera la memoria reservada con fsm_free(p_fsm).

fsm_button_init

Inicializa la máquina de estados en DEBOUNCING, guarda button_id y debounce_time, lee la hora actual para last_change y now, pone pressed_id y duration a 0, guarda el estado inicial del botón en pressed, pone change_cb a NULL y limpia el flag del botón.

fsm_button_get_button_id

Devuelve p_fsm->button_id.

fsm_button_get_debounce_time

Devuelve p_fsm->debounce_time.

fsm_button_get_pressed_data

Si p_pressed_id no es NULL guarda ahí pressed_id. Si p_duration no es NULL guarda fsm_button_ll_get_time() - last_change si sigue pulsado, o duration si está suelto. Devuelve p_fsm->pressed.

fsm_button_set_change_cb

Guarda el puntero a la función callback en p_fsm->change_cb.

fsm_sample.c

Coordina:

El muestreo periódico genérico de un sensor (como el acelerómetro) mientras el sistema está encendido. Un buffer interno de tamaño sample_bytes reservado con fsm_malloc que se pasa igual a sample y a write. Las funciones configurables sample (para leer muestras) y write (para escribirlas) con sus argumentos (sample_args y write_args). Permite varias instancias funcionando a la vez.

Tiene dos estados:

IDLE (0): Apagado. Solo comprueba el estado del sistema para saber si tiene que empezar a muestrear. ACTIVE (1): Muestreando. Comprueba si el sistema se apaga y, si sigue encendido, dispara sample y write cada timeout ticks.

fsm_sample_t

fsm_t f -> Estructura general que define la máquina de estados. Ponerla la primera en el struct permite hacer cast (fsm_sample_t *p_sample = (fsm_sample_t *)p_fsm;) fsm_sample_args_t args -> Copia propia de la configuración (system_id, timeout, sample, sample_args, write, write_args, sample_bytes) buffer -> Puntero al bloque de memoria reservado con fsm_malloc(sample_bytes) donde sample guarda las lecturas y write las lee next_timeout -> Guarda el instante (tick) en el que toca hacer el siguiente muestreo

Funciones de condición (entrada): Devuelven true o false, solo "leen"

check_system_on

Llama a fsm_sample_ll_get_system_status(system_id) y devuelve true si es distinto de 0.

check_system_off

Llama a fsm_sample_ll_get_system_status(system_id) y devuelve true si es 0.

check_timeout

Lee la hora actual con fsm_sample_ll_get_time() y devuelve true si (int32_t)(now - next_timeout) >= 0.

Funciones de acción (salida): Realizan una acción, "actúan"

do_start

Calcula el primer vencimiento sumando la hora actual más timeout y lo guarda en next_timeout.

do_sample

Llama a sample(buffer, sample_args), luego a write(buffer, write_args) y suma timeout a next_timeout para mantener el periodo exacto.

fsm_trans_t g_sample_tt

Tabla de transiciones con las transiciones entre estados.

Funciones públicas

fsm_sample_new

Comprueba que data, sample y write no sean NULL y que sample_bytes y timeout no sean 0. Reserva memoria con fsm_malloc para fsm_sample_t y luego para buffer (si falla la segunda reserva libera la primera con fsm_free). Inicializa la máquina de estados, copia *data en args, pone next_timeout a 0 y devuelve (fsm_t *)p_fsm.

fsm_sample_destroy

Si f no es NULL, libera primero p_fsm->buffer y después p_fsm con fsm_free.