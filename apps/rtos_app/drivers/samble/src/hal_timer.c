#include <assert.h>

#include "hal/hal_timer.h"
#include "samble_os_timer.h"

#include "irq.h"
#include "os/os.h"

static void samble_os_timer_isr_handler(void);
static void samble_os_timer_enable(void);
static void samble_os_timer_disable(void);

static struct hal_timer *timer_head = NULL;
static int num_of_timers = 0;

int hal_timer_init(int timer_num, void *cfg) {
  assert(timer_num == MYNEWT_VAL(OS_CPUTIME_TIMER_NUM));
  assert(cfg == NULL);
  timer_head = NULL;
  samble_os_timer_disable();
  return 0;
}

int hal_timer_config(int timer_num, uint32_t freq_hz) {
  assert(timer_num == MYNEWT_VAL(OS_CPUTIME_TIMER_NUM));
  assert(freq_hz == MYNEWT_VAL(OS_CPUTIME_FREQ));
  return 0;
}

int hal_timer_set_cb(int timer_num, struct hal_timer *tmr, hal_timer_cb cb_func,
                     void *arg) {
  assert(timer_num == MYNEWT_VAL(OS_CPUTIME_TIMER_NUM));
  tmr->cb_func = cb_func;
  tmr->cb_arg = arg;
  return 0;
}

int hal_timer_stop(struct hal_timer *tmr) {
  os_sr_t sr;

  OS_ENTER_CRITICAL(sr);

  // Find position
  struct hal_timer *prev = NULL;
  struct hal_timer *pos = timer_head;
  uint8_t found = 0;
  while (pos != NULL) {
    if (pos == tmr) {
      found = 1;
      break;
    }
    prev = pos;
    pos = pos->link.tqe_next;
  }

  if (!found) {
    OS_EXIT_CRITICAL(sr);
    return -1;
  }

  // Remove timer
  if (prev == NULL) {
    timer_head = tmr->link.tqe_next;
    uint32_t current_time = samble_os_timer_counter_read();
    if ((int32_t)(timer_head->expiry - current_time) <= 0) {
      samble_os_timer_trigger_write(1);
    } else {
      samble_os_timer_compare_write(timer_head->expiry);
    }
  } else {
    prev->link.tqe_next = tmr->link.tqe_next;
  }

  // Update number of timers
  num_of_timers--;
  if (num_of_timers == 0)
    samble_os_timer_disable();

  OS_EXIT_CRITICAL(sr);

  return 0;
}

int hal_timer_start_at(struct hal_timer *tmr, uint32_t tick) {
  os_sr_t sr;

  tmr->expiry = tick;

  uint32_t current_time = samble_os_timer_counter_read();
  int32_t time_to_expiry = (int32_t)(tick - current_time);

  OS_ENTER_CRITICAL(sr);

  // Find position
  struct hal_timer *prev = NULL;
  struct hal_timer *pos = timer_head;
  while (pos != NULL &&
         time_to_expiry > (int32_t)(pos->expiry - current_time)) {
    prev = pos;
    pos = pos->link.tqe_next;
  }

  // Insert timer
  if (prev == NULL) {
    tmr->link.tqe_next = pos;
    timer_head = tmr;
    uint32_t current_time = samble_os_timer_counter_read();
    if ((int32_t)(timer_head->expiry - current_time) <= 0) {
      samble_os_timer_trigger_write(1);
    } else {
      samble_os_timer_compare_write(timer_head->expiry);
    }
  } else {
    tmr->link.tqe_next = pos;
    prev->link.tqe_next = tmr;
  }

  // Update number of timers
  num_of_timers++;
  if (num_of_timers == 1)
    samble_os_timer_enable();

  OS_EXIT_CRITICAL(sr);

  return 0;
}

uint32_t hal_timer_read(int timer_num) {
  assert(timer_num == MYNEWT_VAL(OS_CPUTIME_TIMER_NUM));
  return samble_os_timer_counter_read();
}

void samble_os_timer_init(void) {
  ble_npl_hw_set_isr(SAMBLE_OS_TIMER_INTERRUPT, samble_os_timer_isr_handler);
  return;
}

static void samble_os_timer_isr_handler(void) {
  os_sr_t sr;

  uint32_t pending = samble_os_timer_ev_pending_read();
  samble_os_timer_ev_pending_write(pending);

  OS_ENTER_CRITICAL(sr);

  // Invoke callbacks
  struct hal_timer *pos = timer_head;
  while (pos != NULL &&
         (int32_t)(pos->expiry - samble_os_timer_counter_read()) <= 0) {
    if (pos->cb_func) {
      pos->cb_func(pos->cb_arg);
    }
    pos = pos->link.tqe_next;
    num_of_timers--;
  }

  // Update timer HEAD & CMP
  timer_head = pos;
  if (timer_head != NULL) {
    uint32_t current_time = samble_os_timer_counter_read();
    if ((int32_t)(timer_head->expiry - current_time) <= 0) {
      samble_os_timer_trigger_write(1);
    } else {
      samble_os_timer_compare_write(timer_head->expiry);
    }
  } else {
    samble_os_timer_disable();
  }

  OS_EXIT_CRITICAL(sr);
}

static void samble_os_timer_enable(void) {
  samble_os_timer_ev_enable_write(1
                                  << CSR_SAMBLE_OS_TIMER_EV_ENABLE_CMP_OFFSET);
  irq_setmask(irq_getmask() | 1 << SAMBLE_OS_TIMER_INTERRUPT);
}

static void samble_os_timer_disable(void) {
  samble_os_timer_ev_enable_write(0
                                  << CSR_SAMBLE_OS_TIMER_EV_ENABLE_CMP_OFFSET);
  irq_setmask(irq_getmask() & ~(1 << SAMBLE_OS_TIMER_INTERRUPT));
  uint32_t pending = samble_os_timer_ev_pending_read();
  samble_os_timer_ev_pending_write(pending);
}
