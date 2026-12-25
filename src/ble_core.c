#include "ble.h"
#include "app.h"
#include "esp_log.h"
#include "host/ble_hs.h"
#include "host/util/util.h"
#include "nimble/nimble_port.h"
#include "nimble/nimble_port_freertos.h"
#include "services/gap/ble_svc_gap.h"
#include "services/gatt/ble_svc_gatt.h"

static const char *TAG = "ble";
uint8_t g_own_addr_type = BLE_OWN_ADDR_PUBLIC;

void ble_store_config_init(void);

static void on_reset(int reason)
{
    ESP_LOGW(TAG, "hote BLE reinitialise (raison %d)", reason);
}

static void on_sync(void)
{
    // Adresse publique fixe : une adresse aléatoire fait perdre l'appairage de la montre.
    int rc = ble_hs_util_ensure_addr(0);
    if (rc != 0) ESP_LOGE(TAG, "adresse BLE : %d", rc);
    rc = ble_hs_id_infer_auto(0, &g_own_addr_type);
    if (rc != 0) ESP_LOGE(TAG, "type d'adresse : %d", rc);
    uint8_t a[6] = {0};
    ble_hs_id_copy_addr(g_own_addr_type, a, NULL);
    ESP_LOGI(TAG, "adresse %02x:%02x:%02x:%02x:%02x:%02x (type %d)", a[5], a[4], a[3], a[2], a[1], a[0],
             g_own_addr_type);
    fp_adv_start();
    tm_scan_start();
}

static void host_task(void *param)
{
    nimble_port_run();
    nimble_port_freertos_deinit();
}

static volatile bool s_quiet;
bool ble_quiet(void) { return s_quiet; }

// La pile Bluetooth reste en place (cette carte a de la mémoire) : rien à redémarrer si la mise à jour échoue.
void ble_set_quiet(bool on)
{
    if (s_quiet == on) return;
    s_quiet = on;
    if (on) {
        fp_quiet();
        tm_quiet();
    } else {
        fp_adv_start();
        tm_scan_start();
    }
}

void ble_start(void)
{
    ESP_ERROR_CHECK(nimble_port_init());
    ble_hs_cfg.reset_cb = on_reset;
    ble_hs_cfg.sync_cb = on_sync;
    ble_hs_cfg.store_status_cb = ble_store_util_status_rr;
    // Appairage « sans saisie », chiffré, avec bonding (gardé en NVS).
    ble_hs_cfg.sm_io_cap = BLE_SM_IO_CAP_NO_IO;
    ble_hs_cfg.sm_bonding = 1;
    ble_hs_cfg.sm_mitm = 0;
    ble_hs_cfg.sm_sc = 1;
    ble_hs_cfg.sm_our_key_dist = BLE_SM_PAIR_KEY_DIST_ENC | BLE_SM_PAIR_KEY_DIST_ID;
    ble_hs_cfg.sm_their_key_dist = BLE_SM_PAIR_KEY_DIST_ENC | BLE_SM_PAIR_KEY_DIST_ID;

    ble_svc_gap_init();
    ble_svc_gatt_init();
    ESP_ERROR_CHECK(fp_gatt_init() == 0 ? ESP_OK : ESP_FAIL);
    ble_svc_gap_device_name_set("Trotalink");
    ble_svc_gap_device_appearance_set(0x0440);   // capteur de foulée
    ble_store_config_init();
    nimble_port_freertos_init(host_task);
}
