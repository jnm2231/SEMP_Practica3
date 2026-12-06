#include "unity.h"

#define TEST_CASE(...)

#include "fsm.h"
#include "fsm_button.h"
#include "mock_test_fsm_button.h"

#include <stdlib.h>
#include <string.h>


/**
 * @file test_fsm_button.c
 * @author 
 * @author 
 * @brief Tests for fsm_button module
 * @version 0.1
 * @date 2026-10-28
 * 
 */

/**
 * @brief Stub or Callback for fsm_malloc that calls real malloc. 
 * 
 * @param[in] s Amount of bytes to allocate
 * @param[in] n Amount of calls to this function
 * 
 * @return pointer to allocated memory if success; NULL if fails
 * 
 */
static void* cb_malloc(size_t s, int n) {
    return malloc(s);
}

/**
 * @brief Stub or Callback for fsm_malloc that calls real malloc. 
 * 
 * @param[in] s Amount of bytes to allocate
 * @param[in] n Amount of calls to this function
 * 
 * @return pointer to allocated memory if success; NULL if fails
 * 
 */
static void* cb_static_malloc(size_t s, int n) {
    static fsm_button_t f; 
    return &f;
}

/**
 * @brief Stub or Callback for fsm_free that calls real free. 
 * 
 * @param[in] p Pointer to allocated memory to free
 * @param[in] n Amount of calls to this function
 * 
 */
static void cb_free(void* p, int n) {
    return free(p);
}

void setUp(void)
{
}

void tearDown(void)
{
}

/**
 * @brief Comprueba que fsm_button_new llama a malloc. Si falla, devuelve NULL.
 *
 */
void test_fsm_button_new_returnsNullWhenMallocNull()
{
  fsm_button_t* f = (fsm_button_t*)1;

  fsm_malloc_ExpectAnyArgsAndReturn(NULL);
  f = fsm_button_new(100, 0);

  TEST_ASSERT_NULL(f);
}

/**
 * @brief Comprueba que fsm_button_destroy llama a free
 *
 */
void test_fsm_button_destroy_callsFree()
{
  fsm_button_t* f = (fsm_button_t*)1;

  fsm_free_Expect(f);
  fsm_button_destroy(f);
}

/**
 * @brief Comprueba que fsm_button_new llama a malloc. Si es correcto, comprueba que inicializa fsm
 *
 */
void test_fsm_button_new_notNullWhenMallocNotNullAndFSMisInitialized()
{
  fsm_button_t* exp_f;
  fsm_button_t* f = (fsm_button_t*)1;

  fsm_button_ll_get_time_IgnoreAndReturn(0);
  fsm_button_ll_clear_flag_Ignore();
  fsm_button_ll_is_flag_IgnoreAndReturn(false);
  fsm_button_ll_is_pressed_IgnoreAndReturn(false);
  fsm_malloc_AddCallback(cb_static_malloc);
  fsm_malloc_ExpectAndReturn(sizeof(fsm_button_t), NULL); //Ignore return value

  exp_f = cb_static_malloc(sizeof(fsm_button_t), 0);
  memset(exp_f, -2, sizeof(fsm_button_t));

  f = fsm_button_new(100, 0);

  TEST_ASSERT_EQUAL(exp_f, f);
  uint32_t state = fsm_get_state(&(f->f));
  TEST_ASSERT_GREATER_OR_EQUAL_INT(0, state);
}

/**
 * @brief Si fsm_button_new es correcto, comprueba que llama a fsm_button_ll_is_pressed con el button_id pasado
 *
 */
TEST_CASE(0)
TEST_CASE(10)
void test_fsm_button_new_notNullWhenMallocNotNullAndCallsIsPressed(uint32_t button_id)
{
  fsm_button_t* f = NULL;

  fsm_button_ll_get_time_IgnoreAndReturn(0);
  fsm_button_ll_clear_flag_Ignore();
  fsm_button_ll_is_flag_IgnoreAndReturn(false);
  fsm_button_ll_is_pressed_ExpectAndReturn(button_id, false);
  fsm_malloc_StubWithCallback(cb_static_malloc);

  f = fsm_button_new(100, button_id);

  TEST_ASSERT_NOT_NULL(f);
}

/**
 * @brief Si fsm_button_new es correcto, comprueba que llama a fsm_button_ll_get_time
 *
 */
void test_fsm_button_new_notNullWhenMallocNotNullAndCallsGetTime()
{
  fsm_button_t* f = NULL;

  fsm_button_ll_get_time_ExpectAndReturn(0);
  fsm_button_ll_clear_flag_Ignore();
  fsm_button_ll_is_flag_IgnoreAndReturn(false);
  fsm_button_ll_is_pressed_IgnoreAndReturn(false);
  fsm_malloc_StubWithCallback(cb_static_malloc);

  f = fsm_button_new(100, 0);

  TEST_ASSERT_NOT_NULL(f);
}

/**
 * @brief En fsm_button_new con malloc correcto, devuelve un valor correcto de debounce_time
 *
 */
TEST_CASE(0)
TEST_CASE(10)
void test_fsm_button_new_notNullAndSetsDebounceTime(uint32_t debounce_time)
{
  fsm_button_t* f = NULL;

  fsm_button_ll_get_time_IgnoreAndReturn(0);
  fsm_button_ll_is_pressed_IgnoreAndReturn(0);
  fsm_button_ll_clear_flag_Ignore();
  fsm_button_ll_is_flag_IgnoreAndReturn(false);
  fsm_malloc_StubWithCallback(cb_static_malloc);

  f = fsm_button_new(debounce_time, 0);

  TEST_ASSERT_NOT_NULL(f);
  TEST_ASSERT_EQUAL(debounce_time, fsm_button_get_debounce_time(f));
}

/**
 * @brief En fsm_button_new con malloc correcto, devuelve un valor correcto de button_id
 *
 */
