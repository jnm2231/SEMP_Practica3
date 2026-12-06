#include "unity.h"

#define TEST_CASE(...)
#define TEST_RANGE(...)

#include "fsm.h"
#include "fsm_blink.h"
#include "mock_test_fsm_blink.h"

#include <stdlib.h>
#include <string.h>

fsm_t *f;
fsm_blink_args_t args;
bool g_status;
int g_get_time_called;
uint32_t g_get_time_value;

/**
 * @file test_fsm_blink.c
 * @author 
 * @author 
 * @brief Tests to develop new generic fsm_blink
 * @version 0.1
 * @date 2026-11-08
 * 
 */

/**
 * @brief Function called before each test to setup the common data: default value in args and 0
 */
void setUp(void)
{
    f = (fsm_t*)1;

    g_status = false;
    g_get_time_called = 0;

    args.set = test_set;
    args.set_args = NULL;
    args.period = 10;
    args.on_time = 5;
    args.invert = false;
}

/**
 * @brief Function called after each test to clean up everything.
 */
void tearDown(void)
{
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
static void* cb_malloc(size_t s, int n) {
    return malloc(s);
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

/**
 * @brief Stub or Callback set function that store status in global variable.
 *
 * @param[in] status New status value
 * @param[in] args Arguments for set function
 * @param[in] n Amount of calls to this function
 *
 */
void stub_set(void* args, bool status, int n) {
    g_status = status;
}

/**
 * @brief Stub or Callback fsm_blink_ll_get_time function that store number of calls.
 *
 * @param[in] status New status value
 * @param[in] args Arguments for set function
 * @param[in] n Amount of calls to this function
 *
 */
uint32_t stub_get_time(int n) {
    g_get_time_called++;
    return g_get_time_value;
}

/**
 * @brief Comprueba que la funcion de fsm_blink_new devuelve NULL si no tiene argumentos
 *
 */
void test_fsm_blink_new_nullWhenNullArgumentsNoFsmMallocCall(void)
{
    f = (fsm_t*)1;

    f = fsm_blink_new(NULL);

    TEST_ASSERT_NULL (f);
}

/**
 * @brief Comprueba que la funcion de fsm_blink_new devuelve NULL si no tiene función set
 *
 */
void test_fsm_blink_new_nullWhenNullSetNoFsmMallocCall(void)
{
    f = (fsm_t*)1;
    args.set = NULL;

    f = fsm_blink_new(&args);

    TEST_ASSERT_NULL (f);
}

/**
 * @brief Comprueba que la funcion de fsm_blink_new devuelve NULL si el periodo es 0
 *
 */
void test_fsm_blink_new_nullWhen0PeriodNoFsmMallocCall(void)
{
    f = (fsm_t*)1;
    args.period = 0;

    f = fsm_blink_new(&args);

    TEST_ASSERT_NULL (f);
}

/**
 * @brief Comprueba que la funcion de fsm_blink_new devuelve NULL si fsm_malloc devuelve NULL
 *
 */
void test_fsm_blink_new_nullWhenFsmMallocNull(void)
{
    f = (fsm_t*)1;

    fsm_malloc_ExpectAnyArgsAndReturn(NULL);

    f = fsm_blink_new(&args);

    TEST_ASSERT_NULL (f);
}

/**
 * @brief Comprueba que la funcion de fsm_blink_destroy llama a fsm_free.
 */
void test_fsm_blink_destroy_callsFsmFree(void)
{
    f = (fsm_t*)1;

    fsm_malloc_AddCallback(cb_malloc);
    fsm_malloc_ExpectAnyArgsAndReturn(NULL);    //Ignore rerturn value, there is a callback

    f = fsm_blink_new(&args);

    TEST_ASSERT_NOT_NULL(f);
    fsm_free_AddCallback(cb_free);
    fsm_free_Expect(f);

    fsm_blink_destroy(f);
}

/**
 * @brief Comprueba que la funcion start_blinking no coge la referencia temporal inicial ni set, sino que solo indica que se active
 *
 */
void test_fsm_blink_callTofsmFireWhenStartBlinkingNoCallToGetTickNorSet(void)
{
    fsm_malloc_StubWithCallback(cb_malloc);
    fsm_free_StubWithCallback(cb_free);

    f = fsm_blink_new(&args);

    //fsm_blink_ll_get_time_ExpectAndReturn(0);
    //test_set_Expect();

    fsm_blink_start_blinking(f);

    fsm_blink_destroy(f);
}

/**
 * @brief Comprueba el tiempo al empezar a parpadear
 *
 */
void test_fsm_blink_callToFsmFireAfterStartBlinkingCallsGetTickAndSet(void)
{
    fsm_malloc_StubWithCallback(cb_malloc);
    fsm_free_StubWithCallback(cb_free);

    f = fsm_blink_new(&args);

    fsm_blink_start_blinking(f);

    fsm_blink_ll_get_time_ExpectAndReturn(0);
    test_set_Expect(args.set_args, true);

    fsm_fire(f);

    fsm_blink_destroy(f);
}

/**
 * @brief Comprueba el tiempo si está parpadeando y no llama a set si no supera on_time
 *
 */
void test_fsm_blink_callToFsmFireWhenBlinkingCallsGetTickNoSet(void)
{
    fsm_malloc_StubWithCallback(cb_malloc);
    fsm_free_StubWithCallback(cb_free);
    fsm_blink_ll_get_time_IgnoreAndReturn(0);
    test_set_Ignore();

    f = fsm_blink_new(&args);

    fsm_blink_start_blinking(f);
    fsm_fire(f);

    g_get_time_called = 0;
    g_get_time_value = 0;
    fsm_blink_ll_get_time_StubWithCallback(stub_get_time);
    test_set_StopIgnore();
    //test_set_ExpectAnyArgs();     Expect No call to set
    fsm_fire(f);

    TEST_ASSERT_GREATER_OR_EQUAL(1, g_get_time_called);

    g_get_time_called = 0;
    fsm_blink_ll_get_time_ExpectAndReturn(0);
    //test_set_ExpectAnyArgs();     Expect No call to set
    fsm_fire(f);

    TEST_ASSERT_GREATER_OR_EQUAL(1, g_get_time_called);

    fsm_blink_destroy(f);
}

/**
 * @brief Comprueba que la funcion de fsm_fire con fsm_blink no llama a get_time si el sistema esta fijo
 *
 */
void test_fsm_blink_callToFsmFireWhenBlinkingOffNoCallToGetTickNorSet(void)
{
    fsm_malloc_StubWithCallback(cb_malloc);
    fsm_free_StubWithCallback(cb_free);

    f = fsm_blink_new(&args);

    //No get_time_Ignore to monitor that no call is done to get_time function
    //No test_set_Ignore to monitor that no call is done to set function

    fsm_fire(f);
    fsm_fire(f);
    fsm_fire(f);

    fsm_blink_destroy(f);
}

/**
 * @brief Comprueba que la funcion de fsm_fire con fsm_blink llama set cuando ha pasado tiempo de on
 *
 */
TEST_CASE(0)
TEST_CASE(5)
void test_fsm_blink_callToFsmFireWhenBlinkingCallsSetAfterOnTimeOnce(uint32_t init_time)
{
    fsm_malloc_StubWithCallback(cb_malloc);
    fsm_free_StubWithCallback(cb_free);

    fsm_blink_ll_get_time_IgnoreAndReturn(init_time);
    test_set_Ignore();

    f = fsm_blink_new(&args);

    fsm_blink_start_blinking(f);
    fsm_fire(f);

    test_set_StopIgnore();

    //fsm_fire before on_time. No call to set function
    for (int t=args.on_time/4-1; t < args.on_time; t += args.on_time/4) {
        fsm_blink_ll_get_time_IgnoreAndReturn(init_time+t);
        fsm_fire(f);
    }

    //fsm_fire before on_time. Call set function only once
    test_set_Expect(args.set_args, false);
    fsm_blink_ll_get_time_IgnoreAndReturn(init_time+args.on_time);
    fsm_fire(f);

    //No call to set function
    fsm_fire(f);

    //fsm_fire before period. No call to set function
    fsm_blink_ll_get_time_IgnoreAndReturn(init_time+args.period - 1);
    fsm_fire(f);

    fsm_blink_destroy(f);
}

/**
 * @brief Comprueba que la funcion de fsm_fire con fsm_blink llama una vez a set cuando ha pasado tiempo de on
 *
 */
void test_fsm_blink_callToFsmFireWhenBlinkingCallsSetAfterPeriodOnce()
{
    fsm_malloc_StubWithCallback(cb_malloc);
    fsm_free_StubWithCallback(cb_free);

    fsm_blink_ll_get_time_IgnoreAndReturn(0);
    test_set_Ignore();

    f = fsm_blink_new(&args);

    fsm_blink_start_blinking(f);
    fsm_fire(f);

    //fsm_fire before on_time.
    fsm_blink_ll_get_time_IgnoreAndReturn(args.on_time - 1);
    fsm_fire(f);

    //fsm_fire at on_time.
    fsm_blink_ll_get_time_IgnoreAndReturn(args.on_time);
    fsm_fire(f);

    //fsm_fire before period. No call to set function
    test_set_StopIgnore();
    fsm_blink_ll_get_time_IgnoreAndReturn(args.period - 1);
    fsm_fire(f);

    //fsm_fire at period. Call set function only once
    test_set_Expect(args.set_args, true);
    fsm_blink_ll_get_time_IgnoreAndReturn(args.period);
    fsm_fire(f);

    //fsm_fire before on_time. No call to set function
    fsm_blink_ll_get_time_IgnoreAndReturn(args.period+args.on_time-1);
    fsm_fire(f);

    fsm_blink_destroy(f);
}

/**
 * @brief Comprueba que la funcion de fsm_fire con fsm_blink invertido llama a set cuando ha pasado tiempo de on
 *
 */
void test_fsm_blink_callToFsmFireWhenBlinkingCallsSetInverted()
{
    fsm_malloc_StubWithCallback(cb_malloc);
    fsm_free_StubWithCallback(cb_free);

    fsm_blink_ll_get_time_IgnoreAndReturn(0);
    test_set_Ignore();

    args.invert = true;

    f = fsm_blink_new(&args);

    fsm_blink_start_blinking(f);
    fsm_fire(f);

    test_set_StopIgnore();

    //fsm_fire before on_time. No call to set function
    fsm_blink_ll_get_time_IgnoreAndReturn(args.on_time - 1);
    fsm_fire(f);

    //fsm_fire at on_time. Call set function only once
    test_set_Expect(args.set_args, true);
    fsm_blink_ll_get_time_IgnoreAndReturn(args.on_time);
    fsm_fire(f);

    //No call to set function
    fsm_fire(f);

    //fsm_fire before period. No call to set function
    fsm_blink_ll_get_time_IgnoreAndReturn(args.period - 1);
    fsm_fire(f);

    //fsm_fire at period. Call set function only once
    test_set_Expect(args.set_args, false);
    fsm_blink_ll_get_time_IgnoreAndReturn(args.period);
    fsm_fire(f);

    //fsm_fire before on_time. No call to set function
    fsm_blink_ll_get_time_IgnoreAndReturn(args.period+args.on_time-1);
    fsm_fire(f);

    fsm_blink_destroy(f);
}

/**
 * @brief Comprueba que la funcion de fsm_fire después de llamar a stop_blinking deja de llamar a la función de get_time ni set
 *
 */
void test_fsm_blink_callToFsmFireInBeforeOnTimeAfterStopBlinkingNoCallToGetTickNorSet(void)
{
    fsm_malloc_StubWithCallback(cb_malloc);
    fsm_free_StubWithCallback(cb_free);

    fsm_blink_ll_get_time_IgnoreAndReturn(0);
    test_set_Ignore();

    f = fsm_blink_new(&args);

    fsm_blink_start_blinking(f);
    fsm_fire(f);

    fsm_blink_ll_get_time_IgnoreAndReturn(args.on_time-1);
    fsm_fire(f);

    fsm_blink_stop_blinking(f);
    fsm_blink_ll_get_time_StopIgnore();
    test_set_StopIgnore();

    fsm_fire(f);
    fsm_fire(f);

    fsm_blink_destroy(f);
}

/**
 * @brief Comprueba que la funcion de fsm_fire después de llamar a stop_blinking deja de llamar a la función de get_time y set
 *
 */
void test_fsm_blink_callToFsmFireInAfterOnTimeAfterStopBlinkingNoCallToGetTickNorSet(void)
{
    fsm_malloc_StubWithCallback(cb_malloc);
    fsm_free_StubWithCallback(cb_free);

    fsm_blink_ll_get_time_IgnoreAndReturn(0);
    test_set_Ignore();

    f = fsm_blink_new(&args);

    fsm_blink_start_blinking(f);
    fsm_fire(f);

    fsm_blink_ll_get_time_IgnoreAndReturn(args.on_time);
    fsm_fire(f);

    fsm_blink_stop_blinking(f);
    fsm_blink_ll_get_time_StopIgnore();
    test_set_StopIgnore();

    fsm_fire(f);
    fsm_fire(f);

    fsm_blink_destroy(f);
}

/**
 * @brief Comprueba que la funcion de fsm_fire después de llamar a stop_blinking deja de llamar a la función de get_time ni set
 *
 */
void test_fsm_blink_callToFsmFireInAfterPeriodAfterStopBlinkingNoCallToGetTickNorSet(void)
{
    fsm_malloc_StubWithCallback(cb_malloc);
    fsm_free_StubWithCallback(cb_free);

    fsm_blink_ll_get_time_IgnoreAndReturn(0);
    test_set_Ignore();

    f = fsm_blink_new(&args);

    fsm_blink_start_blinking(f);
    fsm_fire(f);

    fsm_blink_ll_get_time_IgnoreAndReturn(args.on_time);
    fsm_fire(f);

    fsm_blink_ll_get_time_IgnoreAndReturn(args.period);
    fsm_fire(f);

    fsm_blink_stop_blinking(f);
    fsm_blink_ll_get_time_StopIgnore();
    test_set_StopIgnore();

    fsm_fire(f);
    fsm_fire(f);
    fsm_fire(f);

    fsm_blink_destroy(f);
}

/**
 * @brief Comprueba que si on_time vale lo mismo que period no se llama a set off. Tras cada periodo se llama a set on
 *
 */
TEST_CASE(0)
TEST_CASE(1)
void test_fsm_blink_callToFsmFireWithOnTimeEqualOrGreaterThanPeriodNoCallToSetOff(uint32_t extra_time)
{
    fsm_malloc_StubWithCallback(cb_malloc);
    fsm_free_StubWithCallback(cb_free);

    fsm_blink_ll_get_time_IgnoreAndReturn(0);
    test_set_Ignore();

    args.on_time = args.period + extra_time;

    f = fsm_blink_new(&args);

    fsm_blink_start_blinking(f);
    fsm_fire(f);

    fsm_blink_ll_get_time_IgnoreAndReturn(args.on_time);
    test_set_Expect(args.set_args, true);
    fsm_fire(f);

    fsm_blink_ll_get_time_IgnoreAndReturn(args.period);
    fsm_fire(f);

    fsm_blink_ll_get_time_IgnoreAndReturn(args.period+args.on_time);
    test_set_Expect(args.set_args, true);
    fsm_fire(f);

    fsm_blink_ll_get_time_IgnoreAndReturn(2*args.period);
    fsm_fire(f);

    fsm_blink_destroy(f);
}

/**
 * @brief Comprueba que si on_time vale 0 no se llama a set on. Tras cada periodo se llama a set off
 *
 */
void test_fsm_blink_callToFsmFireWithOnTime0NoCallToSetOn()
{
    fsm_malloc_StubWithCallback(cb_malloc);
    fsm_free_StubWithCallback(cb_free);

    fsm_blink_ll_get_time_IgnoreAndReturn(0);
    test_set_Ignore();

    args.on_time = 0;

    f = fsm_blink_new(&args);

    fsm_blink_start_blinking(f);

    test_set_StopIgnore();
    test_set_Expect(args.set_args, false);
    fsm_fire(f);

    //No call to set
    fsm_blink_ll_get_time_IgnoreAndReturn(args.on_time);
    fsm_fire(f);

    test_set_Expect(args.set_args, false);
    fsm_blink_ll_get_time_IgnoreAndReturn(args.period);
    fsm_fire(f);

    fsm_blink_ll_get_time_IgnoreAndReturn(args.period+args.on_time);
    fsm_fire(f);

    test_set_Expect(args.set_args, false);
    fsm_blink_ll_get_time_IgnoreAndReturn(2*args.period);
    fsm_fire(f);

    fsm_blink_ll_get_time_IgnoreAndReturn(2*args.period);
    fsm_fire(f);

    fsm_blink_destroy(f);
}

/**
 * @brief Comprueba que un cambio en on_time no se actualiza hasta después del periodo
 *
 */
void test_fsm_blink_set_on_time_updateIsDoneAfterPeriod()
{
    fsm_malloc_StubWithCallback(cb_malloc);
    fsm_free_StubWithCallback(cb_free);

    fsm_blink_ll_get_time_IgnoreAndReturn(0);
    test_set_Ignore();

    f = fsm_blink_new(&args);

    fsm_blink_start_blinking(f);
    fsm_fire(f);

    test_set_StopIgnore();

    //No call to test_set
    fsm_blink_set_on_time(f, 3);
    fsm_blink_ll_get_time_IgnoreAndReturn(3);
    fsm_fire(f);

    test_set_Expect(args.set_args, false);
    fsm_blink_ll_get_time_IgnoreAndReturn(args.on_time);
    fsm_fire(f);

    //No call to test_set
    fsm_blink_set_on_time(f, 7);
    fsm_blink_ll_get_time_IgnoreAndReturn(7);
    fsm_fire(f);

    test_set_Expect(args.set_args, true);
    fsm_blink_ll_get_time_IgnoreAndReturn(args.period);
    fsm_fire(f);

    //Update on_time to last value: 7

    //No call to test_set
    fsm_blink_ll_get_time_IgnoreAndReturn(args.period+3);
    fsm_fire(f);

    //No call to test_set
    fsm_blink_ll_get_time_IgnoreAndReturn(args.period+args.on_time);
    fsm_fire(f);

    test_set_Expect(args.set_args, false);
    fsm_blink_ll_get_time_IgnoreAndReturn(args.period+7);
    fsm_fire(f);

    fsm_blink_destroy(f);
}

/**
 * @brief Comprueba que un cambio en period no se actualiza hasta después del periodo
 *
 */
void test_fsm_blink_set_period_updateIsDoneAfterPeriod()
{
    fsm_malloc_StubWithCallback(cb_malloc);
    fsm_free_StubWithCallback(cb_free);

    fsm_blink_ll_get_time_IgnoreAndReturn(0);
    test_set_Ignore();

    f = fsm_blink_new(&args);

    fsm_blink_start_blinking(f);
    fsm_fire(f);

    test_set_StopIgnore();

    fsm_blink_set_period(f, args.period-2);

    test_set_Expect(args.set_args, false);
    fsm_blink_ll_get_time_IgnoreAndReturn(args.on_time);
    fsm_fire(f);

    //No call to test_set
    fsm_blink_ll_get_time_IgnoreAndReturn(args.period-2);
    fsm_fire(f);

    fsm_blink_set_period(f, args.period+2);

    test_set_Expect(args.set_args, true);
    fsm_blink_ll_get_time_IgnoreAndReturn(args.period);
    fsm_fire(f);

    //No call to test_set
    fsm_blink_ll_get_time_IgnoreAndReturn(args.period+2);
    fsm_fire(f);

    test_set_Expect(args.set_args, false);
    fsm_blink_ll_get_time_IgnoreAndReturn(args.period+args.on_time);
    fsm_fire(f);

    //No call to test_set
    fsm_blink_ll_get_time_IgnoreAndReturn(args.period+args.period);
    fsm_fire(f);

    test_set_Expect(args.set_args, true);
    fsm_blink_ll_get_time_IgnoreAndReturn(args.period+args.period+2);
    fsm_fire(f);

    fsm_blink_destroy(f);
}

/**
 * @brief Comprueba que un cambio en period a 0 se ignore
 *
 */
void test_fsm_blink_set_period_noUpdateIf0()
{
    fsm_malloc_StubWithCallback(cb_malloc);
    fsm_free_StubWithCallback(cb_free);

    fsm_blink_ll_get_time_IgnoreAndReturn(0);
    test_set_Ignore();

    f = fsm_blink_new(&args);

    fsm_blink_start_blinking(f);
    fsm_fire(f);

    fsm_blink_set_period(f, 0);

    test_set_Expect(args.set_args, false);
    fsm_blink_ll_get_time_IgnoreAndReturn(args.on_time);
    fsm_fire(f);

    test_set_Expect(args.set_args, true);
    fsm_blink_ll_get_time_IgnoreAndReturn(args.period);
    fsm_fire(f);

    test_set_Expect(args.set_args, false);
    fsm_blink_ll_get_time_IgnoreAndReturn(args.period+args.on_time);
    fsm_fire(f);

    test_set_Expect(args.set_args, true);
    fsm_blink_ll_get_time_IgnoreAndReturn(args.period+args.period);
    fsm_fire(f);

    fsm_blink_destroy(f);
}

/**
 * @brief Comprueba que un cambio en on_time a 0 no se actualiza hasta después del periodo y no llama a set on
 *
 */
void test_fsm_blink_set_on_time_newOnTime0NoSetOnAfterCurrentPeriod()
{
    fsm_malloc_StubWithCallback(cb_malloc);
    fsm_free_StubWithCallback(cb_free);

    fsm_blink_ll_get_time_IgnoreAndReturn(0);
    test_set_Ignore();

    f = fsm_blink_new(&args);

    fsm_blink_start_blinking(f);
    fsm_fire(f);

    test_set_StopIgnore();

    fsm_blink_set_on_time(f, 0);

    test_set_Expect(args.set_args, false);
    fsm_blink_ll_get_time_IgnoreAndReturn(args.on_time);
    fsm_fire(f);

    test_set_Expect(args.set_args, false);
    fsm_blink_ll_get_time_IgnoreAndReturn(args.period);
    fsm_fire(f);

    fsm_blink_destroy(f);
}

/**
 * @brief Comprueba que un cambio en on_time de mayor que el periodo a 0 no se actualiza hasta después del periodo y no llama a set on
 *
 */
void test_fsm_blink_set_on_time_newOnTime0PreviousGreaterThanPeriodNoSetOnAfterCurrentPeriod()
{
    fsm_malloc_StubWithCallback(cb_malloc);
    fsm_free_StubWithCallback(cb_free);

    fsm_blink_ll_get_time_IgnoreAndReturn(0);
    test_set_Ignore();

    args.on_time = args.period + 1;

    f = fsm_blink_new(&args);

    fsm_blink_start_blinking(f);
    fsm_fire(f);

    test_set_StopIgnore();

    fsm_blink_set_on_time(f, 0);

    test_set_Expect(args.set_args, false);
    fsm_blink_ll_get_time_IgnoreAndReturn(args.period);
    fsm_fire(f);

    fsm_blink_destroy(f);
}

/**
 * @brief Dos creaciones pueden funcionar a la vez
 *
 */
void test_fsm_blink_supportsTwoInstancesRunning(void)
{
    fsm_malloc_StubWithCallback(cb_malloc);
    fsm_free_StubWithCallback(cb_free);

    fsm_blink_ll_get_time_IgnoreAndReturn(0);
    test_set_Ignore();

    f = fsm_blink_new(&args);

    args.period = 8;
    args.on_time = 4;
    args.set_args = NULL;
    fsm_t* f2 = fsm_blink_new(&args);

    fsm_blink_start_blinking(f);
    fsm_fire(f);
    fsm_fire(f2);

    test_set_StopIgnore();

    //f1 blinking since 0, f2 not blinking: Expect no test_set
    fsm_blink_ll_get_time_IgnoreAndReturn(4);
    fsm_fire(f);
    fsm_fire(f2);

    //f1 blinking since 0, f2 not blinking: on_time of f
    fsm_blink_ll_get_time_IgnoreAndReturn(5);
    test_set_Expect(args.set_args, false);
    fsm_fire(f);
    fsm_fire(f2);

    fsm_blink_start_blinking(f2);
    //f1 blinking since 0, f2 start blinking: set on inicial en f2
    test_set_Expect(NULL, true);
    fsm_fire(f);
    fsm_fire(f2);

    //f1 blinking since 0, f2 blinking since 5: Expect no test_set
    fsm_blink_ll_get_time_IgnoreAndReturn(8);
    fsm_fire(f);
    fsm_fire(f2);

    //f1 blinking since 0, f2 blinking since 5: on_time of f2
    fsm_blink_ll_get_time_IgnoreAndReturn(9);
    test_set_Expect(NULL, false);
    fsm_fire(f);
    fsm_fire(f2);

    //f1 blinking since 0, f2 blinking since 5: period of f
    fsm_blink_ll_get_time_IgnoreAndReturn(10);
    test_set_Expect(args.set_args, true);
    fsm_fire(f);
    fsm_fire(f2);

    //f1 blinking since 0, f2 blinking since 5: period of f2
    fsm_blink_ll_get_time_IgnoreAndReturn(13);
    test_set_Expect(NULL, true);
    fsm_fire(f);
    fsm_fire(f2);

    //f1 blinking since 0, f2 blinking since 5: on_time of f
    fsm_blink_ll_get_time_IgnoreAndReturn(15);
    test_set_Expect(args.set_args, false);
    fsm_fire(f);
    fsm_fire(f2);

    //f1 blinking since 0, f2 blinking since 5: on_time of f2
    fsm_blink_ll_get_time_IgnoreAndReturn(17);
    test_set_Expect(NULL, false);
    fsm_fire(f);
    fsm_fire(f2);

    fsm_blink_destroy(f2);
    fsm_blink_destroy(f);
}
