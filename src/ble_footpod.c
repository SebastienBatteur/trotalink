// Serveur footpod RSC (0x1814) + Device Information + Battery, vers la montre.
#include <string.h>
#include "app.h"
#include "ble.h"
#include "control.h"
#include "esp_log.h"
#include "host/ble_hs.h"
#include "host/ble_store.h"
#include "services/gap/ble_svc_gap.h"

static const char *TAG = "footpod";

static uint16_t s_meas_handle, s_sccp_handle, s_batt_handle;
static volatile bool s_connected;
static volatile uint16_t s_conn;

static int access_cb(uint16_t conn, uint16_t attr, struct ble_gatt_access_ctxt *ctxt, void *arg)
{
    uint16_t uuid = ble_uuid_u16(ctxt->chr->uuid);
    switch (uuid) {
    case RSC_UUID_FEATURE: {
        uint16_t f = RSC_FEATURES;
        return os_mbuf_append(ctxt->om, &f, 2) == 0 ? 0 : BLE_ATT_ERR_INSUFFICIENT_RES;
    }
    case RSC_UUID_LOCATION: {
        uint8_t loc = 0x01;   // dessus de la chaussure
        return os_mbuf_append(ctxt->om, &loc, 1) == 0 ? 0 : BLE_ATT_ERR_INSUFFICIENT_RES;
    }
    case RSC_UUID_MEASUREMENT: {
        uint8_t b[8];
        size_t n = fp_encode_rsc(b, 0, 0, 0);
        return os_mbuf_append(ctxt->om, b, n) == 0 ? 0 : BLE_ATT_ERR_INSUFFICIENT_RES;
    }
    case RSC_UUID_CONTROL:
        if (ctxt->op == BLE_GATT_ACCESS_OP_WRITE_CHR) {
            uint8_t op = 0;
            if (OS_MBUF_PKTLEN(ctxt->om) >= 1) os_mbuf_copydata(ctxt->om, 0, 1, &op);
            uint8_t rsp[3] = {0x10, op, 0x02};   // opcode non pris en charge
            struct os_mbuf *om = ble_hs_mbuf_from_flat(rsp, sizeof rsp);
            if (om) ble_gatts_indicate_custom(conn, s_sccp_handle, om);
            ESP_LOGI(TAG, "SC Control Point 0x%02x (non pris en charge)", op);
        }
        return 0;
    case 0x2A29: return os_mbuf_append(ctxt->om, "Trotalink", 9) == 0 ? 0 : BLE_ATT_ERR_INSUFFICIENT_RES;
    case 0x2A24: return os_mbuf_append(ctxt->om, "FTMS-RSC", 8) == 0 ? 0 : BLE_ATT_ERR_INSUFFICIENT_RES;
    case 0x2A26: return os_mbuf_append(ctxt->om, "1.0", 3) == 0 ? 0 : BLE_ATT_ERR_INSUFFICIENT_RES;
    case 0x2A19: {
        uint8_t lvl = 100;    // simuler la batterie aide l'appairage Garmin (QZ)
        return os_mbuf_append(ctxt->om, &lvl, 1) == 0 ? 0 : BLE_ATT_ERR_INSUFFICIENT_RES;
    }
    default:
        return BLE_ATT_ERR_UNLIKELY;
    }
}

