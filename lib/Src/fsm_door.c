#include "fsm_door.h"

enum {
    OFF,
    ARMED,
    ALARM,
    MANAGEMENT
};

typedef struct {
    fsm_t f;
    uint32_t handled_press_id;
    uint32_t press_id;
    uint32_t press_duration;
    bool pressed;
    void *userid;
} fsm_door_t;

static fsm_door_t door;

static bool has_new_press(fsm_t *p_fsm)
{
    fsm_door_t *instance = (fsm_door_t *)p_fsm;
    instance->pressed = fsm_door_ll_get_pressed_data(&instance->press_id,
                                                   &instance->press_duration);
    return instance->press_id != instance->handled_press_id;
}

static bool management_press_ready(fsm_t *p_fsm)
{
    fsm_door_t *instance = (fsm_door_t *)p_fsm;
    return has_new_press(p_fsm) &&
           (!instance->pressed || instance->press_duration >= DOOR_RESET_IDS_PRESSED_DURATION);
}

static bool vibration_detected(fsm_t *p_fsm)
{
    (void)p_fsm;
    return fsm_door_ll_check_vibration();
}

static bool has_userid(fsm_t *p_fsm)
{
    fsm_door_t *instance = (fsm_door_t *)p_fsm;
    instance->userid = fsm_door_ll_get_read_userid();
    return instance->userid != NULL;
}

static void switch_off(fsm_t *p_fsm)
{
    fsm_door_t *instance = (fsm_door_t *)p_fsm;
    instance->handled_press_id = instance->press_id;
    fsm_door_ll_set_status_indicator(STATUS_OFF);
    fsm_door_ll_set_reader(false);
    fsm_door_ll_set_vibration_monitoring(false);
}

static void handle_activation(fsm_t *p_fsm)
{
    fsm_door_t *instance = (fsm_door_t *)p_fsm;
    if (instance->press_duration >= DOOR_MGMT_PRESSED_DURATION) {
        instance->handled_press_id = instance->press_id;
        fsm_set_state(p_fsm, MANAGEMENT);
        fsm_door_ll_set_status_indicator(STATUS_MANAGEMENT);
        fsm_door_ll_set_reader(true);
    } else if (!instance->pressed) {
        instance->handled_press_id = instance->press_id;
        fsm_set_state(p_fsm, ARMED);
        fsm_door_ll_set_status_indicator(STATUS_ON);
        fsm_door_ll_set_reader(true);
        fsm_door_ll_set_vibration_monitoring(true);
    }
}

static void handle_management_press(fsm_t *p_fsm)
{
    fsm_door_t *instance = (fsm_door_t *)p_fsm;
    if (instance->press_duration >= DOOR_RESET_IDS_PRESSED_DURATION) {
        instance->handled_press_id = instance->press_id;
        fsm_door_ll_reset_valid_userid();
    } else {
        fsm_set_state(p_fsm, OFF);
        switch_off(p_fsm);
    }
}

static void toggle_locker_if_valid(fsm_t *p_fsm)
{
    fsm_door_t *instance = (fsm_door_t *)p_fsm;
    bool valid = fsm_door_ll_check_valid_userid(instance->userid);
    fsm_door_ll_clear_read_userid();
    if (valid) {
        fsm_door_ll_locker_set(!fsm_door_ll_locker_get());
    }
}

static void raise_alarm(fsm_t *p_fsm)
{
    (void)p_fsm;
    fsm_door_ll_set_alarm_indicator(true);
}

static void check_alarm_tag(fsm_t *p_fsm)
{
    fsm_door_t *instance = (fsm_door_t *)p_fsm;
    bool valid = fsm_door_ll_check_valid_userid(instance->userid);
    if (valid) {
        fsm_door_ll_set_alarm_indicator(false);
    }
    fsm_door_ll_clear_read_userid();
    if (valid) {
        fsm_door_ll_clear_vibration();
        fsm_set_state(p_fsm, ARMED);
    }
}

static void add_userid(fsm_t *p_fsm)
{
    fsm_door_t *instance = (fsm_door_t *)p_fsm;
    fsm_door_ll_add_valid_userid(instance->userid);
    fsm_door_ll_clear_read_userid();
}

static fsm_trans_t door_transitions[] = {
    {OFF,        has_new_press,          OFF,        handle_activation},
    {ARMED,      vibration_detected,     ALARM,      raise_alarm},
    {ARMED,      has_new_press,          OFF,        switch_off},
    {ARMED,      has_userid,             ARMED,      toggle_locker_if_valid},
    {ALARM,      has_userid,             ALARM,      check_alarm_tag},
    {MANAGEMENT, management_press_ready, MANAGEMENT, handle_management_press},
    {MANAGEMENT, has_userid,             MANAGEMENT, add_userid},
    {-1, NULL, -1, NULL}
};

fsm_t *fsm_door_getInstance(void)
{
    return &door.f;
}

void fsm_door_init(fsm_t *p_fsm)
{
    fsm_door_t *instance = (fsm_door_t *)p_fsm;
    fsm_init(p_fsm, door_transitions);
    instance->press_id = 0;
    fsm_door_ll_get_pressed_data(&instance->press_id, NULL);
    switch_off(p_fsm);
    fsm_door_ll_set_alarm_indicator(false);
}