TEST_CASE(0)
TEST_CASE(10)
void test_fsm_button_new_notNullAndSetsButtonId(uint32_t button_id)
{
  fsm_button_t* f = NULL;

  fsm_button_ll_get_time_IgnoreAndReturn(0);
  fsm_button_ll_is_pressed_IgnoreAndReturn(0);
  fsm_button_ll_clear_flag_Ignore();
  fsm_button_ll_is_flag_IgnoreAndReturn(false);
  fsm_malloc_StubWithCallback(cb_static_malloc);

  f = fsm_button_new(100, button_id);

  TEST_ASSERT_NOT_NULL(f);
  TEST_ASSERT_EQUAL(button_id, fsm_button_get_button_id(f));
}

/**
 * @brief En fsm_button_new con malloc correcto, devuelve un valor correcto de get_pressed, con duracion 0 y pressed_id 0
 *
 */
TEST_CASE(false)
TEST_CASE(true)
void test_fsm_button_new_setsPressed(bool pressed)
{
  fsm_button_t* f = NULL;
  uint32_t duration;
  uint32_t pressed_id;

  fsm_button_ll_get_time_IgnoreAndReturn(0);
  fsm_button_ll_is_pressed_IgnoreAndReturn(pressed);
  fsm_button_ll_clear_flag_Ignore();
  fsm_button_ll_is_flag_IgnoreAndReturn(false);
  fsm_malloc_StubWithCallback(cb_static_malloc);

  f = fsm_button_new(100, 0);

  TEST_ASSERT_EQUAL(pressed, fsm_button_get_pressed_data(f, &pressed_id, &duration));
  TEST_ASSERT_EQUAL(0, duration);
  TEST_ASSERT_EQUAL(0, pressed_id);
}

/**
 * @brief En fsm_button_new con malloc correcto, con tiempo inicial distinto de 0, devuelve un valor correcto de get_pressed, con duracion 0 y pressed_id 0
 *
 */
TEST_CASE(false)
TEST_CASE(true)
void test_fsm_button_new_getPressedCalculatesDurationIndependentOfInitialTime(bool pressed)
{
  fsm_button_t* f = NULL;
  uint32_t duration;
  uint32_t pressed_id;

  fsm_button_ll_get_time_IgnoreAndReturn(100);
  fsm_button_ll_is_pressed_IgnoreAndReturn(pressed);
  fsm_button_ll_clear_flag_Ignore();
  fsm_button_ll_is_flag_IgnoreAndReturn(false);
  fsm_malloc_StubWithCallback(cb_static_malloc);

  f = fsm_button_new(100, 0);

  TEST_ASSERT_EQUAL(pressed, fsm_button_get_pressed_data(f, &pressed_id, &duration));
  TEST_ASSERT_EQUAL(0, duration);
  TEST_ASSERT_EQUAL(0, pressed_id);
}

/**
 * @brief Crea fsm_button. Comprueba que los argumentos de fsm_button_get_pressed_data pueden ser NULL y no pasa nada
 *
 */
void test_fsm_button_get_pressed_data_getPressedDataAllowsNullArguments()
{
  fsm_button_t* f = NULL;
  uint32_t duration;
  uint32_t pressed_id;

  fsm_button_ll_get_time_IgnoreAndReturn(0);
  fsm_button_ll_is_pressed_IgnoreAndReturn(false);
  fsm_button_ll_clear_flag_Ignore();
  fsm_button_ll_is_flag_IgnoreAndReturn(false);
  fsm_malloc_StubWithCallback(cb_static_malloc);

  f = fsm_button_new(100, 0);

  TEST_ASSERT_EQUAL(false, fsm_button_get_pressed_data(f, &pressed_id, NULL));
  TEST_ASSERT_EQUAL(false, fsm_button_get_pressed_data(f, NULL, &duration));
  TEST_ASSERT_EQUAL(false, fsm_button_get_pressed_data(f, NULL, NULL));
}

/**
 * @brief Inicializa fsm_button con un valor de fsm_button_ll_is_pressed y un valor de debounce_time distinto de 0.
 *        Se llama a fsm_fire varias veces un instante antes de que pase ese tiempo.
 *        fsm_button_get_pressed_data devuelve el viejo valor.
 *        En el caso de empezar pulsado la duración es debounce_time-1. En el caso de empezar sin pulsar, la duración es 0.
 *        En la espera no se puede llamar a ninguna de las funciones de comprobación de botón ni la de limpiar el flag.
 */
TEST_CASE(false)
TEST_CASE(true)
void test_fsm_button_get_pressed_data_returnsOldValueAndCorrectDurationBeforeDebounceTime(uint32_t pressed)
{
  fsm_button_t* f = NULL;
  uint32_t debounce_time;
  uint32_t duration;
  uint32_t exp_duration;
  uint32_t pressed_id;

  fsm_button_ll_get_time_IgnoreAndReturn(0);
  fsm_button_ll_is_pressed_IgnoreAndReturn(pressed);
  fsm_button_ll_clear_flag_Ignore();
  fsm_button_ll_is_flag_IgnoreAndReturn(false);
  fsm_malloc_StubWithCallback(cb_static_malloc);

  debounce_time = 100;
  f = fsm_button_new(debounce_time, 0);

  fsm_button_ll_is_flag_StopIgnore();
  fsm_button_ll_is_pressed_StopIgnore();
  fsm_button_ll_clear_flag_StopIgnore();

  for (uint32_t t = debounce_time/4-1; t < debounce_time; t += debounce_time/4) {
    fsm_button_ll_get_time_IgnoreAndReturn(t);
    exp_duration = pressed ? t : 0;
    fsm_fire(&(f->f));
    fsm_button_get_pressed_data(f, NULL, &duration);
    TEST_ASSERT_EQUAL(pressed, fsm_button_get_pressed_data(f, NULL, &duration));
    TEST_ASSERT_EQUAL(exp_duration, duration);
  }
}

