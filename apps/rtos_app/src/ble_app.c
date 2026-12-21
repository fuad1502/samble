#include "ble_app.h"

#include "nimble/nimble_port.h"
#include "nimble/nimble_port_freertos.h"

static void ble_host_task(void *param) { nimble_port_run(); }

void ble_main(void) {
  nimble_port_init();
  nimble_port_freertos_init(ble_host_task);
}
