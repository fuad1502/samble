#include "samble_phy.h"

#include "controller/ble_ll.h"
#include "controller/ble_phy.h"
#include "hal/hal_timer.h"

#include "generated/csr.h"
#include "irq.h"

enum phy_state_t {
  PHY_STATE_IDLE = 0,
  PHY_STATE_RX,
  PHY_STATE_TX,
};

static void rx_start_timer_cb(void *arg);
static void samble_phy_isr_handler(void);
static void samble_phy_enable(void);
static void samble_phy_disable(void);

static struct hal_timer rx_start_timer;
static enum phy_state_t phy_state;
static int dbg_phy_enable_count;
static int dbg_phy_disable_count;

int ble_phy_init(void) {
  phy_state = PHY_STATE_IDLE;
  dbg_phy_enable_count = 0;
  dbg_phy_disable_count = 0;
  return 0;
}

void ble_phy_disable(void) {
  samble_phy_disable();
  dbg_phy_disable_count++;
  phy_state = PHY_STATE_IDLE;
  return;
}

void ble_phy_rfclk_enable(void) { return; }

void ble_phy_rfclk_disable(void) { return; }

int ble_phy_setchan(uint8_t chan, uint32_t access_addr, uint32_t crcinit) {
  return 0;
}

int ble_phy_rx_set_start_time(uint32_t cputime, uint8_t rem_usecs) {
  hal_timer_stop(&rx_start_timer);
  hal_timer_set_cb(MYNEWT_VAL(OS_CPUTIME_TIMER_NUM), &rx_start_timer,
                   rx_start_timer_cb, (void *)(uintptr_t)rem_usecs);
  hal_timer_start_at(&rx_start_timer, cputime);
  return 0;
}

int ble_phy_tx_power_set(int dbm) { return 0; }

int ble_phy_tx_power_round(int dbm) { return 0; }

void ble_phy_set_txend_cb(ble_phy_tx_end_func txend_cb, void *arg) { return; }

void samble_phy_init(void) {
  ble_npl_hw_set_isr(SAMBLE_PHY_INTERRUPT, samble_phy_isr_handler);
}

static void rx_start_timer_cb(void *arg) {
  samble_phy_enable();
  dbg_phy_enable_count++;
  phy_state = PHY_STATE_RX;
}

static void samble_phy_isr_handler(void) {
  uint32_t pending = samble_phy_ev_pending_read();
  samble_phy_ev_pending_write(pending);
}

static void samble_phy_enable(void) {
  samble_phy_ev_enable_write(
      1 << CSR_SAMBLE_PHY_EV_ENABLE_PDU_DETECT_OFFSET |
      1 << CSR_SAMBLE_PHY_EV_ENABLE_HEADER_DETECT_OFFSET);
  irq_setmask(irq_getmask() | 1 << SAMBLE_PHY_INTERRUPT);
  samble_phy_abort_write(0);
}

static void samble_phy_disable(void) {
  samble_phy_ev_enable_write(0);
  irq_setmask(irq_getmask() & ~(1 << SAMBLE_PHY_INTERRUPT));
  uint32_t pending = samble_phy_ev_pending_read();
  samble_phy_ev_pending_write(pending);
  samble_phy_abort_write(1);
}
