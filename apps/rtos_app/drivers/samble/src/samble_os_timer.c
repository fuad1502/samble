#include "samble_os_timer.h"

#include "generated/csr.h"
#include "generated/soc.h"
#include "irq.h"

void samble_os_timer_init(void) {
  samble_os_timer_ev_enable_write(1
                                  << CSR_SAMBLE_OS_TIMER_EV_ENABLE_CMP_OFFSET);
  irq_setmask(irq_getmask() | 1 << SAMBLE_OS_TIMER_INTERRUPT);
}

void samble_os_timer_isr_handler(void) {
  uint32_t pending = samble_os_timer_ev_pending_read();
  samble_os_timer_ev_pending_write(pending);
}
