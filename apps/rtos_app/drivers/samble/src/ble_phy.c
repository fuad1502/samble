#include "samble_phy.h"

#include "controller/ble_ll.h"
#include "controller/ble_phy.h"
#include "hal/hal_timer.h"

#include "generated/csr.h"
#include "irq.h"
#include <stdio.h>

#define BUFFER_DEPTH 1020

enum phy_state_t {
  PHY_STATE_IDLE = 0,
  PHY_STATE_RX,
  PHY_STATE_TX,
};

enum phy_rx_state_t {
  PHY_RX_STATE_IDLE = 0,
  PHY_RX_STATE_HDR_RCV,
};

static void rx_start_timer_cb(void *arg);
static void samble_phy_isr_handler(void);
static void samble_phy_enable(void);
static void samble_phy_disable(void);

static struct hal_timer rx_start_timer;

static enum phy_state_t phy_state;
static enum phy_rx_state_t phy_rx_state;
static int phy_ch_idx;
static uint32_t phy_aa;
static uint32_t phy_crcinit;
static uint8_t phy_rx_pdu_buf[256];
static struct ble_mbuf_hdr phy_rx_hdr_buf;

static int dbg_phy_enable_count;
static int dbg_phy_disable_count;
static int dbg_phy_rx_header_count;
static int dbg_phy_rx_pdu_count;
static int dbg_phy_rx_invalid_count;

int ble_phy_init(void) {
  phy_state = PHY_STATE_IDLE;
  phy_rx_state = PHY_RX_STATE_IDLE;
  dbg_phy_enable_count = 0;
  dbg_phy_disable_count = 0;
  dbg_phy_rx_header_count = 0;
  dbg_phy_rx_pdu_count = 0;
  dbg_phy_rx_invalid_count = 0;
  return 0;
}

void ble_phy_disable(void) {
  samble_phy_disable();
  dbg_phy_disable_count++;
  phy_state = PHY_STATE_IDLE;
  printf("D: %d %d %d\n", dbg_phy_rx_header_count, dbg_phy_rx_pdu_count,
         dbg_phy_rx_invalid_count);
  return;
}

void ble_phy_rfclk_enable(void) { return; }

void ble_phy_rfclk_disable(void) { return; }

int ble_phy_setchan(uint8_t chan, uint32_t access_addr, uint32_t crcinit) {
  phy_ch_idx = chan;
  phy_aa = access_addr;
  phy_crcinit = crcinit;
  samble_phy_aa_write(access_addr);
  samble_phy_ch_idx_write(chan);
  return 0;
}

int ble_phy_rx_set_start_time(uint32_t cputime, uint8_t rem_usecs) {
  hal_timer_stop(&rx_start_timer);
  hal_timer_set_cb(MYNEWT_VAL(OS_CPUTIME_TIMER_NUM), &rx_start_timer,
                   rx_start_timer_cb, (void *)(uintptr_t)rem_usecs);
  hal_timer_start_at(&rx_start_timer, cputime);
  return 0;
}

void ble_phy_rxpdu_copy(uint8_t *dptr, struct os_mbuf *rxpdu) {
  struct os_mbuf *om = rxpdu;
  uint8_t *src = dptr;
  uint32_t rem_len = OS_MBUF_PKTHDR(om)->omp_len;

  while (rem_len > 0 && om != NULL) {
    uint32_t space = OS_MBUF_TRAILINGSPACE(om);
    uint32_t copy_len = (rem_len < space) ? rem_len : space;

    memcpy(om->om_data, src, copy_len);
    om->om_len = copy_len;
    om = om->om_next.sle_next;

    src += copy_len;
    rem_len -= copy_len;
  }

  memcpy(BLE_MBUF_HDR_PTR(rxpdu), &phy_rx_hdr_buf, sizeof(struct ble_mbuf_hdr));
}

void ble_phy_transition_set(uint8_t trans, uint16_t usecs) { return; }