static const struct ble_gatt_svc_def s_svcs[] = {
    {
        .type = BLE_GATT_SVC_TYPE_PRIMARY,
        .uuid = BLE_UUID16_DECLARE(RSC_UUID_SERVICE),
        .characteristics = (struct ble_gatt_chr_def[]){
            {.uuid = BLE_UUID16_DECLARE(RSC_UUID_MEASUREMENT), .access_cb = access_cb,
             .flags = BLE_GATT_CHR_F_NOTIFY, .val_handle = &s_meas_handle},
            {.uuid = BLE_UUID16_DECLARE(RSC_UUID_FEATURE), .access_cb = access_cb, .flags = BLE_GATT_CHR_F_READ},
            {.uuid = BLE_UUID16_DECLARE(RSC_UUID_LOCATION), .access_cb = access_cb, .flags = BLE_GATT_CHR_F_READ},
            {.uuid = BLE_UUID16_DECLARE(RSC_UUID_CONTROL), .access_cb = access_cb,
             .flags = BLE_GATT_CHR_F_WRITE | BLE_GATT_CHR_F_INDICATE, .val_handle = &s_sccp_handle},
            {0},
        },
    },
    {
        .type = BLE_GATT_SVC_TYPE_PRIMARY,
        .uuid = BLE_UUID16_DECLARE(0x180A),
        .characteristics = (struct ble_gatt_chr_def[]){
            {.uuid = BLE_UUID16_DECLARE(0x2A29), .access_cb = access_cb, .flags = BLE_GATT_CHR_F_READ},
            {.uuid = BLE_UUID16_DECLARE(0x2A24), .access_cb = access_cb, .flags = BLE_GATT_CHR_F_READ},
            {.uuid = BLE_UUID16_DECLARE(0x2A26), .access_cb = access_cb, .flags = BLE_GATT_CHR_F_READ},
            {0},
        },
    },
    {
        .type = BLE_GATT_SVC_TYPE_PRIMARY,
        .uuid = BLE_UUID16_DECLARE(0x180F),
        .characteristics = (struct ble_gatt_chr_def[]){
            {.uuid = BLE_UUID16_DECLARE(0x2A19), .access_cb = access_cb,
             .flags = BLE_GATT_CHR_F_READ | BLE_GATT_CHR_F_NOTIFY, .val_handle = &s_batt_handle},
            {0},
        },
    },
    {0},
};

int fp_gatt_init(void)
{
    int rc = ble_gatts_count_cfg(s_svcs);
    if (rc == 0) rc = ble_gatts_add_svcs(s_svcs);
    return rc;
}

static int gap_cb(struct ble_gap_event *ev, void *arg);

void fp_quiet(void)
{
    ble_gap_adv_stop();
    fp_disconnect_watch();
}

void fp_adv_start(void)
{
    if (s_connected || ble_quiet()) return;
    struct ble_hs_adv_fields f;
    memset(&f, 0, sizeof f);
    f.flags = BLE_HS_ADV_F_DISC_GEN | BLE_HS_ADV_F_BREDR_UNSUP;
    const char *name = ble_svc_gap_device_name();
    f.name = (const uint8_t *)name;
    f.name_len = (uint8_t)strlen(name);
    f.name_is_complete = 1;
    static const ble_uuid16_t uuids[] = {BLE_UUID16_INIT(RSC_UUID_SERVICE)};
    f.uuids16 = uuids;
    f.num_uuids16 = 1;
    f.uuids16_is_complete = 1;
    f.appearance = 0x0440;
    f.appearance_is_present = 1;
    int rc = ble_gap_adv_set_fields(&f);
    if (rc != 0) {
        ESP_LOGE(TAG, "donnees d'annonce : %d", rc);
        return;
    }
    struct ble_gap_adv_params p;
    memset(&p, 0, sizeof p);
    p.conn_mode = BLE_GAP_CONN_MODE_UND;
    p.disc_mode = BLE_GAP_DISC_MODE_GEN;
    p.itvl_min = 160;   // 100 ms : une Garmin rate une annonce à 1 s
    p.itvl_max = 160;
    rc = ble_gap_adv_start(g_own_addr_type, NULL, BLE_HS_FOREVER, &p, gap_cb, NULL);
    if (rc != 0 && rc != BLE_HS_EALREADY) ESP_LOGE(TAG, "annonce impossible : %d", rc);
    else ESP_LOGI(TAG, "annonce « %s »", name);
}

void fp_notify(uint16_t speed_cs, uint8_t cadence_spm, uint32_t distance_dm)
{
    if (!s_connected) return;
    uint8_t b[8];
    size_t n = fp_encode_rsc(b, speed_cs, cadence_spm, distance_dm);
    struct os_mbuf *om = ble_hs_mbuf_from_flat(b, (uint16_t)n);
    if (!om) return;
    // Envoyé dès la connexion, sans attendre l'abonnement : la montre se reconnecte parfois
    // sans le redemander. L'abonnement n'est jamais remis à zéro ici.
    ble_gatts_notify_custom(s_conn, s_meas_handle, om);
}

