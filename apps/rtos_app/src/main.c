#include <stdio.h>

#include <generated/csr.h>
#include <generated/soc.h>

#include "FreeRTOS.h"
#include "task.h"

#include "ble_app.h"
#include "port_litex.h"

int main(void) {
  puts("\n--========= freertos-on-litex =========--");
  printf("FreeRTOS:        %s    heap: %u bytes\n", tskKERNEL_VERSION_NUMBER,
         (unsigned)configTOTAL_HEAP_SIZE);
  printf("CPU:             %s @ %u Hz   tick: %u Hz\n", CONFIG_CPU_HUMAN_NAME,
         (unsigned)CONFIG_CLOCK_FREQUENCY, (unsigned)configTICK_RATE_HZ);
  printf("RTOS Clock Rate: %ld Hz (%ld x CPU)\n", configCPU_CLOCK_HZ,
         configCPU_CLOCK_HZ / CONFIG_CLOCK_FREQUENCY);
  puts("");

  ble_main();

  /* vTaskStartScheduler does not return on success. If it does, the
   * most common cause is a heap too small for the idle + timer tasks. */
  vTaskStartScheduler();
  litex_fail("scheduler returned");
  return 0;
}
