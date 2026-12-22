#include "hal/hal_timer.h"

int hal_timer_init(int timer_num, void *cfg) { return 0; }

int hal_timer_config(int timer_num, uint32_t freq_hz) { return 0; }

int hal_timer_set_cb(int timer_num, struct hal_timer *tmr, hal_timer_cb cb_func,
                     void *arg) {
  return 0;
}

int hal_timer_stop(struct hal_timer *tmr) { return 0; }

int hal_timer_start_at(struct hal_timer *tmr, uint32_t tick) { return 0; }

uint32_t hal_timer_read(int timer_num) { return 0; }