/**
 * @brief Crea fsm_button con un valor de fsm_button_ll_is_pressed y un valor de debounce_time distinto de 0.
 *        Se activa el flag de button_id y se llama a fsm_fire durante el debounce_time.
 *        fsm_button_ll_is_pressed sigue devolviendo lo mismo.
 *        Se compruena que fsm_button_get_pressed_data devuelve el viejo valor.
 *        Se pone que el tiempo avanza a debounce_time y se comprueba que se vaya a llamar a la limpieza del flag.
 *        Se desactiva el flag de button_id y se llama a fsm_fire.
 *        fsm_button_ll_is_pressed sigue devolviendo lo mismo.
 *        Se comprueba que fsm_button_get_pressed_data devuelve el viejo valor.
 *        En el caso de empezar pulsado la duración es el tiempo actual.
 *        En el caso de empezar sin pulsar, la duración es 0.
 */
TEST_CASE(false)
TEST_CASE(true)
void test_fsm_button_get_pressed_data_returnsOldValueIfFlagEnabledBeforeDebounceTime(uint32_t pressed)
{
  fsm_button_t* f = NULL;
  uint32_t debounce_time;
  uint32_t duration;
  uint32_t exp_duration;
  uint32_t pressed_id;

  fsm_button_ll_get_time_IgnoreAndReturn(0);
  fsm_button_ll_is_pressed_IgnoreAndReturn(pressed);
  fsm_button_ll_clear_flag_Ignore();
  fsm_button_ll_is_flag_IgnoreAndReturn(true);
  fsm_malloc_StubWithCallback(cb_static_malloc);

  debounce_time = 100;
  f = fsm_button_new(debounce_time, 0);

  fsm_button_ll_clear_flag_StopIgnore();

  for (uint32_t t = debounce_time/4-1; t < debounce_time; t += debounce_time/4) {
    fsm_button_ll_get_time_StopIgnore();
    fsm_button_ll_get_time_IgnoreAndReturn(t);

    fsm_fire(&(f->f));
    TEST_ASSERT_EQUAL(pressed, fsm_button_get_pressed_data(f, &pressed_id, &duration));
  }

  fsm_button_ll_clear_flag_Expect(0);

  fsm_button_ll_get_time_StopIgnore();
  fsm_button_ll_get_time_IgnoreAndReturn(debounce_time);
  fsm_button_ll_is_flag_StopIgnore();
  fsm_button_ll_is_flag_IgnoreAndReturn(false);
  fsm_fire(&(f->f));

  exp_duration = pressed ? debounce_time : 0;
  TEST_ASSERT_EQUAL(pressed, fsm_button_get_pressed_data(f, &pressed_id, &duration));
  TEST_ASSERT_EQUAL(exp_duration, duration);

  for (uint32_t t = debounce_time/4-1; t < debounce_time; t += debounce_time/4) {
    fsm_button_ll_get_time_StopIgnore();
    fsm_button_ll_get_time_IgnoreAndReturn(debounce_time + t);

    fsm_fire(&(f->f));
    fsm_button_get_pressed_data(f, &pressed_id, &duration);
    TEST_ASSERT_EQUAL(pressed, fsm_button_get_pressed_data(f, &pressed_id, &duration));
    exp_duration = pressed ? debounce_time + t : 0;
    TEST_ASSERT_EQUAL(exp_duration, duration);
  }
}

/**
 * @brief Crea fsm_button con un valor de fsm_button_ll_is_pressed y un valor de debounce_time distinto de 0.
 *        Se llama a fsm_fire pasado ese tiempo.
 *        fsm_button_ll_is_pressed cambia y se llama a fsm_fire pasado más tiempo.
 *        fsm_button_get_pressed_data devuelve el nuevo valor.
 *        Valor esperado de duración: si estaba pulsado y se suelta, el tiempo transcurrido desde el inicio. Al revés, 0.
 *        Valor esperado de pressed_id: si estaba pulsado y se suelta, 0. Al revés, 1 (nueva pulsación).
 */
TEST_CASE(false)
TEST_CASE(true)
void test_fsm_button_get_pressed_data_returnsTheNewValueIfPressedChangeAfterDebounceTime(uint32_t pressed)
{
  fsm_button_t* f;
  uint32_t debounce_time;
  uint32_t duration;
  uint32_t exp_duration;
  uint32_t pressed_id;
  uint32_t exp_pressed_id;

  fsm_button_ll_get_time_IgnoreAndReturn(0);
  fsm_button_ll_is_pressed_IgnoreAndReturn(pressed);
  fsm_button_ll_clear_flag_Ignore();
  fsm_button_ll_is_flag_IgnoreAndReturn(false);
  fsm_malloc_StubWithCallback(cb_static_malloc);

  debounce_time = 100;
  f = fsm_button_new(debounce_time, 0);
  fsm_button_ll_get_time_StopIgnore();
  fsm_button_ll_get_time_IgnoreAndReturn(debounce_time);
  fsm_fire(&(f->f));

  fsm_button_ll_is_pressed_StopIgnore();
  fsm_button_ll_is_pressed_IgnoreAndReturn(!pressed);
  fsm_fire(&(f->f));

  exp_duration = pressed ? debounce_time : 0;
  exp_pressed_id = pressed ? 0 : 1;
  TEST_ASSERT_EQUAL((!pressed), fsm_button_get_pressed_data(f, &pressed_id, &duration));
  TEST_ASSERT_EQUAL(exp_duration, duration);
  TEST_ASSERT_EQUAL(exp_pressed_id, pressed_id);
}

/**
 * @brief Crea fsm_button con un valor de fsm_button_ll_is_pressed y un valor de debounce_time distinto de 0.
 *        Se llama a fsm_fire pasado ese tiempo.
 *        fsm_button_ll_is_pressed cambia y se llama a fsm_fire pasado más tiempo.
 *        Pasa como argumento fsm
 */