void fp_disconnect_watch(void)
{
    if (s_connected) ble_gap_terminate(s_conn, BLE_ERR_REM_USER_CONN_TERM);
}

// Adresse d'identité de la montre, pour l'identifiant salé quand le champ n'est pas installé
// (spécification d'essai, § 5.1) : seulement si elle est publique ou aléatoire statique. Une adresse
// privée (résoluble ou non) changerait d'un essai à l'autre : pas d'identifiant dans ce cas.
static void watch_addr(uint16_t conn)
{
    struct ble_gap_conn_desc d;
    if (ble_gap_conn_find(conn, &d) != 0) return;
    const ble_addr_t *a = &d.peer_id_addr;
    bool stable = a->type == BLE_ADDR_PUBLIC || (a->type == BLE_ADDR_RANDOM && (a->val[5] & 0xC0) == 0xC0);
    control_on_watch_addr(stable ? a->val : NULL);
}

static int gap_cb(struct ble_gap_event *ev, void *arg)
{
    uint32_t now = app_now_ms();
    switch (ev->type) {
    case BLE_GAP_EVENT_CONNECT:
        if (ev->connect.status != 0) {
            fp_adv_start();
            return 0;
        }
        s_conn = ev->connect.conn_handle;
        s_connected = true;
        if (ble_quiet()) {   // mise à jour en cours
            ble_gap_terminate(s_conn, BLE_ERR_REM_USER_CONN_TERM);
            return 0;
        }
        app_lock();
        g_app.watch_connected = true;
        g_app.watch_conn = s_conn;
        g_app.watch_encrypted = false;
        app_unlock();
        app_event("Montre connectee au footpod");
        watch_addr(s_conn);
        hr_on_watch_connected(s_conn, now);
        return 0;
    case BLE_GAP_EVENT_DISCONNECT:
        s_connected = false;
        app_lock();
        g_app.watch_connected = false;
        g_app.watch_encrypted = false;
        g_app.watch_subscribed = false;
        app_unlock();
        app_event("Montre deconnectee (raison %d)", ev->disconnect.reason);
        hr_on_watch_disconnected();
        fp_adv_start();
        return 0;
    case BLE_GAP_EVENT_ADV_COMPLETE:
        fp_adv_start();
        return 0;
    case BLE_GAP_EVENT_SUBSCRIBE:
        if (ev->subscribe.attr_handle == s_meas_handle) {
            ESP_LOGI(TAG, "montre abonnee aux mesures : %d", ev->subscribe.cur_notify);
            app_lock();
            g_app.watch_subscribed = ev->subscribe.cur_notify;
            app_unlock();
        }
        return 0;
    case BLE_GAP_EVENT_ENC_CHANGE:
        ESP_LOGI(TAG, "chiffrement : %d", ev->enc_change.status);
        if (ev->enc_change.status == 0) {
            app_lock();
            g_app.watch_encrypted = true;
            app_unlock();
            watch_addr(ev->enc_change.conn_handle);   // adresse d'identité connue après l'appairage
            hr_on_watch_encrypted(now);
        }
        return 0;
    case BLE_GAP_EVENT_REPEAT_PAIRING: {
        // La montre a oublié l'appairage : on efface l'ancien et on recommence.
        struct ble_gap_conn_desc d;
        if (ble_gap_conn_find(ev->repeat_pairing.conn_handle, &d) == 0) ble_store_util_delete_peer(&d.peer_id_addr);
        app_event("Montre : nouvel appairage");
        return BLE_GAP_REPEAT_PAIRING_RETRY;
    }
    case BLE_GAP_EVENT_NOTIFY_RX:
        hr_on_notify(ev);
        return 0;
    case BLE_GAP_EVENT_MTU:
        ESP_LOGI(TAG, "MTU %d", ev->mtu.value);
        return 0;
    default:
        return 0;
    }
}
