#include "fsm_button.h"

enum {
    DEBOUNCING,
    READY
};

static bool debounce_elapsed(fsm_t *p_fsm)
{
    fsm_button_t *button = (fsm_button_t *)p_fsm;
    button->now = fsm_button_ll_get_time();
    return button->now - button->last_change >= button->debounce_time;
}

static bool always(fsm_t *p_fsm)
{
    (void)p_fsm;
    return true;
}

static void read_button(fsm_button_t *button, bool debounce_ended)
{
    bool edge = fsm_button_ll_is_flag(button->button_id);
    bool level = fsm_button_ll_is_pressed(button->button_id);
    if (debounce_ended || edge) {
        fsm_button_ll_clear_flag(button->button_id);
    }

    if (!edge && level == button->pressed) {
        return;
    }

    // A latched edge is also an event when the level has already returned.
    button->pressed = !button->pressed;
    if (button->pressed) {
        ++button->pressed_id;
        button->duration = 0;
    } else {
        button->duration = button->now - button->last_change;
    }
    button->last_change = button->now;
    fsm_set_state(&button->f, DEBOUNCING);

    if (button->change_cb != NULL) {
        button->change_cb(button);
    }
}

static void finish_debounce(fsm_t *p_fsm)
{
    read_button((fsm_button_t *)p_fsm, true);
}

static void poll_button(fsm_t *p_fsm)
{
    fsm_button_t *button = (fsm_button_t *)p_fsm;
    button->now = fsm_button_ll_get_time();
    read_button(button, false);
}

static fsm_trans_t button_transitions[] = {
    {DEBOUNCING, debounce_elapsed, READY, finish_debounce},
    {READY,      always,           READY, poll_button},
    {-1, NULL, -1, NULL}
};

fsm_button_t *fsm_button_new(uint32_t debounce_time, uint32_t button_id)
{
    fsm_button_t *button = fsm_malloc(sizeof(*button));
    if (button != NULL) {
        fsm_button_init(button, debounce_time, button_id);
    }
    return button;
}

void fsm_button_destroy(fsm_button_t *p_fsm)
{
    fsm_free(p_fsm);
}

void fsm_button_init(fsm_button_t *p_fsm, uint32_t debounce_time, uint32_t button_id)
{
    fsm_init(&p_fsm->f, button_transitions);
    p_fsm->button_id = button_id;
    p_fsm->debounce_time = debounce_time;
    p_fsm->last_change = fsm_button_ll_get_time();
    p_fsm->now = p_fsm->last_change;
    p_fsm->pressed_id = 0;
    p_fsm->duration = 0;
    p_fsm->pressed = fsm_button_ll_is_pressed(button_id);
    p_fsm->change_cb = NULL;
    fsm_button_ll_clear_flag(button_id);
}

uint32_t fsm_button_get_button_id(fsm_button_t *p_fsm)
{
    return p_fsm->button_id;
}

uint32_t fsm_button_get_debounce_time(fsm_button_t *p_fsm)
{
    return p_fsm->debounce_time;
}

bool fsm_button_get_pressed_data(fsm_button_t *p_fsm, uint32_t *p_pressed_id,
                                 uint32_t *p_duration)
{
    if (p_pressed_id != NULL) {
        *p_pressed_id = p_fsm->pressed_id;
    }
    if (p_duration != NULL) {
        *p_duration = p_fsm->pressed
                    ? fsm_button_ll_get_time() - p_fsm->last_change
                    : p_fsm->duration;
    }
    return p_fsm->pressed;
}

void fsm_button_set_change_cb(fsm_button_t *p_fsm, fsm_button_change_cb_t cb)
{
    p_fsm->change_cb = cb;
}
