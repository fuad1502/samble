#include <stdio.h>

#include <generated/csr.h>
#include <generated/soc.h>

#include "FreeRTOS.h"
#include "task.h"

#include "ble_app.h"
#include "port_litex.h"

#define FREERTOS_DEMO_NAME "blinky"

#define BLINK_PERIOD_MS 200
#define BLINK_ITERATIONS 8

static void blinky_task(void *arg) {
  (void)arg;
  uint32_t pattern = 0x1;

  for (int i = 0; i < BLINK_ITERATIONS; i++) {
#if defined(CSR_LEDS_BASE)
    leds_out_write(pattern);
#endif
    printf("[blinky] tick=%d pattern=0x%02x\n", i, (unsigned)pattern);
    pattern = (pattern << 1) | (pattern >> 7);
    pattern &= 0xff;
    vTaskDelay(pdMS_TO_TICKS(BLINK_PERIOD_MS));
  }

  litex_done();
}

void app_main(void) {
  BaseType_t rc =
      xTaskCreate(blinky_task, "blinky", configMINIMAL_STACK_SIZE * 2, NULL,
                  tskIDLE_PRIORITY + 1, NULL);

  configASSERT(rc == pdPASS);
  (void)rc;
}

int main(void) {
  puts("\n--========= freertos-on-litex =========--");
  printf("FreeRTOS:        %s    heap: %u bytes\n", tskKERNEL_VERSION_NUMBER,
         (unsigned)configTOTAL_HEAP_SIZE);
  printf("CPU:             %s @ %u Hz   tick: %u Hz\n", CONFIG_CPU_HUMAN_NAME,
         (unsigned)CONFIG_CLOCK_FREQUENCY, (unsigned)configTICK_RATE_HZ);
  printf("Demo:            %s\n", FREERTOS_DEMO_NAME);
  puts("");

  ble_main();
  app_main();

  /* vTaskStartScheduler does not return on success. If it does, the
   * most common cause is a heap too small for the idle + timer tasks. */
  vTaskStartScheduler();
  litex_fail("scheduler returned");
  return 0;
}
