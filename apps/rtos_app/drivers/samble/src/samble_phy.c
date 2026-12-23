#include "samble_phy.h"

#include "generated/csr.h"

void samble_phy_isr_handler(void) {
  uint32_t pending = ble_phy_ev_pending_read();
  ble_phy_ev_pending_write(pending);
}
