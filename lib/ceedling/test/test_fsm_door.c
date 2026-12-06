#include "unity.h"

#define TEST_CASE(...)
#define TEST_RANGE(...)

#include "fsm.h"
#include "fsm_door.h"
#include "mock_test_fsm_door.h"

#include <stdlib.h>
#include <string.h>

bool g_pressed_status;
uint32_t g_pressed_duration;
uint32_t g_pressed_id;
int g_pressed_check_count;

/**
 * @file test_fsm_door.c
 * @author 
 * @author 
 * @brief Tests to develop new generic fsm_door
 * @version 0.1
 * @date 2026-11-10
 * 
 */

/**
 * @brief Stub or Callback for fsm_door_ll_get_pressed_data filling with values in global variables. 
 * 
 * @param[out] pressed_id Pointer to set the pressed_id value
 * @param[out] duration Pointer to set the duration value
 * @param[in] n Amount of calls to this function
 * 
 * @retval bool Button currently pressed or not
 */
bool stub_get_pressed_data(uint32_t* pressed_id, uint32_t* duration, int n) {
    if (pressed_id != NULL) {
        *pressed_id = g_pressed_id;
    }
    if (duration != NULL) {
        *duration = g_pressed_duration;
    }
    g_pressed_check_count++;
    return g_pressed_status;
}

/**
 * @brief Function called before each test to setup the common data. Ignore all low-level functions by default
 */
void setUp(void)
{
    fsm_door_ll_get_time_IgnoreAndReturn(0);
    fsm_door_ll_set_reader_Ignore();
    fsm_door_ll_get_read_userid_IgnoreAndReturn(NULL);
    fsm_door_ll_clear_read_userid_Ignore();
    fsm_door_ll_check_valid_userid_IgnoreAndReturn(false);
    fsm_door_ll_add_valid_userid_Ignore();
    fsm_door_ll_reset_valid_userid_Ignore();
    fsm_door_ll_locker_set_Ignore();
    fsm_door_ll_locker_get_IgnoreAndReturn(false);
    fsm_door_ll_set_status_indicator_Ignore();
    fsm_door_ll_set_alarm_indicator_Ignore();
    fsm_door_ll_set_vibration_monitoring_Ignore();
    fsm_door_ll_check_vibration_IgnoreAndReturn(false);
    fsm_door_ll_clear_vibration_Ignore();

    g_pressed_check_count = 0;
    g_pressed_status = false;
    g_pressed_duration = 0;
    g_pressed_id = 0;
    fsm_door_ll_get_pressed_data_StubWithCallback(stub_get_pressed_data);
}

/**
 * @brief Function called after each test to clean up everything.
 */
void tearDown(void)
{
}

/**
 * @brief Auxiliary function: set ON status
 *
 */
void aux_set_status_on(fsm_t* f)
{
    g_pressed_check_count = 0;
    g_pressed_status = false;
    g_pressed_duration = 0;
    g_pressed_id = 1;
    fsm_door_init(f);

    //Status: OFF

    g_pressed_status = true;
    g_pressed_duration = DOOR_MGMT_PRESSED_DURATION-1;
    g_pressed_id++;
    fsm_fire(f);

    //Button long released: nothing to be done
    g_pressed_status = false;
    fsm_fire(f);
}

/**
 * @brief Auxiliary function: set MANAGEMENT status
 *
 */
void aux_set_status_mgmt(fsm_t* f)
{
    g_pressed_check_count = 0;
    g_pressed_status = false;
    g_pressed_duration = 0;
    g_pressed_id = 1;
    fsm_door_init(f);

    //Status: OFF

    g_pressed_status = true;
    g_pressed_duration = DOOR_MGMT_PRESSED_DURATION;
    g_pressed_id++;
    fsm_fire(f);
}

 /**
 * @brief Auxiliary function: check in OFF status
 *
 */
void aux_check_status_off(fsm_t* f)
 {
    fsm_door_ll_get_time_StopIgnore();
    fsm_door_ll_set_reader_StopIgnore();
    fsm_door_ll_get_read_userid_StopIgnore();
    fsm_door_ll_clear_read_userid_StopIgnore();
    fsm_door_ll_check_valid_userid_StopIgnore();
    fsm_door_ll_add_valid_userid_StopIgnore();
    fsm_door_ll_reset_valid_userid_StopIgnore();
    fsm_door_ll_locker_set_StopIgnore();
    fsm_door_ll_locker_get_StopIgnore();
    fsm_door_ll_set_status_indicator_StopIgnore();
    fsm_door_ll_set_alarm_indicator_StopIgnore();
    fsm_door_ll_set_vibration_monitoring_StopIgnore();
    fsm_door_ll_check_vibration_StopIgnore();
    fsm_door_ll_clear_vibration_StopIgnore();

    fsm_fire(f);
}

