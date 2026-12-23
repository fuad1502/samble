#include "ble_app.h"

#include "generated/csr.h"
#include "generated/soc.h"
#include "irq.h"

#include "console/console.h"
#include "host/ble_hs.h"
#include "nimble/nimble_port.h"
#include "nimble/nimble_port_freertos.h"

#include "samble_phy.h"

static void scan(void);

static int scan_event(struct ble_gap_event *event, void *arg) {
  switch (event->type) {
  case BLE_GAP_EVENT_DISC:
    console_printf("Advertising report received!\n");
    return 0;
  case BLE_GAP_EVENT_DISC_COMPLETE:
    console_printf("Discovery completed, terminaton code: %d\n",
                   event->disc_complete.reason);
    scan();
    return 0;
  default:
    console_printf("Discovery event not handled\n");
    return 0;
  }
}

static void scan(void) {
  struct ble_gap_disc_params scan_params;
  scan_params.itvl = 500;
  scan_params.window = 250;
  scan_params.filter_policy = 0;
  scan_params.limited = 0;
  scan_params.passive = 1;
  scan_params.filter_duplicates = 1;

  ble_gap_disc(BLE_OWN_ADDR_RANDOM, 1000, &scan_params, scan_event, NULL);
}

static void ble_app_set_addr(void) {
  ble_addr_t addr;
  int rc;

  rc = ble_hs_id_gen_rnd(1, &addr);
  assert(rc == 0);

  rc = ble_hs_id_set_rnd(addr.val);
  assert(rc == 0);
}

static void on_sync(void) {
  ble_app_set_addr();
  scan();
}

static void on_reset(int reason) {
  console_printf("Resetting state; reason=%d\n", reason);
}

static void ble_host_task(void *param) { nimble_port_run(); }

void ble_main(void) {
  nimble_port_init();
  nimble_port_freertos_init(ble_host_task);

  ble_hs_cfg.sync_cb = on_sync;
  ble_hs_cfg.reset_cb = on_reset;

  // Setup SamBLE PHY ISR
  ble_npl_hw_set_isr(BLE_PHY_INTERRUPT, samble_phy_isr_handler);
  ble_phy_ev_enable_write(1 << CSR_BLE_PHY_EV_ENABLE_PDU_DETECT_OFFSET |
                          1 << CSR_BLE_PHY_EV_ENABLE_HEADER_DETECT_OFFSET);
  irq_setmask(irq_getmask() | 1 << BLE_PHY_INTERRUPT);
}