int ble_phy_tx(ble_phy_tx_pducb_t pducb, void *pducb_arg) {
  phy_state = PHY_STATE_TX;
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

  if (pending & (1 << CSR_SAMBLE_PHY_EV_PENDING_HEADER_DETECT_OFFSET)) {
    assert(phy_rx_state == PHY_RX_STATE_IDLE);
    phy_rx_state = PHY_RX_STATE_HDR_RCV;

    dbg_phy_rx_header_count++;

    if (phy_state == PHY_STATE_RX) {
      uint16_t header = samble_phy_rx_header_read();
      uint32_t timestamp = samble_phy_rx_timestamp_read();
      uint8_t ch_idx = samble_phy_rx_ch_idx_read();

      phy_rx_pdu_buf[0] = header & 0xFF;
      phy_rx_pdu_buf[1] = (header >> 8) & 0xFF;

      phy_rx_hdr_buf.beg_cputime =
          (uint64_t)timestamp * MYNEWT_VAL(OS_CPUTIME_FREQ) / 1000000;
      phy_rx_hdr_buf.rem_usecs =
          timestamp - (uint64_t)phy_rx_hdr_buf.beg_cputime * 1000000 /
                          MYNEWT_VAL(OS_CPUTIME_FREQ);
      assert(phy_rx_hdr_buf.rem_usecs <= 31);

      phy_rx_hdr_buf.rxinfo.flags = 0;
      phy_rx_hdr_buf.rxinfo.rx_state = BLE_LL_STATE_SCANNING;
      phy_rx_hdr_buf.rxinfo.channel = ch_idx;
      phy_rx_hdr_buf.rxinfo.handle = 0;
      phy_rx_hdr_buf.rxinfo.phy = BLE_PHY_1M;
      phy_rx_hdr_buf.rxinfo.phy_mode = BLE_PHY_MODE_1M;

      ble_ll_rx_start(phy_rx_pdu_buf, ch_idx, &phy_rx_hdr_buf);
    }
  }

  if (pending & (1 << CSR_SAMBLE_PHY_EV_PENDING_PDU_DETECT_OFFSET)) {
    assert(phy_rx_state == PHY_RX_STATE_HDR_RCV);
    phy_rx_state = PHY_RX_STATE_IDLE;

    dbg_phy_rx_pdu_count++;

    uint32_t metadata = samble_phy_rx_metadata_read();
    uint8_t valid = metadata >> CSR_SAMBLE_PHY_RX_METADATA_VALID_OFFSET & 0b1;
    if (!valid)
      dbg_phy_rx_invalid_count++;

    if (phy_state == PHY_STATE_RX) {
      uint16_t pdu_len =
          metadata >> CSR_SAMBLE_PHY_RX_METADATA_PDU_LEN_OFFSET & 0xff;
      uint32_t start_addr = samble_phy_rx_payload_buf_head_ptr_read();

      for (int i = 0; i < pdu_len; i++) {
        uint32_t addr = (start_addr + i) % BUFFER_DEPTH;
        samble_phy_rx_payload_buf_ptr_write(addr);
        phy_rx_pdu_buf[2 + i] = samble_phy_rx_payload_buf_data_read();
      }

      if (valid) {
        phy_rx_hdr_buf.rxinfo.flags |= BLE_MBUF_HDR_F_CRC_OK;
      }

      ble_ll_rx_end(phy_rx_pdu_buf, &phy_rx_hdr_buf);
    }

    samble_phy_rx_payload_buf_pop_write(1);
  }
}

static void samble_phy_enable(void) {
  samble_phy_ev_enable_write(
      1 << CSR_SAMBLE_PHY_EV_ENABLE_PDU_DETECT_OFFSET |
      1 << CSR_SAMBLE_PHY_EV_ENABLE_HEADER_DETECT_OFFSET);
  irq_setmask(irq_getmask() | 1 << SAMBLE_PHY_INTERRUPT);
  samble_phy_abort_write(0);
}

static void samble_phy_disable(void) {
  samble_phy_abort_write(1);
  samble_phy_ev_enable_write(0);
  irq_setmask(irq_getmask() & ~(1 << SAMBLE_PHY_INTERRUPT));
}