/**
 * @brief Comprueba que la funcion de fsm_door_getInstance devuelve distinto de NULL
 *
 */
void test_fsm_door_getInstance_returnsNotNull(void)
{
    fsm_t* f = NULL;
    f = fsm_door_getInstance();

    TEST_ASSERT_NOT_NULL(f);
}

/**
 * @brief Comprueba que la funcion de fsm_door_init inicializa la máquina de estados y pregunta por el botón
 *
 */
void test_fsm_door_init_initializesTheFsmInstance(void)
{
    uint32_t g_pressed_id = 0;

    fsm_t* f = fsm_door_getInstance();
    memset(f, -2, sizeof(fsm_t));

    //Expect with NULL duration argument and any pressed_id address. Fill the pressed_id address with 0. Return false
    fsm_door_ll_get_pressed_data_StopIgnore();
    fsm_door_ll_get_pressed_data_ExpectAndReturn(NULL, NULL, false);
    fsm_door_ll_get_pressed_data_IgnoreArg_pressed_id();
    fsm_door_ll_get_pressed_data_ReturnThruPtr_pressed_id(&g_pressed_id);

    fsm_door_init(f);
}

/**
 * @brief Comprueba que fsm_fire con el sistema apagado no comprueba más que la pulsación
 *
 */
void test_fsm_fire_offCallsOnlyUserButtonPressed(void)
{
    fsm_t* f = fsm_door_getInstance();
    fsm_door_init(f);

    aux_check_status_off(f);

    TEST_ASSERT_GREATER_OR_EQUAL(1, g_pressed_check_count);
}

/**
 * @brief Comprueba que fsm_fire enciende el sistema apagado si se completa una nueva pulsación corta
 *
 * Encender el sistema implica:
 * - fsm_door_ll_set_status_indicator
 * - fsm_door_ll_set_reader
 * - fsm_door_ll_set_vibration_monitoring
 */
void test_fsm_door_fsmFireSetsStatusIndicatorOnWithShortPressedEnded()
{
    fsm_t* f = fsm_door_getInstance();

    g_pressed_id = 1;

    fsm_door_init(f);

    fsm_door_ll_set_status_indicator_StopIgnore();
    fsm_door_ll_set_reader_StopIgnore();
    fsm_door_ll_set_vibration_monitoring_StopIgnore();

    fsm_fire(f);

    TEST_ASSERT_GREATER_OR_EQUAL(1, g_pressed_check_count);

    g_pressed_check_count = 0;
    g_pressed_duration += 10;
    g_pressed_id++;
    g_pressed_status = true;
    fsm_fire(f);

    TEST_ASSERT_GREATER_OR_EQUAL(1, g_pressed_check_count);

    g_pressed_check_count = 0;
    g_pressed_duration += 100;
    fsm_fire(f);

    TEST_ASSERT_GREATER_OR_EQUAL(1, g_pressed_check_count);

    g_pressed_check_count = 0;
    g_pressed_status = false;
    g_pressed_duration += 150;
    fsm_door_ll_set_status_indicator_Expect(STATUS_ON);
    fsm_door_ll_set_reader_Expect(true);
    fsm_door_ll_set_vibration_monitoring_Expect(true);

    fsm_fire(f);

    TEST_ASSERT_GREATER_OR_EQUAL(1, g_pressed_check_count);
}

/**
 * @brief Comprueba que fsm_fire encendido va a apagado con una pulsación corta
 *
 */
void test_fsm_door_fsmFireOnGoesOffWithPressed()
{
    fsm_t* f = fsm_door_getInstance();

    aux_set_status_on(f);

    //Status: On

    g_pressed_status = true;
    g_pressed_id++;
    g_pressed_duration = DOOR_RESET_IDS_PRESSED_DURATION;

    fsm_door_ll_set_status_indicator_StopIgnore();
    fsm_door_ll_set_status_indicator_Expect(STATUS_OFF);
    fsm_door_ll_set_reader_StopIgnore();
    fsm_door_ll_set_reader_Expect(false);

    fsm_fire(f);

    // Status: off
    aux_check_status_off(f);
}