TEST_CASE(false)
TEST_CASE(true)
void test_fsm_button_get_pressed_data_callsCallbackIfPressedChangeAfterDebounceTime(uint32_t pressed)
{
  fsm_button_t* f;
  uint32_t debounce_time;
  uint32_t duration;
  uint32_t exp_duration;
  uint32_t pressed_id;
  uint32_t exp_pressed_id;

  fsm_button_ll_get_time_IgnoreAndReturn(0);
  fsm_button_ll_is_pressed_IgnoreAndReturn(pressed);
  fsm_button_ll_clear_flag_Ignore();
  fsm_button_ll_is_flag_IgnoreAndReturn(false);
  fsm_malloc_StubWithCallback(cb_static_malloc);

  debounce_time = 100;
  f = fsm_button_new(debounce_time, 0);
  fsm_button_set_change_cb(f, button1_cb);

  fsm_button_ll_get_time_StopIgnore();
  fsm_button_ll_get_time_IgnoreAndReturn(debounce_time);
  fsm_fire(&(f->f));

  button1_cb_Expect(f);

  fsm_button_ll_is_pressed_StopIgnore();
  fsm_button_ll_is_pressed_IgnoreAndReturn(!pressed);
  fsm_fire(&(f->f));

  exp_duration = pressed ? debounce_time : 0;
  exp_pressed_id = pressed ? 0 : 1;
  TEST_ASSERT_EQUAL((!pressed), fsm_button_get_pressed_data(f, &pressed_id, &duration));
  TEST_ASSERT_EQUAL(exp_duration, duration);
  TEST_ASSERT_EQUAL(exp_pressed_id, pressed_id);
}

/**
 * @brief Crea fsm_button con un valor de fsm_button_ll_is_pressed y un valor de debounce_time distinto de 0.
 *        Se llama a fsm_fire pasado ese tiempo.
 *        Se activa el flag y se llama a fsm_fire pasado más tiempo.
 *        fsm_button_get_pressed_data devuelve el nuevo valor.
 *        Valor esperado de duración: si estaba pulsado y se suelta, el tiempo transcurrido desde el inicio. Al revés, 0.
 *        Valor esperado de pressed_id: si estaba pulsado y se suelta, 0. Al revés, 1 (nueva pulsación).
 */
TEST_CASE(false)
TEST_CASE(true)
void test_fsm_button_get_pressed_data_returnsTheNewValueIfFlagSetAfterDebounceTime(uint32_t pressed)
{
  fsm_button_t* f;
  uint32_t debounce_time;
  uint32_t duration;
  uint32_t exp_duration;
  uint32_t pressed_id;
  uint32_t exp_pressed_id;

  fsm_button_ll_get_time_IgnoreAndReturn(0);
  fsm_button_ll_is_pressed_IgnoreAndReturn(pressed);
  fsm_button_ll_clear_flag_Ignore();
  fsm_button_ll_is_flag_IgnoreAndReturn(false);
  fsm_malloc_StubWithCallback(cb_static_malloc);

  debounce_time = 100;
  f = fsm_button_new(debounce_time, 0);
  fsm_button_ll_get_time_StopIgnore();
  fsm_button_ll_get_time_IgnoreAndReturn(debounce_time);
  fsm_fire(&(f->f));

  fsm_button_ll_is_flag_StopIgnore();
  fsm_button_ll_is_flag_IgnoreAndReturn(true);
  fsm_fire(&(f->f));

  exp_duration = pressed ? debounce_time : 0;
  exp_pressed_id = pressed ? 0 : 1;
  TEST_ASSERT_EQUAL((!pressed), fsm_button_get_pressed_data(f, &pressed_id, &duration));
  TEST_ASSERT_EQUAL(exp_duration, duration);
  TEST_ASSERT_EQUAL(exp_pressed_id, pressed_id);
}

/**
 * @brief Crea fsm_button con un valor de fsm_button_ll_is_pressed y un valor de debounce_time.
 *        fsm_button_ll_is_pressed cambia y se llama a fsm_fire (una vez) pasado un tiempo.
 *        fsm_button_get_pressed_data devuelve el nuevo valor.
 *        Valor esperado de duración: si estaba pulsado y se suelta, el tiempo transcurrido desde el inicio. Al revés, 0.
 *        Valor esperado de pressed_id: si estaba pulsado y se suelta, 0. Al revés, 1 (nueva pulsación).
 */
TEST_CASE(0,false)
TEST_CASE(0,true)
TEST_CASE(100,false)
TEST_CASE(100,true)
void test_fsm_button_get_pressed_data_returnsTheNewValueIfPressedChangeAfterDebounceTimeWithOneFSMFire(uint32_t debounce_time, uint32_t pressed)
{
  fsm_button_t* f;
  uint32_t duration;
  uint32_t exp_duration;
  uint32_t pressed_id;
  uint32_t exp_pressed_id;

  fsm_button_ll_get_time_IgnoreAndReturn(0);
  fsm_button_ll_is_pressed_IgnoreAndReturn(pressed);
  fsm_button_ll_clear_flag_Ignore();
  fsm_button_ll_is_flag_IgnoreAndReturn(false);
  fsm_malloc_StubWithCallback(cb_static_malloc);

  f = fsm_button_new(debounce_time, 0);
  fsm_button_ll_get_time_StopIgnore();
  fsm_button_ll_get_time_IgnoreAndReturn(debounce_time);
  fsm_button_ll_is_pressed_StopIgnore();
  fsm_button_ll_is_pressed_IgnoreAndReturn(!pressed);
  fsm_fire(&(f->f));

  exp_duration = pressed ? debounce_time : 0;
  exp_pressed_id = pressed ? 0 : 1;
  TEST_ASSERT_EQUAL((!pressed), fsm_button_get_pressed_data(f, &pressed_id, &duration));
  TEST_ASSERT_EQUAL(exp_duration, duration);
  TEST_ASSERT_EQUAL(exp_pressed_id, pressed_id);
}

/**
 * @brief Crea fsm_button con un valor de fsm_button_ll_is_pressed y un valor de debounce_time.
 *        Se activa el flag y se llama a fsm_fire pasado debounce_time.
 *        fsm_button_get_pressed_data devuelve el nuevo valor.
 *        Valor esperado de duración: si estaba pulsado y se suelta, el tiempo transcurrido desde el inicio (debounce_time). Al revés, 0.
 *        Valor esperado de pressed_id: si estaba pulsado y se suelta, 0. Al revés, 1 (nueva pulsación).
 */
