#include "fsm_blink.h"

enum {
    IDLE,
    BLINKING
};

typedef struct {
    fsm_t f;
    fsm_blink_args_t args;
    uint32_t next_period;
    uint32_t next_on_time;
    uint32_t cycle_start;
    bool start_requested;
    bool first_phase;
} fsm_blink_t;

static bool start_requested(fsm_t *p_fsm)
{
    return ((fsm_blink_t *)p_fsm)->start_requested;
}

static bool always(fsm_t *p_fsm)
{
    (void)p_fsm;
    return true;
}

static void set_phase(fsm_blink_t *blink, uint32_t elapsed)
{
    blink->first_phase = elapsed < blink->args.on_time;
    blink->args.set(blink->args.set_args, blink->first_phase != blink->args.invert);
}

static void start_cycle(fsm_t *p_fsm)
{
    fsm_blink_t *blink = (fsm_blink_t *)p_fsm;
    blink->start_requested = false;
    blink->args.period = blink->next_period;
    blink->args.on_time = blink->next_on_time;
    blink->cycle_start = fsm_blink_ll_get_time();
    set_phase(blink, 0);
}

static void check_cycle(fsm_t *p_fsm)
{
    fsm_blink_t *blink = (fsm_blink_t *)p_fsm;
    uint32_t elapsed = fsm_blink_ll_get_time() - blink->cycle_start;

    if (elapsed >= blink->args.period) {
        // The pending settings apply after the current cycle.
        elapsed -= blink->args.period;
        blink->cycle_start += blink->args.period;
        blink->args.period = blink->next_period;
        blink->args.on_time = blink->next_on_time;

        // Skip missed cycles while keeping the phase anchored to the clock.
        uint32_t phase = elapsed % blink->args.period;
        blink->cycle_start += elapsed - phase;
        set_phase(blink, phase);
    } else if (blink->first_phase && elapsed >= blink->args.on_time) {
        set_phase(blink, elapsed);
    }
}

static fsm_trans_t blink_transitions[] = {
    {IDLE,     start_requested, BLINKING, start_cycle},
    {BLINKING, always,          BLINKING, check_cycle},
    {-1, NULL, -1, NULL}
};

fsm_t *fsm_blink_new(fsm_blink_args_t *args)
{
    if (args == NULL || args->set == NULL || args->period == 0) {
        return NULL;
    }

    fsm_blink_t *blink = fsm_malloc(sizeof(*blink));
    if (blink == NULL) {
        return NULL;
    }

    blink->args = *args;
    blink->next_period = args->period;
    blink->next_on_time = args->on_time;
    blink->start_requested = false;
    fsm_init(&blink->f, blink_transitions);
    return &blink->f;
}

void fsm_blink_destroy(fsm_t *p_fsm)
{
    fsm_free(p_fsm);
}

void fsm_blink_set_period(fsm_t *p_fsm, uint32_t period)
{
    if (period != 0) {
        ((fsm_blink_t *)p_fsm)->next_period = period;
    }
}

void fsm_blink_set_on_time(fsm_t *p_fsm, uint32_t on_time)
{
    ((fsm_blink_t *)p_fsm)->next_on_time = on_time;
}

void fsm_blink_start_blinking(fsm_t *p_fsm)
{
    if (fsm_get_state(p_fsm) == IDLE) {
        ((fsm_blink_t *)p_fsm)->start_requested = true;
    }
}

void fsm_blink_stop_blinking(fsm_t *p_fsm)
{
    ((fsm_blink_t *)p_fsm)->start_requested = false;
    fsm_set_state(p_fsm, IDLE);
}
