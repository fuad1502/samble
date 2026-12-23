#include "nimble/nimble_npl.h"
#include "nimble/npl_freertos.h"

#include "port_litex.h"

void npl_freertos_hw_set_isr(int irqn, void (*addr)(void)) {
  int rc;
  rc = litex_register_isr_handler(irqn, addr);
  assert(rc == 0);
}