TEST_CASE(100,false)
TEST_CASE(100,true)
void test_fsm_button_get_pressed_data_returnsTheNewValueIfFlagSetAfterDebounceTimeWithOneFSMFire(uint32_t debounce_time, uint32_t pressed)
{
  fsm_button_t* f;
  uint32_t duration;
  uint32_t exp_duration;
  uint32_t pressed_id;
  uint32_t exp_pressed_id;

  fsm_button_ll_get_time_IgnoreAndReturn(0);
  fsm_button_ll_is_pressed_IgnoreAndReturn(pressed);
  fsm_button_ll_clear_flag_Ignore();
  fsm_button_ll_is_flag_IgnoreAndReturn(false);
  fsm_malloc_StubWithCallback(cb_static_malloc);

  f = fsm_button_new(debounce_time, 0);
  fsm_button_ll_get_time_StopIgnore();
  fsm_button_ll_get_time_IgnoreAndReturn(debounce_time);
  fsm_fire(&(f->f));

  fsm_button_ll_is_flag_StopIgnore();
  fsm_button_ll_is_flag_IgnoreAndReturn(true);
  fsm_fire(&(f->f));

  exp_duration = pressed ? debounce_time : 0;
  exp_pressed_id = pressed ? 0 : 1;
  TEST_ASSERT_EQUAL((!pressed), fsm_button_get_pressed_data(f, &pressed_id, &duration));
  TEST_ASSERT_EQUAL(exp_duration, duration);
  TEST_ASSERT_EQUAL(exp_pressed_id, pressed_id);
}

/**
 * @brief Comprueba que fsm_button_init devuelve lo mismo que fsm_button_new
 *
 */
TEST_CASE(100, 0, true)
TEST_CASE(200, 5, false)
TEST_CASE(0, 1, true)
TEST_CASE(0, 1, false)
void test_fsm_button_init_initializesAsFsmButtonNewDoes(uint32_t debounce_time, uint32_t button_id, uint32_t pressed)
{
  fsm_button_t* f1 = (fsm_button_t*)1;
  fsm_button_t  f2;
  uint32_t duration1 = -1;
  uint32_t pressed_id1 = -1;

  fsm_button_ll_get_time_IgnoreAndReturn(0);
  fsm_button_ll_is_pressed_IgnoreAndReturn(pressed);
  fsm_button_ll_clear_flag_Ignore();
  fsm_button_ll_is_flag_IgnoreAndReturn(false);
  fsm_malloc_StubWithCallback(cb_static_malloc);

  memset(&f2, -2, sizeof(fsm_button_t));
  fsm_button_init(&f2, debounce_time, button_id);
  uint32_t init_button_id = fsm_button_get_button_id(&f2);
  uint32_t init_debounce_time = fsm_button_get_debounce_time(&f2);
  uint32_t init_duration;
  uint32_t init_pressed_id;
  bool init_pressed_data = fsm_button_get_pressed_data(&f2, &init_pressed_id, &init_duration);
  int init_state = fsm_get_state(&(f2.f));

  f1 = fsm_button_new(debounce_time, button_id);
  TEST_ASSERT_EQUAL(fsm_button_get_button_id(f1), init_button_id);
  TEST_ASSERT_EQUAL(fsm_button_get_debounce_time(f1), init_debounce_time);
  TEST_ASSERT_EQUAL(fsm_button_get_pressed_data(f1, &pressed_id1, &duration1), init_pressed_data);
  TEST_ASSERT_EQUAL(fsm_get_state(&(f1->f)), init_state);
  TEST_ASSERT_EQUAL(duration1, init_duration);
  TEST_ASSERT_EQUAL(pressed_id1, init_pressed_id);
}

/**
 * @brief Comprueba que dos instancias de fsm_button tienen distintos valores si se inicializan con distintos button_id y debounce_time.
 *
 */
void test_fsm_button_init_twoDifferentFSMHaveDifferentValues()
{
  fsm_button_t  f1;
  fsm_button_t  f2;
  uint32_t init_time1 = 10;
  uint32_t duration1 = -1;
  uint32_t pressed_id1 = -1;
  uint32_t debounce_time1 = 100;
  uint32_t button_id1 = 1;

  uint32_t init_time2 = 20;
  uint32_t duration2 = -2;
  uint32_t pressed_id2 = -2;
  uint32_t debounce_time2 = 200;
  uint32_t button_id2 = 2;

  //f1: create fsm released
  fsm_button_ll_get_time_IgnoreAndReturn(init_time1);
  fsm_button_ll_is_pressed_IgnoreAndReturn(false);
  fsm_button_ll_clear_flag_Ignore();
  fsm_button_ll_is_flag_IgnoreAndReturn(false);
  fsm_malloc_StubWithCallback(cb_static_malloc);

  memset(&f1, -1, sizeof(fsm_button_t));
  fsm_button_init(&f1, debounce_time1, button_id1);
  fsm_button_set_change_cb(&f1, button1_cb);

  //f2: create fsm pressed
  fsm_button_ll_get_time_StopIgnore();
  fsm_button_ll_get_time_IgnoreAndReturn(init_time2);
  fsm_button_ll_is_pressed_StopIgnore();
  fsm_button_ll_is_pressed_IgnoreAndReturn(true);
  memset(&f2, -2, sizeof(fsm_button_t));
  fsm_button_init(&f2, debounce_time2, button_id2);
  fsm_button_set_change_cb(&f2, button2_cb);

  //f1: debounce_time past
  fsm_button_ll_get_time_StopIgnore();
  fsm_button_ll_get_time_IgnoreAndReturn(init_time1 + debounce_time1);
  fsm_button_ll_is_pressed_StopIgnore();
  fsm_button_ll_is_pressed_IgnoreAndReturn(false);
  fsm_fire(&(f1.f));

  //f1: button pressed
  fsm_button_ll_is_pressed_StopIgnore();
  fsm_button_ll_is_pressed_IgnoreAndReturn(true);
  button1_cb_Expect(&f1);
  fsm_fire(&(f1.f));

  //f2: debounce_time past
  fsm_button_ll_is_pressed_StopIgnore();
  fsm_button_ll_is_pressed_IgnoreAndReturn(true);
  fsm_button_ll_get_time_StopIgnore();
  fsm_button_ll_get_time_IgnoreAndReturn(init_time2 + debounce_time2);
  fsm_fire(&(f2.f));

  //f2: button released
  fsm_button_ll_is_pressed_StopIgnore();
  fsm_button_ll_is_pressed_IgnoreAndReturn(false);
  button2_cb_Expect(&f2);
  fsm_fire(&(f2.f));

  TEST_ASSERT_NOT_EQUAL(fsm_button_get_button_id(&f1), fsm_button_get_button_id(&f2));
  TEST_ASSERT_NOT_EQUAL(fsm_button_get_debounce_time(&f1), fsm_button_get_debounce_time(&f2));
  TEST_ASSERT_NOT_EQUAL(fsm_button_get_pressed_data(&f1, &pressed_id1, &duration1), fsm_button_get_pressed_data(&f2, &pressed_id2, &duration2));
  TEST_ASSERT_EQUAL(init_time2+debounce_time2-debounce_time1-init_time1, duration1);
  TEST_ASSERT_EQUAL(debounce_time2, duration2);
  TEST_ASSERT_NOT_EQUAL(pressed_id1, pressed_id2);
}