/**
 * @brief Comprueba que fsm_fire encendido lee un id no válido y no modifica el candado
 *
 */
void test_fsm_door_fsmFireOnWithInvalidIdNoSetLocker()
{
    fsm_t* f = fsm_door_getInstance();

    aux_set_status_on(f);

    //Status: On

    uint8_t userId[] = {0x01, 0x02, 0x03, 0x04};
    fsm_door_ll_get_read_userid_StopIgnore();
    fsm_door_ll_get_read_userid_IgnoreAndReturn(userId);
    fsm_door_ll_check_valid_userid_StopIgnore();
    fsm_door_ll_check_valid_userid_ExpectAndReturn(userId, false);
    fsm_door_ll_clear_read_userid_StopIgnore();
    fsm_door_ll_clear_read_userid_Expect();
    fsm_door_ll_locker_set_StopIgnore();

    fsm_fire(f);
}

/**
 * @brief Comprueba que fsm_fire encendido lee un id válido y modifica el candado
 *
 */
TEST_CASE(false)
TEST_CASE(true)
void test_fsm_door_fsmFireOnWithValidIdSetsLocker(bool locker)
{
    fsm_t* f = fsm_door_getInstance();

    aux_set_status_on(f);

    //Status: On

    uint8_t userId[] = {0x01, 0x02, 0x03, 0x04};
    fsm_door_ll_get_read_userid_StopIgnore();
    fsm_door_ll_get_read_userid_IgnoreAndReturn(userId);
    fsm_door_ll_check_valid_userid_StopIgnore();
    fsm_door_ll_check_valid_userid_ExpectAndReturn(userId, true);
    fsm_door_ll_clear_read_userid_StopIgnore();
    fsm_door_ll_clear_read_userid_Expect();
    fsm_door_ll_locker_get_StopIgnore();
    fsm_door_ll_locker_get_IgnoreAndReturn(locker);
    fsm_door_ll_locker_set_StopIgnore();
    fsm_door_ll_locker_set_Expect(!locker);

    fsm_fire(f);
}

/**
 * @brief Comprueba que fsm_fire encendido, si hay vibración fija la alarma
 *
 */
void test_fsm_door_fsmFireOnWithVibrationSetsAlarm()
{
    fsm_t* f = fsm_door_getInstance();

    aux_set_status_on(f);

    //Status: On
    fsm_door_ll_check_vibration_StopIgnore();
    fsm_door_ll_check_vibration_ExpectAndReturn(true);
    fsm_door_ll_set_alarm_indicator_Expect(true);

    fsm_fire(f);
}

/**
 * @brief Comprueba que fsm_fire encendido y con vibración, con id válido, limpia ids y alarma
 *
 */
void test_fsm_door_fsmFireOnWithVibrationReadValidIdClearAlarm()
{
    fsm_t* f = fsm_door_getInstance();

    aux_set_status_on(f);

    //Status: On
    fsm_door_ll_check_vibration_StopIgnore();
    fsm_door_ll_check_vibration_IgnoreAndReturn(true);
    fsm_fire(f);

    //Status: On with alarm
    uint8_t userid[] = {0x01, 0x02, 0x03, 0x04};
    fsm_door_ll_get_read_userid_StopIgnore();
    fsm_door_ll_get_read_userid_IgnoreAndReturn(userid);
    fsm_door_ll_check_valid_userid_StopIgnore();
    fsm_door_ll_check_valid_userid_ExpectAndReturn(userid, true);
    fsm_door_ll_set_alarm_indicator_StopIgnore();
    fsm_door_ll_set_alarm_indicator_Expect(false);
    fsm_door_ll_clear_read_userid_StopIgnore();
    fsm_door_ll_clear_read_userid_Expect();
    fsm_door_ll_clear_vibration_StopIgnore();
    fsm_door_ll_clear_vibration_Expect();
    fsm_door_ll_check_vibration_StopIgnore();
    fsm_door_ll_check_vibration_IgnoreAndReturn(false);

    fsm_fire(f);

    fsm_door_ll_get_read_userid_StopIgnore();
    fsm_door_ll_get_read_userid_IgnoreAndReturn(userid);
    fsm_door_ll_clear_read_userid_Ignore();
    fsm_door_ll_clear_vibration_Ignore();
    fsm_door_ll_check_valid_userid_IgnoreAndReturn(false);

    g_pressed_check_count = 0;
    fsm_fire(f);

    TEST_ASSERT_GREATER_OR_EQUAL(1, g_pressed_check_count);
}

