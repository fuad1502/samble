#include "controller/ble_phy.h"
#include "controller/ble_ll.h"

int ble_phy_init(void) { return 0; }

void ble_phy_disable(void) { return; }

void ble_phy_rfclk_enable(void) { return; }

void ble_phy_rfclk_disable(void) { return; }

int ble_phy_setchan(uint8_t chan, uint32_t access_addr, uint32_t crcinit) {
  return 0;
}

int ble_phy_rx_set_start_time(uint32_t cputime, uint8_t rem_usecs) { return 0; }

int ble_phy_tx_power_set(int dbm) { return 0; }

int ble_phy_tx_power_round(int dbm) { return 0; }

void ble_phy_set_txend_cb(ble_phy_tx_end_func txend_cb, void *arg) { return; }
