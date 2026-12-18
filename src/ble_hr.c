// FC lue sur la liaison ouverte par la montre (diffusion FC activée dans l'activité).
// L'ESP32 est périphérique sur cette liaison mais peut y être client GATT.
#include <string.h>
#include "app.h"
#include "ble.h"
#include "control.h"
#include "esp_log.h"
#include "host/ble_hs.h"

static const char *TAG = "fc";

#define HR_SVC 0x180D
#define HR_MEAS 0x2A37
#define FIRST_TRY_MS 3000
#define RETRY_MS 60000
#define SILENT_MS 10000

typedef enum { H_IDLE, H_BUSY, H_SUBSCRIBED } hstate_t;

static struct {
    volatile bool watch;
    volatile uint16_t conn;
    volatile hstate_t st;
    volatile uint32_t next_try;
    volatile uint32_t last_rx;
    uint16_t svc_start, svc_end, val, cccd;
} H;

static void fail(const char *why)
{
    ESP_LOGI(TAG, "%s ; nouvel essai dans %d s", why, RETRY_MS / 1000);
    H.st = H_IDLE;
    H.next_try = app_now_ms() + RETRY_MS;
}

static int cccd_cb(uint16_t conn, const struct ble_gatt_error *err, struct ble_gatt_attr *a, void *arg)
{
    if (err->status != 0) {
        fail("abonnement FC refuse");
        return 0;
    }
    H.st = H_SUBSCRIBED;
    H.last_rx = app_now_ms();
    app_lock();
    g_app.hr_subscribed = true;
    app_unlock();
    app_event("FC de la montre : abonne");
    return 0;
}

static int dsc_cb(uint16_t conn, const struct ble_gatt_error *err, uint16_t vh, const struct ble_gatt_dsc *d, void *arg)
{
    if (err->status == 0 && d) {
        if (ble_uuid_u16(&d->uuid.u) == 0x2902 && !H.cccd) H.cccd = d->handle;
        return 0;
    }
    if (!H.cccd) {
        fail("pas de CCCD FC");
        return 0;
    }
    uint8_t v[2] = {1, 0};
    if (ble_gattc_write_flat(H.conn, H.cccd, v, 2, cccd_cb, NULL) != 0) fail("ecriture CCCD FC impossible");
    return 0;
}

static int chr_cb(uint16_t conn, const struct ble_gatt_error *err, const struct ble_gatt_chr *c, void *arg)
{
    if (err->status == 0 && c) {
        if (!H.val) H.val = c->val_handle;
        return 0;
    }
    if (!H.val) {
        fail("pas de mesure FC");
        return 0;
    }
    H.cccd = 0;
    if (ble_gattc_disc_all_dscs(H.conn, H.val, H.svc_end, dsc_cb, NULL) != 0) fail("descripteurs FC");
    return 0;
}

static int svc_cb(uint16_t conn, const struct ble_gatt_error *err, const struct ble_gatt_svc *s, void *arg)
{
    if (err->status == 0 && s) {
        H.svc_start = s->start_handle;
        H.svc_end = s->end_handle;
        return 0;
    }
    if (!H.svc_start) {
        fail("la montre ne diffuse pas la FC (Parametres Course tapis > Diffusion de la FC)");
        return 0;
    }
    H.val = 0;
    if (ble_gattc_disc_chrs_by_uuid(H.conn, H.svc_start, H.svc_end, BLE_UUID16_DECLARE(HR_MEAS), chr_cb, NULL) != 0)
        fail("caracteristiques FC");
    return 0;
}

static void start_discovery(void)
{
    H.st = H_BUSY;
    H.svc_start = H.svc_end = H.val = H.cccd = 0;
    if (ble_gattc_disc_svc_by_uuid(H.conn, BLE_UUID16_DECLARE(HR_SVC), svc_cb, NULL) != 0)
        fail("recherche du service FC impossible");
}

void hr_on_watch_connected(uint16_t conn, uint32_t now)
{
    H.watch = true;
    H.conn = conn;
    H.st = H_IDLE;
    H.next_try = now + FIRST_TRY_MS;
}

void hr_on_watch_encrypted(uint32_t now)
{
    if (H.st != H_SUBSCRIBED) {
        H.st = H_IDLE;
        H.next_try = now + 500;
    }
}

void hr_on_watch_disconnected(void)
{
    H.watch = false;
    H.st = H_IDLE;
    app_lock();
    g_app.hr_subscribed = false;
    app_unlock();
}

void hr_on_notify(const struct ble_gap_event *ev)
{
    if (ev->notify_rx.attr_handle != H.val || !H.val) return;
    uint8_t b[8];
    int n = OS_MBUF_PKTLEN(ev->notify_rx.om);
    if (n < 2) return;
    if (n > (int)sizeof b) n = sizeof b;
    os_mbuf_copydata(ev->notify_rx.om, 0, n, b);
    uint16_t bpm = (b[0] & 1) ? (uint16_t)(b[1] | (b[2] << 8)) : b[1];
    H.last_rx = app_now_ms();
    if (bpm > 255) bpm = 0;
    control_on_hr((uint8_t)bpm);
}

void hr_tick(uint32_t now)
{
    if (!H.watch) return;
    if (H.st == H_SUBSCRIBED && (int32_t)(now - H.last_rx) > SILENT_MS && (int32_t)(now - H.next_try) >= 0) {
        // La montre a cessé de diffuser (activité arrêtée…) : on se réabonne plus tard.
        app_lock();
        g_app.hr_subscribed = false;
        app_unlock();
        ESP_LOGI(TAG, "plus de FC depuis %d s, nouvel abonnement", SILENT_MS / 1000);
        H.next_try = now + RETRY_MS;
        start_discovery();
        return;
    }
    if (H.st == H_IDLE && (int32_t)(now - H.next_try) >= 0) start_discovery();
}