/**
 * @brief Comprueba que fsm_fire encendido y con vibración, con lector ids con id no válido no cambia la alarma y limpia el id
 *
 */
void test_fsm_door_fsmFireOnWithVibrationNoValidIdClearId()
{
    fsm_t* f = fsm_door_getInstance();

    aux_set_status_on(f);

    //Status: On
    fsm_door_ll_check_vibration_StopIgnore();
    fsm_door_ll_check_vibration_IgnoreAndReturn(true);
    fsm_fire(f);

    //Status: On with alarm
    uint8_t userid[] = {0x01, 0x02, 0x03, 0x04};
    fsm_door_ll_get_read_userid_StopIgnore();
    fsm_door_ll_get_read_userid_IgnoreAndReturn(userid);
    fsm_door_ll_check_valid_userid_StopIgnore();
    fsm_door_ll_check_valid_userid_ExpectAndReturn(userid, false);
    fsm_door_ll_set_alarm_indicator_StopIgnore();   //NO ALARM
    fsm_door_ll_clear_read_userid_StopIgnore();
    fsm_door_ll_clear_read_userid_Expect();
    fsm_fire(f);

    fsm_door_ll_get_read_userid_StopIgnore();
    fsm_door_ll_get_read_userid_IgnoreAndReturn(NULL);
    fsm_door_ll_check_valid_userid_IgnoreAndReturn(false);
    fsm_door_ll_clear_read_userid_Ignore();

    g_pressed_check_count = 0;
    fsm_fire(f);
    TEST_ASSERT_EQUAL(0, g_pressed_check_count);
}

/**
 * @brief Comprueba que fsm_fire encendido y con vibración, con lector sin ids no comprueba ni hace nada
 *
 */
void test_fsm_door_fsmFireOnWithVibrationNoIdsDoNothing()
{
    fsm_t* f = fsm_door_getInstance();

    aux_set_status_on(f);

    //Status: On
    fsm_door_ll_check_vibration_StopIgnore();
    fsm_door_ll_check_vibration_IgnoreAndReturn(true);
    fsm_fire(f);

    //Status: On with alarm
    fsm_door_ll_get_read_userid_StopIgnore();
    fsm_door_ll_get_read_userid_IgnoreAndReturn(NULL);
    fsm_door_ll_check_valid_userid_StopIgnore();    //NO CHECK
    fsm_door_ll_set_alarm_indicator_StopIgnore();   //NO ALARM
    fsm_door_ll_clear_read_userid_StopIgnore();     //NO CLEAR IDS
    fsm_fire(f);

    g_pressed_check_count = 0;
    fsm_fire(f);
    TEST_ASSERT_EQUAL(0, g_pressed_check_count);
}

//on, vibración devuelve false, no hace nada, read_id check_id false limpia ids y no hace nada, read_id check_id true limpia ids y limpia alarma

/**
 * @brief Comprueba que fsm_fire pasa a gestión el sistema apagado si está en una pulsación larga
 *
 * Modo gestión del sistema implica:
 * - fsm_door_ll_set_status_indicator
 * - fsm_door_ll_set_reader
 */
void test_fsm_door_fsmFireSetsStatusIndicatorManagementWithLongPressedOngoing()
{
    fsm_t* f = fsm_door_getInstance();
    fsm_door_init(f);

    TEST_ASSERT_GREATER_OR_EQUAL(1, g_pressed_check_count);

    fsm_door_ll_set_status_indicator_StopIgnore();
    fsm_door_ll_set_reader_StopIgnore();
    fsm_door_ll_set_vibration_monitoring_StopIgnore();

    g_pressed_check_count = 0;
    fsm_fire(f);
    TEST_ASSERT_GREATER_OR_EQUAL(1, g_pressed_check_count);

    g_pressed_check_count = 0;
    g_pressed_duration = DOOR_MGMT_PRESSED_DURATION/2;
    g_pressed_id++;
    g_pressed_status = true;
    fsm_fire(f);
    TEST_ASSERT_GREATER_OR_EQUAL(1, g_pressed_check_count);

    g_pressed_check_count = 0;
    g_pressed_duration = DOOR_MGMT_PRESSED_DURATION-1;
    fsm_fire(f);
    TEST_ASSERT_GREATER_OR_EQUAL(1, g_pressed_check_count);

    g_pressed_check_count = 0;
    g_pressed_duration = DOOR_MGMT_PRESSED_DURATION;
    fsm_door_ll_set_status_indicator_Expect(STATUS_MANAGEMENT);
    fsm_door_ll_set_reader_Expect(true);
    fsm_fire(f);
    TEST_ASSERT_GREATER_OR_EQUAL(1, g_pressed_check_count);
}

