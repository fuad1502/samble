#include "ble_app.h"

#include "generated/csr.h"

#include "console/console.h"
#include "host/ble_hs.h"
#include "nimble/nimble_port.h"
#include "nimble/nimble_port_freertos.h"

#include "samble_os_timer.h"
#include "samble_phy.h"

static void scan(void);

static void ble_addr_str(const uint8_t *addr, char *buf, size_t buf_sz) {
  snprintf(buf, buf_sz, "%02x:%02x:%02x:%02x:%02x:%02x", addr[5], addr[4],
           addr[3], addr[2], addr[1], addr[0]);
};

static void print_bytes(const uint8_t *bytes, int len) {
  for (int i = 0; i < len; i++) {
    console_printf("%s%02x", i != 0 ? ":" : "", bytes[i]);
  }
}

static void print_adv_fields(const struct ble_hs_adv_fields *fields) {
  char uuid_buf[BLE_UUID_STR_LEN];
  char name_buf[BLE_HS_ADV_MAX_SZ];
  char addr_buf[18];

  if (fields->flags != 0) {
    console_printf("    flags = 0x%02x\n", fields->flags);
  }

  if (fields->uuids16 != NULL) {
    console_printf("    uuids16 (%scomplete) = ",
                   fields->uuids16_is_complete ? "" : "in");
    for (int i = 0; i < fields->num_uuids16; i++) {
      ble_uuid_to_str(&fields->uuids16[i].u, uuid_buf);
      console_printf("%s ", uuid_buf);
    }
    console_printf("\n");
  }

  if (fields->uuids32 != NULL) {
    console_printf("    uuids32 (%scomplete) = ",
                   fields->uuids32_is_complete ? "" : "in");
    for (int i = 0; i < fields->num_uuids32; i++) {
      ble_uuid_to_str(&fields->uuids32[i].u, uuid_buf);
      console_printf("%s ", uuid_buf);
    }
    console_printf("\n");
  }

  if (fields->uuids128 != NULL) {
    console_printf("    uuids128 (%scomplete) = ",
                   fields->uuids128_is_complete ? "" : "in");
    for (int i = 0; i < fields->num_uuids128; i++) {
      ble_uuid_to_str(&fields->uuids128[i].u, uuid_buf);
      console_printf("%s ", uuid_buf);
    }
    console_printf("\n");
  }

  if (fields->name != NULL) {
    assert(fields->name_len < sizeof name_buf - 1);
    memcpy(name_buf, fields->name, fields->name_len);
    name_buf[fields->name_len] = '\0';
    console_printf("    name (%scomplete) = %s\n",
                   fields->name_is_complete ? "" : "in", name_buf);
  }

  if (fields->tx_pwr_lvl_is_present) {
    console_printf("    tx_pwr_lvl=%d\n", fields->tx_pwr_lvl);
  }

  if (fields->slave_itvl_range != NULL) {
    console_printf("    slave_itvl_range = ");
    print_bytes(fields->slave_itvl_range, BLE_HS_ADV_SLAVE_ITVL_RANGE_LEN);
    console_printf("\n");
  }

  if (fields->svc_data_uuid16 != NULL) {
    console_printf("    svc_data_uuid16 = ");
    print_bytes(fields->svc_data_uuid16, fields->svc_data_uuid16_len);
    console_printf("\n");
  }

  if (fields->public_tgt_addr != NULL) {
    console_printf("    public_tgt_addr = ");
    const uint8_t *addr = fields->public_tgt_addr;
    for (int i = 0; i < fields->num_public_tgt_addrs; i++) {
      ble_addr_str(addr, addr_buf, sizeof(addr_buf));
      console_printf("%s ", addr_buf);
      addr += BLE_HS_ADV_PUBLIC_TGT_ADDR_ENTRY_LEN;
    }
    console_printf("\n");
  }

  if (fields->appearance_is_present) {
    console_printf("    appearance = 0x%04x\n", fields->appearance);
  }

  if (fields->adv_itvl_is_present) {
    console_printf("    adv_itvl = 0x%04x\n", fields->adv_itvl);
  }

  if (fields->svc_data_uuid32 != NULL) {
    console_printf("    svc_data_uuid32 = ");
    print_bytes(fields->svc_data_uuid32, fields->svc_data_uuid32_len);
    console_printf("\n");
  }

  if (fields->svc_data_uuid128 != NULL) {
    console_printf("    svc_data_uuid128 = ");
    print_bytes(fields->svc_data_uuid128, fields->svc_data_uuid128_len);
    console_printf("\n");
  }

  if (fields->uri != NULL) {
    console_printf("    uri = ");
    print_bytes(fields->uri, fields->uri_len);
    console_printf("\n");
  }

  if (fields->mfg_data != NULL) {
    console_printf("    mfg_data = ");
    print_bytes(fields->mfg_data, fields->mfg_data_len);
    console_printf("\n");
  }
}

static int scan_event(struct ble_gap_event *event, void *arg) {

  switch (event->type) {
  case BLE_GAP_EVENT_DISC: {
    struct ble_hs_adv_fields fields;
    int rc = ble_hs_adv_parse_fields(&fields, event->disc.data,
                                     event->disc.length_data);
    if (rc != 0) {
      return 0;
    }

    char addr_buf[18];
    ble_addr_str(event->disc.addr.val, addr_buf, sizeof(addr_buf));
    console_printf("Advertising address: %s\n", addr_buf);
    print_adv_fields(&fields);

    return 0;
  }
  case BLE_GAP_EVENT_DISC_COMPLETE:
    console_printf("Discovery completed, terminaton code: %d\n",
                   event->disc_complete.reason);
    scan();
    return 0;
  default:
    console_printf("Discovery event not handled\n");
    return 0;
  }
}

static void scan(void) {
  struct ble_gap_disc_params scan_params = {0};
  scan_params.itvl = 500;
  scan_params.window = 250;
  scan_params.filter_policy = BLE_HCI_SCAN_FILT_NO_WL;
  scan_params.limited = 0;
  scan_params.passive = 1;
  scan_params.filter_duplicates = 1;

  ble_gap_disc(BLE_OWN_ADDR_RANDOM, 1000, &scan_params, scan_event, NULL);
}

static void ble_app_set_addr(void) {
  ble_addr_t addr;
  int rc;

  rc = ble_hs_id_gen_rnd(1, &addr);
  assert(rc == 0);

  rc = ble_hs_id_set_rnd(addr.val);
  assert(rc == 0);
}

static void on_sync(void) {
  ble_app_set_addr();
  scan();
}

static void on_reset(int reason) {
  console_printf("Resetting state; reason=%d\n", reason);
}

static void ble_host_task(void *param) { nimble_port_run(); }

void ble_main(void) {
  nimble_port_init();
  nimble_port_freertos_init(ble_host_task);

  ble_hs_cfg.sync_cb = on_sync;
  ble_hs_cfg.reset_cb = on_reset;

  samble_phy_init();
  samble_os_timer_init();
}
