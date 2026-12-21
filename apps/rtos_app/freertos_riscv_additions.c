#include "FreeRTOS.h"
#include "task.h"

#include "freertos_riscv_additions.h"

void vPortEnterCritical(void) { portENTER_CRITICAL(); }

void vPortExitCritical(void) { portEXIT_CRITICAL(); }
