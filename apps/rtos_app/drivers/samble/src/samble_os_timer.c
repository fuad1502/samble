#include "samble_os_timer.h"

#include "hal/hal_timer.h"

#include "generated/csr.h"
#include "generated/soc.h"
#include "irq.h"
#include "os/os.h"

void samble_os_timer_init(void) { return; }

void samble_os_timer_isr_handler(void) {
  os_sr_t sr;

  uint32_t pending = samble_os_timer_ev_pending_read();
  samble_os_timer_ev_pending_write(pending);

  OS_ENTER_CRITICAL(sr);

  // Invoke callbacks
  struct hal_timer *pos = timer_head;
  while (pos != NULL &&
         (int32_t)(pos->expiry - samble_os_timer_get_tick()) <= 0) {
    if (pos->cb_func) {
      pos->cb_func(pos->cb_arg);
    }
    pos = pos->link.tqe_next;
    num_of_timers--;
  }

  // Update timer HEAD & CMP
  timer_head = pos;
  if (timer_head != NULL) {
    uint32_t current_time = samble_os_timer_get_tick();
    if ((int32_t)(timer_head->expiry - current_time) <= 0) {
      samble_os_timer_trigger();
    } else {
      samble_os_timer_set_cmp(timer_head->expiry);
    }
  } else {
    samble_os_timer_disable();
  }

  OS_EXIT_CRITICAL(sr);
}

void samble_os_timer_enable(void) {
  samble_os_timer_ev_enable_write(1
                                  << CSR_SAMBLE_OS_TIMER_EV_ENABLE_CMP_OFFSET);
  irq_setmask(irq_getmask() | 1 << SAMBLE_OS_TIMER_INTERRUPT);
}

void samble_os_timer_disable(void) {
  samble_os_timer_ev_enable_write(0
                                  << CSR_SAMBLE_OS_TIMER_EV_ENABLE_CMP_OFFSET);
  irq_setmask(irq_getmask() & ~(1 << SAMBLE_OS_TIMER_INTERRUPT));
  uint32_t pending = samble_os_timer_ev_pending_read();
  samble_os_timer_ev_pending_write(pending);
}

void samble_os_timer_set_cmp(uint32_t tick) {
  samble_os_timer_compare_write(tick);
}

void samble_os_timer_trigger(void) { samble_os_timer_trigger_write(1); }

uint32_t samble_os_timer_get_tick(void) {
  uint32_t tick = samble_os_timer_counter_read();
  return tick;
}
