#include "nimble/ble.h"
#include "controller/ble_hw.h"

int ble_hw_rng_init(ble_rng_isr_cb_t cb, int bias) { return 0; }

int ble_hw_rng_start(void) { return 0; }

int ble_hw_rng_stop(void) { return 0; }

int ble_hw_get_static_addr(ble_addr_t *addr) { return 0; }

int ble_hw_get_public_addr(ble_addr_t *addr) { return 0; }