//////////////////////////////////
//// Extra tests para comprobación
//////////////////////////////////
/**
 * @brief Inicializa fsm_button con un valor de fsm_button_ll_is_pressed 0 y un valor de debounce_time distinto de 0.
 *        Se llama a fsm_fire cuando pase ese tiempo.
 *        fsm_button_ll_is_pressed cambia a pulsado y se llama a fsm_fire.
 *        fsm_button_get_pressed_data devuelve el nuevo valor. La duración es 0. El valor de pressed_id se guarda.
 *        Cambia el valor de fsm_button_ll_is_pressed y se activa el flag. Se va incrementando el tiempo, sin superar debounce_time*2.
 *        fsm_button_get_pressed_data sigue devolviendo el mismo valor de retorno (pulsado) y de pressed_id.
 *        La duración se aumenta en la cantidad aumentada.
 */
void test_fsm_button_get_pressed_data_repeatsValueAfterFirstPressedDuringDebounceTime()
{
  fsm_button_t  f;
  uint32_t init_time = 50;
  uint32_t debounce_time = 100;
  uint32_t button_id = 1;
  uint32_t duration;
  uint32_t exp_duration;
  uint32_t exp_pressed_id = -2;
  uint32_t pressed_id = -1;

  fsm_button_ll_get_time_IgnoreAndReturn(init_time);
  fsm_button_ll_is_pressed_IgnoreAndReturn(false);
  fsm_button_ll_clear_flag_Ignore();
  fsm_button_ll_is_flag_IgnoreAndReturn(false);
  fsm_button_init(&f, debounce_time, button_id);

  fsm_button_ll_get_time_StopIgnore();
  fsm_button_ll_get_time_IgnoreAndReturn(init_time + debounce_time);
  fsm_fire(&f.f);

  fsm_button_ll_is_pressed_StopIgnore();
  fsm_button_ll_is_pressed_IgnoreAndReturn(true);
  fsm_fire(&f.f);

  fsm_button_get_pressed_data(&f, &exp_pressed_id, NULL);

  for(uint32_t t = debounce_time/4 - 1; t < debounce_time; t += debounce_time/4) {
    fsm_button_ll_get_time_StopIgnore();
    fsm_button_ll_get_time_IgnoreAndReturn(init_time + debounce_time + t);
    exp_duration = t;
    fsm_fire(&f.f);
    TEST_ASSERT_EQUAL(true, fsm_button_get_pressed_data(&f, &pressed_id, &duration));
    TEST_ASSERT_EQUAL(exp_duration, duration);
    TEST_ASSERT_EQUAL(exp_pressed_id, pressed_id);
  }
}

/**
 * @brief Inicializa fsm_button con un valor de fsm_button_ll_is_pressed 0 y un valor de debounce_time distinto de 0.
 *        Se llama a fsm_fire un instante después de que pase ese tiempo y fsm_button_ll_is_pressed cambia a pulsado.
 *        fsm_button_get_pressed_data devuelve el nuevo valor. El valor de pressed_id se guarda.
 *        Cambia el valor de fsm_button_ll_is_pressed a no pulsado. Se incrementa el tiempo hasta debounce_time*2.
 *        Se llama a fsm_fire.
 *        fsm_button_get_pressed_data devuelve no_pulsado y el mismo pressed_id. La duración es debounce_time.
 *        Cambia el valor de fsm_button_ll_is_pressed a pulsado. Se incrementa el tiempo hasta debounce_time*3.
 *        fsm_button_get_pressed_data devuelve no_pulsado y el mismo pressed_id. La duración es debounce_time.
 */
