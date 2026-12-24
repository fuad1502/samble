#include "samble_phy.h"

#include "generated/csr.h"
#include "irq.h"

void samble_phy_init(void) {
  samble_phy_ev_enable_write(
      1 << CSR_SAMBLE_PHY_EV_ENABLE_PDU_DETECT_OFFSET |
      1 << CSR_SAMBLE_PHY_EV_ENABLE_HEADER_DETECT_OFFSET);
  irq_setmask(irq_getmask() | 1 << SAMBLE_PHY_INTERRUPT);
}

void samble_phy_isr_handler(void) {
  uint32_t pending = samble_phy_ev_pending_read();
  samble_phy_ev_pending_write(pending);
}
