#include <stdint.h>
#include <stdlib.h>

#include "nimble/ble.h"

#include "controller/ble_hw.h"

static ble_rng_isr_cb_t ble_hw_rng_cb;
static volatile bool ble_hw_rng_running;

int ble_hw_rng_init(ble_rng_isr_cb_t cb, int bias) {
  ble_hw_rng_cb = cb;
  ble_hw_rng_running = false;
  return 0;
}

int ble_hw_rng_start(void) {
  if (ble_hw_rng_cb == NULL) {
    return -1;
  }

  ble_hw_rng_running = true;
  while (ble_hw_rng_running) {
    ble_hw_rng_cb((uint8_t)rand());
  }

  return 0;
}

int ble_hw_rng_stop(void) {
  ble_hw_rng_running = false;
  return 0;
}

int ble_hw_get_static_addr(ble_addr_t *addr) { return -1; }

int ble_hw_get_public_addr(ble_addr_t *addr) { return -1; }