void test_fsm_button_get_pressed_data_repeatsValueAfterFirstReleasedDuringDebounceTime()
{
  fsm_button_t  f;
  uint32_t init_time = 20;
  uint32_t debounce_time = 100;
  uint32_t button_id = 2;
  uint32_t duration;
  uint32_t exp_duration;
  uint32_t exp_pressed_id = -2;
  uint32_t pressed_id = -1;

  fsm_button_ll_get_time_IgnoreAndReturn(init_time);
  fsm_button_ll_is_pressed_IgnoreAndReturn(false);
  fsm_button_ll_clear_flag_Ignore();
  fsm_button_ll_is_flag_IgnoreAndReturn(false);
  fsm_button_init(&f, debounce_time, button_id);

  fsm_button_ll_get_time_StopIgnore();
  fsm_button_ll_get_time_IgnoreAndReturn(init_time + debounce_time);
  fsm_button_ll_clear_flag_Expect(button_id);
  fsm_fire(&f.f);

  fsm_button_ll_is_pressed_StopIgnore();
  fsm_button_ll_is_pressed_IgnoreAndReturn(true);
  fsm_fire(&f.f);

  fsm_button_get_pressed_data(&f, &exp_pressed_id, NULL);

  fsm_button_ll_get_time_StopIgnore();
  fsm_button_ll_get_time_IgnoreAndReturn(init_time + debounce_time*2);
  fsm_button_ll_clear_flag_Expect(button_id);
  fsm_fire(&f.f);

  fsm_button_ll_is_pressed_StopIgnore();
  fsm_button_ll_is_pressed_IgnoreAndReturn(false);
  fsm_fire(&f.f);

  fsm_button_get_pressed_data(&f, &pressed_id, NULL);
  TEST_ASSERT_EQUAL(exp_pressed_id, pressed_id);

  for(uint32_t t = debounce_time/4 - 1; t < debounce_time; t += debounce_time/4) {
    fsm_button_ll_get_time_StopIgnore();
    fsm_button_ll_get_time_IgnoreAndReturn(init_time + debounce_time*2 + t);
    exp_duration = debounce_time;
    fsm_fire(&f.f);
    TEST_ASSERT_EQUAL(false, fsm_button_get_pressed_data(&f, &pressed_id, &duration));
    TEST_ASSERT_EQUAL(exp_duration, duration);
    TEST_ASSERT_EQUAL(exp_pressed_id, pressed_id);
  }
}

/**
 * @brief Inicializa fsm_button con un valor de fsm_button_ll_is_pressed 0 y un valor de debounce_time distinto de 0.
 *        Se llama a fsm_fire un instante después de que pase ese tiempo y fsm_button_ll_is_pressed cambia a pulsado.
 *        fsm_button_get_pressed_data devuelve el nuevo valor. El valor de pressed_id se guarda.
 *        Cambia el valor de fsm_button_ll_is_pressed a no pulsado. Se incrementa el tiempo hasta debounce_time*2.
 *        Se llama a fsm_fire.
 *        Cambia el valor de fsm_button_ll_is_pressed a pulsado. Se incrementa el tiempo hasta debounce_time*3.
 *        Se llama a fsm_fire.
 *        fsm_button_get_pressed_data devuelve pulsado y pressed_id incrementado en uno. La duración es 0.
 */
void test_fsm_button_get_pressed_data_resetsDurationAndChangespressedIdAfterSecondPressed()
{
  fsm_button_t  f;
  uint32_t debounce_time = 100;
  uint32_t button_id = 2;
  uint32_t duration;
  uint32_t exp_duration;
  uint32_t exp_pressed_id = -2;
  uint32_t pressed_id = -1;

  fsm_button_ll_get_time_IgnoreAndReturn(0);
  fsm_button_ll_is_pressed_IgnoreAndReturn(false);
  fsm_button_ll_clear_flag_Ignore();
  fsm_button_ll_is_flag_IgnoreAndReturn(false);

  fsm_button_init(&f, debounce_time, button_id);
  fsm_button_ll_get_time_StopIgnore();
  fsm_button_ll_get_time_IgnoreAndReturn(debounce_time);
  fsm_button_ll_clear_flag_Expect(button_id);
  fsm_fire(&f.f);

  fsm_button_ll_is_pressed_StopIgnore();
  fsm_button_ll_is_pressed_IgnoreAndReturn(true);
  fsm_fire(&f.f);

  fsm_button_get_pressed_data(&f, &exp_pressed_id, NULL);

  fsm_button_ll_get_time_StopIgnore();
  fsm_button_ll_get_time_IgnoreAndReturn(debounce_time*2);
  fsm_button_ll_clear_flag_Expect(button_id);
  fsm_fire(&f.f);

  fsm_button_ll_is_pressed_StopIgnore();
  fsm_button_ll_is_pressed_IgnoreAndReturn(false);
  fsm_fire(&f.f);

  exp_pressed_id++; // Increment pressed_id for the next press

  fsm_button_ll_get_time_StopIgnore();
  fsm_button_ll_get_time_IgnoreAndReturn(debounce_time*3);
  fsm_button_ll_clear_flag_Expect(button_id);
  fsm_fire(&f.f);

  fsm_button_ll_is_pressed_StopIgnore();
  fsm_button_ll_is_pressed_IgnoreAndReturn(true);
  fsm_fire(&f.f);

  TEST_ASSERT_EQUAL(true, fsm_button_get_pressed_data(&f, &pressed_id, &duration));
  TEST_ASSERT_EQUAL(0, duration);
  TEST_ASSERT_EQUAL(exp_pressed_id, pressed_id);
}

/**
 * @brief Inicializa fsm_button con un valor de fsm_button_ll_is_pressed 0 y un valor de debounce_time distinto de 0.
 *        Se llama a fsm_fire un instante después de que pase ese tiempo y fsm_button_ll_is_pressed cambia a pulsado.
 *        fsm_button_get_pressed_data devuelve el nuevo valor. El valor de pressed_id se guarda.
 *        Cambia el valor de fsm_button_ll_is_pressed a no pulsado. Se incrementa el tiempo hasta debounce_time*2.
 *        Se llama a fsm_fire.
 *        Cambia el valor de fsm_button_ll_is_pressed a pulsado. Se incrementa el tiempo hasta debounce_time*3.
 *        Se llama a fsm_fire.
 *        Cambia el valor de fsm_button_ll_is_pressed a pulsado. Se va incrementando el tiempo, sin superar debounce_time*4.
 *        fsm_button_get_pressed_data devuelve pulsado y pressed_id incrementado en uno. La duración se va incrementando según aumentamos el tiempo.
 */