/**
 * @brief Comprueba que fsm_fire en gestión va a apagado con una pulsación corta
 *
 */
void test_fsm_door_fsmFireInMgmtOffWithShortPressedReleased()
{
    fsm_t* f = fsm_door_getInstance();

    aux_set_status_mgmt(f);

    //Status: Management

    //Button long released: nothing to be done
    g_pressed_status = false;
    fsm_fire(f);

    g_pressed_status = true;
    g_pressed_id++;
    g_pressed_duration = DOOR_RESET_IDS_PRESSED_DURATION-1;
    fsm_fire(f);

    g_pressed_status = false;
    fsm_door_ll_set_status_indicator_StopIgnore();
    fsm_door_ll_set_status_indicator_Expect(STATUS_OFF);
    fsm_door_ll_set_reader_StopIgnore();
    fsm_door_ll_set_reader_Expect(false);
    fsm_fire(f);

    // Status: off
    aux_check_status_off(f);
}

/**
 * @brief Comprueba que fsm_fire en gestión resetea los identificadores si hay una pulsación larga al soltar
 *
 */
void test_fsm_door_fsmFireInMgmtResetUseridsWithLongPressedEnded()
{
    fsm_t* f = fsm_door_getInstance();

    aux_set_status_mgmt(f);

    //Status: Management

    //Button long pressed: nothing to be done
    g_pressed_duration += DOOR_MGMT_PRESSED_DURATION;
    fsm_fire(f);

    //Button long pressed: nothing to be done
    g_pressed_duration += DOOR_RESET_IDS_PRESSED_DURATION;
    fsm_fire(f);

    //Button long released: nothing to be done
    g_pressed_status = false;
    fsm_fire(f);

    //Button short pressed: nothing to be done
    g_pressed_status = true;
    g_pressed_duration = 100;
    g_pressed_id++;
    fsm_fire(f);

    //Button long pressed: Expect reset ids
    g_pressed_status = true;
    g_pressed_duration = DOOR_RESET_IDS_PRESSED_DURATION;
    fsm_door_ll_reset_valid_userid_Expect();
    fsm_fire(f);

    //Button long released: nothing to be done
    g_pressed_status = false;
    fsm_fire(f);
}

/**
 * @brief Comprueba que fsm_fire en gestión añade nuevo identificador si hay un identificador
 *
 */
void test_fsm_door_fsmFireInMgmtAddUseridWithReadUserId()
{
    fsm_t* f = fsm_door_getInstance();

    aux_set_status_mgmt(f);

    //Status: Management

    //Button long released: nothing to be done
    g_pressed_status = false;
    fsm_fire(f);

    uint8_t userId[] = {0x01, 0x02, 0x03, 0x04};
    fsm_door_ll_get_read_userid_StopIgnore();
    fsm_door_ll_get_read_userid_IgnoreAndReturn(userId);
    fsm_door_ll_add_valid_userid_StopIgnore();
    fsm_door_ll_add_valid_userid_Expect(userId);
    fsm_door_ll_clear_read_userid_StopIgnore();
    fsm_door_ll_clear_read_userid_Expect();
    fsm_fire(f);
}

/**
 * @brief Comprueba que fsm_fire en gestión si no hay identificador no hace nada
 *
 */
void test_fsm_door_fsmFireInMgmtNoUseridNothingToDo()
{
    fsm_t* f = fsm_door_getInstance();

    aux_set_status_mgmt(f);

    //Status: Management

    //Button long released: nothing to be done
    g_pressed_status = false;
    fsm_fire(f);

    fsm_door_ll_get_read_userid_IgnoreAndReturn(NULL);
    fsm_fire(f);
}


