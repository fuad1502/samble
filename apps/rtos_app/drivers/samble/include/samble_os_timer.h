#ifndef SAMBLE_TIMER_H
#define SAMBLE_TIMER_H

#include <stdint.h>

// TODO: allow trigger ISR from software
#define LATE_TIMER_DELAY_TICKS 1

extern struct hal_timer *timer_head;
extern int num_of_timers;

void samble_os_timer_init(void);
void samble_os_timer_isr_handler(void);
void samble_os_timer_enable(void);
void samble_os_timer_disable(void);
void samble_os_timer_set_cmp(uint32_t tick);
void samble_os_timer_trigger(void);
uint32_t samble_os_timer_get_tick(void);

#endif /* SAMBLE_TIMER_H */