void test_fsm_button_get_pressed_data_repeatsValueAfterSecondPressedDuringDebounceTime()
{
  fsm_button_t  f;
  uint32_t debounce_time = 100;
  uint32_t button_id = 2;
  uint32_t duration;
  uint32_t exp_duration;
  uint32_t exp_pressed_id = -2;
  uint32_t pressed_id = -1;

  fsm_button_ll_get_time_IgnoreAndReturn(0);
  fsm_button_ll_is_pressed_IgnoreAndReturn(false);
  fsm_button_ll_clear_flag_Ignore();
  fsm_button_ll_is_flag_IgnoreAndReturn(false);
  fsm_button_init(&f, debounce_time, button_id);

  fsm_button_ll_get_time_StopIgnore();
  fsm_button_ll_get_time_IgnoreAndReturn(debounce_time);
  fsm_button_ll_clear_flag_Expect(button_id);
  fsm_fire(&f.f);

  fsm_button_ll_is_pressed_StopIgnore();
  fsm_button_ll_is_pressed_IgnoreAndReturn(true);
  fsm_fire(&f.f);

  fsm_button_get_pressed_data(&f, NULL, NULL);

  fsm_button_ll_get_time_StopIgnore();
  fsm_button_ll_get_time_IgnoreAndReturn(debounce_time*2);
  fsm_button_ll_clear_flag_Expect(button_id);
  fsm_fire(&f.f);

  fsm_button_ll_is_pressed_StopIgnore();
  fsm_button_ll_is_pressed_IgnoreAndReturn(false);
  fsm_fire(&f.f);

  fsm_button_ll_get_time_StopIgnore();
  fsm_button_ll_get_time_IgnoreAndReturn(debounce_time*3);
  fsm_button_ll_clear_flag_Expect(button_id);
  fsm_fire(&f.f);

  fsm_button_ll_is_pressed_StopIgnore();
  fsm_button_ll_is_pressed_IgnoreAndReturn(true);
  fsm_fire(&f.f);

  fsm_button_get_pressed_data(&f, &exp_pressed_id, NULL);

  for(uint32_t t = debounce_time/4 - 1; t < debounce_time; t += debounce_time/4) {
    fsm_button_ll_get_time_StopIgnore();
    fsm_button_ll_get_time_IgnoreAndReturn(debounce_time*3+t);
    exp_duration = t;
    fsm_fire(&f.f);
    TEST_ASSERT_EQUAL(true, fsm_button_get_pressed_data(&f, &pressed_id, &duration));
    TEST_ASSERT_EQUAL(exp_duration, duration);
    TEST_ASSERT_EQUAL(exp_pressed_id, pressed_id);
  }
}

/**
 * @brief Inicializa fsm_button con un valor de fsm_button_ll_is_pressed 0 y un valor de debounce_time distinto de 0.
 *        Se llama a fsm_fire un instante después de que pase ese tiempo y fsm_button_ll_is_pressed cambia a pulsado.
 *        fsm_button_get_pressed_data devuelve el nuevo valor. El valor de pressed_id se guarda.
 *        Cambia el valor de fsm_button_ll_is_pressed a no pulsado. Se incrementa el tiempo hasta debounce_time*2.
 *        Cambia el valor de fsm_button_ll_is_pressed a pulsado. Se incrementa el tiempo hasta debounce_time*3.
 *        Se llama a fsm_fire.
 *        Cambia el valor de fsm_button_ll_is_pressed a pulsado. Se va incrementando el tiempo, sin superar debounce_time*4.
 *        fsm_button_get_pressed_data devuelve pulsado y pressed_id incrementado en uno. La duración se va incrementando según aumentamos el tiempo.
 */
void test_fsm_button_get_pressed_data_repeatsValueAfterSecondPressedDuringDebounceTimeReducingFSMFireCalls()
{
  fsm_button_t  f;
  uint32_t debounce_time = 100;
  uint32_t button_id = 2;
  uint32_t duration;
  uint32_t exp_duration;
  uint32_t exp_pressed_id = -2;
  uint32_t pressed_id = -1;

  fsm_button_ll_get_time_IgnoreAndReturn(0);
  fsm_button_ll_is_pressed_IgnoreAndReturn(false);
  fsm_button_ll_clear_flag_Ignore();
  fsm_button_ll_is_flag_IgnoreAndReturn(false);
  fsm_button_init(&f, debounce_time, button_id);
  fsm_button_set_change_cb(&f, button1_cb);

  fsm_button_ll_get_time_StopIgnore();
  fsm_button_ll_get_time_IgnoreAndReturn(debounce_time);
  fsm_button_ll_clear_flag_Expect(button_id);
  fsm_button_ll_is_pressed_StopIgnore();
  fsm_button_ll_is_pressed_IgnoreAndReturn(true);
  button1_cb_Expect(&f);
  fsm_fire(&f.f);

  fsm_button_get_pressed_data(&f, NULL, NULL);

  fsm_button_ll_get_time_StopIgnore();
  fsm_button_ll_get_time_IgnoreAndReturn(debounce_time*2);
  fsm_button_ll_clear_flag_Expect(button_id);
  fsm_button_ll_is_pressed_StopIgnore();
  fsm_button_ll_is_pressed_IgnoreAndReturn(false);
  button1_cb_Expect(&f);
  fsm_fire(&f.f);

  fsm_button_ll_get_time_StopIgnore();
  fsm_button_ll_get_time_IgnoreAndReturn(debounce_time*3);
  fsm_button_ll_clear_flag_Expect(button_id);
  fsm_button_ll_is_pressed_StopIgnore();
  fsm_button_ll_is_pressed_IgnoreAndReturn(true);
  button1_cb_Expect(&f);
  fsm_fire(&f.f);

  fsm_button_get_pressed_data(&f, &exp_pressed_id, NULL);

  for(uint32_t t = debounce_time/4 - 1; t < debounce_time; t += debounce_time/4) {
    fsm_button_ll_get_time_StopIgnore();
    fsm_button_ll_get_time_IgnoreAndReturn(debounce_time*3+t);
    exp_duration = t;
    fsm_fire(&f.f);
    TEST_ASSERT_EQUAL(true, fsm_button_get_pressed_data(&f, &pressed_id, &duration));
    TEST_ASSERT_EQUAL(exp_duration, duration);
    TEST_ASSERT_EQUAL(exp_pressed_id, pressed_id);
  }
}