// Client FTMS : recherche du tapis, abonnement, file des commandes Control Point.
#include <stdlib.h>
#include <string.h>
#include "app.h"
#include "ble.h"
#include "control.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "host/ble_hs.h"

static const char *TAG = "tapis";

#define MAX_CHRS 16
#define CMD_TIMEOUT_MS 3000
#define QLEN 8

typedef struct {
    uint16_t def, val, uuid;
    uint8_t props;
} chr_t;

static struct {
    bool scanning, connecting, connected;
    uint16_t conn;
    uint16_t svc_start, svc_end;
    chr_t chrs[MAX_CHRS];
    int nchr;
    int setup_step;
    int sub_idx;               // caractéristique en cours d'abonnement
    uint16_t cccd;
    int dumps;
    bool ready;
    bool have_control;
} T;

// ---------- file des commandes ----------

typedef struct {
    uint8_t buf[3];
    uint8_t len;
} tmcmd_t;

static portMUX_TYPE s_mux = portMUX_INITIALIZER_UNLOCKED;
static tmcmd_t s_q[QLEN];
static int s_qn;
static volatile bool s_busy;
static volatile uint32_t s_busy_since;
static volatile uint8_t s_busy_op;
static volatile bool s_disconnect_req;
// Commande en vol : renvoyée une fois si le tapis répond « contrôle non autorisé » (code 5),
// après une nouvelle demande de contrôle. Jamais si la file a été vidée depuis (STOP, liaison).
static tmcmd_t s_inflight;
static uint32_t s_q_gen, s_inflight_gen;
static bool s_inflight_is_retry, s_next_is_retry;
// Signal (dBm) : relevé à la découverte puis toutes les 10 s pendant la liaison, écrit dans le
// journal à chaque coupure (portée, brouillage).
#define RSSI_PERIOD_MS 10000
static volatile int8_t s_rssi_last;
static volatile uint32_t s_rssi_ms;
static volatile bool s_rssi_due;

static void q_clear(void)
{
    taskENTER_CRITICAL(&s_mux);
    s_qn = 0;
    s_q_gen++;
    s_next_is_retry = false;
    taskEXIT_CRITICAL(&s_mux);
}

static void q_push_locked(const uint8_t *b, size_t len, bool front)   // sous s_mux
{
    if (b[0] == FTMS_OP_SET_SPEED || b[0] == FTMS_OP_SET_INCLINE) {
        for (int i = 0; i < s_qn; i++) {
            if (s_q[i].buf[0] == b[0]) {   // remplace une consigne pas encore partie
                memcpy(s_q[i].buf, b, len);
                return;
            }
        }
    }
    if (s_qn < QLEN) {
        if (front) {
            memmove(&s_q[1], &s_q[0], sizeof(tmcmd_t) * (size_t)s_qn);
            memcpy(s_q[0].buf, b, len);
            s_q[0].len = (uint8_t)len;
        } else {
            memcpy(s_q[s_qn].buf, b, len);
            s_q[s_qn].len = (uint8_t)len;
        }
        s_qn++;
    }
}

static void q_push(const uint8_t *b, size_t len, bool front)
{
    taskENTER_CRITICAL(&s_mux);
    q_push_locked(b, len, front);
    taskEXIT_CRITICAL(&s_mux);
}

bool tm_speed_queued(void)
{
    bool r = false;
    taskENTER_CRITICAL(&s_mux);
    for (int i = 0; i < s_qn; i++)
        if (s_q[i].buf[0] == FTMS_OP_SET_SPEED) r = true;
    taskEXIT_CRITICAL(&s_mux);
    return r;
}

// Arrêt ou pause pas encore confirmé par le tapis (stopcheck_t, sous s_mux).
static stopcheck_t s_stop;

static bool q_has_stop(void)   // sous s_mux
{
    for (int i = 0; i < s_qn; i++)
        if (s_q[i].buf[0] == FTMS_OP_STOP_PAUSE) return true;
    return false;
}

static void stop_ask(uint8_t kind)
{
    uint32_t now = app_now_ms();
    taskENTER_CRITICAL(&s_mux);
    sc_ask(&s_stop, kind, now);
    taskEXIT_CRITICAL(&s_mux);
}

void tm_stop_settled(bool console)
{
    uint32_t now = app_now_ms();
    taskENTER_CRITICAL(&s_mux);
    if (!q_has_stop()) {
        sc_done(&s_stop);   // un arrêt encore dans la file n'a pas pu être confirmé
    } else if (console ? sc_console(&s_stop, now) : !s_stop.on) {
        // Arrêt abandonné, ou renvoi qui attend le contrôle du tapis, encore dans la file : la console ou la clé a
        // pris le relais, il ne doit plus partir.
        int n = 0;
        for (int i = 0; i < s_qn; i++)
            if (s_q[i].buf[0] != FTMS_OP_STOP_PAUSE) s_q[n++] = s_q[i];
        s_qn = n;
    }
    taskEXIT_CRITICAL(&s_mux);
}

void tm_cmd_request_control(void)
{
    uint8_t b[3];
    q_push(b, ftms_cmd_request_control(b), false);
}
void tm_cmd_start(void)
{
    uint8_t b[3];
    taskENTER_CRITICAL(&s_mux);
    sc_done(&s_stop);   // départ demandé : plus d'arrêt à renvoyer
    taskEXIT_CRITICAL(&s_mux);
    q_push(b, ftms_cmd_start(b), false);
}
void tm_cmd_pause(void)
{
    uint8_t b[3];
    q_push(b, ftms_cmd_stop_pause(b, FTMS_PAUSE), false);
    stop_ask(FTMS_PAUSE);
}
void tm_cmd_speed(uint16_t cs)
{
    uint8_t b[3];
    q_push(b, ftms_cmd_set_speed(b, cs), false);
}
void tm_cmd_incline(int16_t dp)
{
    uint8_t b[3];
    q_push(b, ftms_cmd_set_incline(b, dp), false);
}
void tm_stop_now(void)
{
    uint8_t b[3];
    q_clear();
    q_push(b, ftms_cmd_stop_pause(b, FTMS_STOP), true);
    stop_ask(FTMS_STOP);
}

bool tm_busy(void) { return s_busy || s_qn > 0; }

void tm_force_disconnect(void) { s_disconnect_req = true; }

static int cp_write_cb(uint16_t conn, const struct ble_gatt_error *err, struct ble_gatt_attr *attr, void *arg)
{
    if (err->status != 0) {
        app_event("Tapis : ecriture Control Point refusee (%d)", err->status);
        s_busy = false;
    }
    return 0;
}

void tm_pump(uint32_t now)
{
    if (s_disconnect_req) {
        s_disconnect_req = false;
        if (T.connected) {
            app_event("TEST : coupure de la liaison avec le tapis");
            ble_gap_terminate(T.conn, BLE_ERR_REM_USER_CONN_TERM);
        }
    }
    if (T.connected && (s_rssi_due || now - s_rssi_ms >= RSSI_PERIOD_MS)) {
        s_rssi_due = false;
        s_rssi_ms = now;
        int8_t r;
        if (ble_gap_conn_rssi(T.conn, &r) == 0 && r < 0) {   // 127 = indisponible
            s_rssi_last = r;
            app_lock();
            g_app.tm_rssi = r;
            if (g_app.tm_rssi_min == 0 || r < g_app.tm_rssi_min) g_app.tm_rssi_min = r;
            app_unlock();
        }
    }
    if (!T.ready) return;
    if (s_busy && (now - s_busy_since) > CMD_TIMEOUT_MS) {
        app_event("Tapis : pas de reponse a la commande 0x%02x", s_busy_op);
        s_busy = false;
    }
    if (s_busy) return;

    // Arrêt ou pause sans réponse (écriture perdue, coupure) : renvoyé, en tête de file.
    taskENTER_CRITICAL(&s_mux);
    sc_action_t sa = sc_check(&s_stop, q_has_stop(), now);
    uint8_t kind = s_stop.kind;
    if (sa == SC_RESEND) {   // sous le même verrou : un départ à la console ne peut pas s'intercaler
        uint8_t b[3];
        q_push_locked(b, ftms_cmd_stop_pause(b, kind), true);
    }
    taskEXIT_CRITICAL(&s_mux);
    if (sa == SC_RESEND) {
        app_event("Tapis : %s sans reponse, renvoi", kind == FTMS_STOP ? "arret" : "pause");
    } else if (sa == SC_FAIL) {
        app_event("Tapis : arret NON CONFIRME, utilisez la console ou la cle");
    }

    tmcmd_t c;
    taskENTER_CRITICAL(&s_mux);
    if (s_qn == 0) {
        taskEXIT_CRITICAL(&s_mux);
        return;
    }
    if (!T.have_control && s_q[0].buf[0] != FTMS_OP_REQUEST_CONTROL) {
        c.len = (uint8_t)ftms_cmd_request_control(c.buf);   // le contrôle d'abord
    } else {
        c = s_q[0];
        memmove(&s_q[0], &s_q[1], sizeof(tmcmd_t) * (size_t)(s_qn - 1));
        s_qn--;
    }
    taskEXIT_CRITICAL(&s_mux);

    uint16_t h_cp = 0;
    for (int i = 0; i < T.nchr; i++)
        if (T.chrs[i].uuid == FTMS_UUID_CONTROL_POINT) h_cp = T.chrs[i].val;
    if (!h_cp) return;

    // L'écho éventuel du tapis doit être reconnu dès l'envoi.
    app_lock();
    if (g_app.safety.suspended && (c.buf[0] == FTMS_OP_START || c.buf[0] == FTMS_OP_SET_SPEED)) {
        // Geste à la console, STOP ou coupure pendant que la commande attendait dans la file.
        app_unlock();
        s_next_is_retry = false;
        app_event("Tapis : commande 0x%02x en attente annulee (commande suspendue)", c.buf[0]);
        return;
    }
    if (c.buf[0] == FTMS_OP_SET_SPEED) {
        uint16_t cs = (uint16_t)(c.buf[1] | (c.buf[2] << 8));
        // La limite a pu être abaissée (réglage, profil d'une autre montre) pendant l'attente dans la file.
        uint16_t max = safety_clamp_speed(&g_app.safety, cs);
        if (max && max < cs) {
            cs = max;
            if (g_app.mode == MODE_WATCH) wf_set_capped(&g_app.wf, cs);
            else if (g_app.mode == MODE_WORKOUT) runner_set_capped(&g_app.runner, cs);
        }
        // Autre montre : une hausse demandée par la précédente ne part plus ; la suivante sera annoncée.
        uint16_t ref = g_app.cmdcheck.on ? g_app.cmdcheck.cs : g_app.tm_speed_cs;
        if (g_app.mode == MODE_WATCH && g_app.wf.state == WF_RUNNING) {
            uint16_t ok = wf_check_hr(&g_app.wf, cs, now);
            if (g_app.watch_switched)
                ok = wf_check_switch(&g_app.wf, ok, ref, safety_clamp_speed(&g_app.safety, 1));
            if (ok < cs) {   // la vitesse du moment est renvoyée à la place, le suivi repart d'elle
                cs = ok;
                wf_set_sent(&g_app.wf, cs);
                app_event("Tapis : hausse annulee avant l'envoi (%s)", g_app.watch_switched ? "autre montre" : "plus de FC");
            }
        }
        ftms_cmd_set_speed(c.buf, cs);
        safety_note_sent_speed(&g_app.safety, cs, now);
        g_app.last_cmd_cs = cs;
        cc_on_sent_speed(&g_app.cmdcheck, cs, now);
    } else if (c.buf[0] == FTMS_OP_SET_INCLINE) {
        crs_note_sent(&g_app.course, (int16_t)(c.buf[1] | (c.buf[2] << 8)), now);
    } else if (c.buf[0] == FTMS_OP_START) {
        safety_note_sent_start(&g_app.safety, now);
    } else if (c.buf[0] == FTMS_OP_STOP_PAUSE) {
        safety_note_sent_stop(&g_app.safety, now);
        cc_cancel(&g_app.cmdcheck);
        taskENTER_CRITICAL(&s_mux);
        sc_on_sent(&s_stop, now);
        taskEXIT_CRITICAL(&s_mux);
    }
    app_unlock();

    s_inflight = c;
    s_inflight_gen = s_q_gen;
    s_inflight_is_retry = s_next_is_retry && c.buf[0] != FTMS_OP_REQUEST_CONTROL;
    if (c.buf[0] != FTMS_OP_REQUEST_CONTROL) s_next_is_retry = false;
    s_busy = true;
    s_busy_since = now;
    s_busy_op = c.buf[0];
    int rc = ble_gattc_write_flat(T.conn, h_cp, c.buf, c.len, cp_write_cb, NULL);
    if (rc != 0) {
        app_event("Tapis : envoi commande 0x%02x impossible (%d)", c.buf[0], rc);
        s_busy = false;
    } else if (c.buf[0] == FTMS_OP_SET_INCLINE) {
        int16_t dp = (int16_t)(c.buf[1] | (c.buf[2] << 8));
        app_event("-> inclinaison %s%d.%d %%", dp < 0 ? "-" : "", abs(dp) / 10, abs(dp) % 10);
    } else if (c.buf[0] == FTMS_OP_SET_SPEED) {
        app_event("-> consigne %u.%02u km/h", (c.buf[1] | (c.buf[2] << 8)) / 100, (c.buf[1] | (c.buf[2] << 8)) % 100);
    } else {
        app_event("-> commande 0x%02x%s", c.buf[0],
                  c.buf[0] == FTMS_OP_STOP_PAUSE ? (c.buf[1] == 1 ? " (stop)" : " (pause)") : "");
    }
}

// ---------- découverte et abonnement ----------

static int gap_cb(struct ble_gap_event *ev, void *arg);
static void setup_next(void);
static int dis_read_cb(uint16_t conn, const struct ble_gatt_error *err, struct ble_gatt_attr *attr, void *arg);

static uint16_t chr_val(uint16_t uuid)
{
    for (int i = 0; i < T.nchr; i++)
        if (T.chrs[i].uuid == uuid) return T.chrs[i].val;
    return 0;
}

static int chr_index(uint16_t uuid)
{
    for (int i = 0; i < T.nchr; i++)
        if (T.chrs[i].uuid == uuid) return i;
    return -1;
}

// Fin d'une caractéristique : juste avant la déclaration de la suivante (toutes comptées).
static uint16_t chr_end(int i)
{
    uint16_t end = T.svc_end;
    for (int k = 0; k < T.nchr; k++)
        if (T.chrs[k].def > T.chrs[i].def && T.chrs[k].def - 1 < end) end = T.chrs[k].def - 1;
    return end;
}

static void hexdump(const char *what, const uint8_t *b, int n)
{
    char s[3 * 40 + 1];
    int k = 0;
    for (int i = 0; i < n && i < 40; i++) k += snprintf(s + k, sizeof s - (size_t)k, "%02x ", b[i]);
    s[k] = 0;
    ESP_LOGI(TAG, "%s : %s", what, s);
}

static int read_cb(uint16_t conn, const struct ble_gatt_error *err, struct ble_gatt_attr *attr, void *arg)
{
    uint16_t uuid = (uint16_t)(uintptr_t)arg;
    if (err->status == 0 && attr) {
        uint8_t b[16];
        uint16_t n = OS_MBUF_PKTLEN(attr->om);
        if (n > sizeof b) n = sizeof b;
        os_mbuf_copydata(attr->om, 0, n, b);
        if (uuid == FTMS_UUID_SPEED_RANGE) {
            ftms_speed_range_t r;
            if (ftms_decode_speed_range(b, n, &r)) {
                app_event("PLAGE DE VITESSE %u.%02u a %u.%02u km/h, pas %u.%02u", r.min_cs / 100, r.min_cs % 100,
                          r.max_cs / 100, r.max_cs % 100, r.step_cs / 100, r.step_cs % 100);
                control_on_range(&r);
            } else {
                hexdump("plage de vitesse illisible", b, n);
            }
        } else if (uuid == FTMS_UUID_FEATURE) {
            ftms_feature_t f;
            if (ftms_decode_feature(b, n, &f)) {
                ESP_LOGI(TAG, "fonctions machine 0x%08lx, cibles 0x%08lx", (unsigned long)f.machine,
                         (unsigned long)f.target);
                control_on_features(&f);
            }
        } else if (uuid == FTMS_UUID_INCLINE_RANGE) {
            ftms_incline_range_t r;
            if (ftms_decode_incline_range(b, n, &r)) {
                app_event("PLAGE D'INCLINAISON %d a %d (0,1 %%), pas %u", r.min_dp, r.max_dp, r.step_dp);
                control_on_incline_range(&r);
            } else {
                hexdump("plage d'inclinaison illisible", b, n);
            }
        }
    } else {
        ESP_LOGW(TAG, "lecture 0x%04x impossible : %d", uuid, err->status);
    }
    setup_next();   // une lecture n'appelle ce rappel qu'une fois
    return 0;
}

static int cccd_write_cb(uint16_t conn, const struct ble_gatt_error *err, struct ble_gatt_attr *attr, void *arg)
{
    if (err->status != 0) ESP_LOGW(TAG, "abonnement refuse : %d", err->status);
    setup_next();
    return 0;
}

static int dsc_cb(uint16_t conn, const struct ble_gatt_error *err, uint16_t chr_val_handle,
                  const struct ble_gatt_dsc *dsc, void *arg)
{
    if (!T.connected) return 0;
    if (err->status == 0 && dsc) {
        if (ble_uuid_u16(&dsc->uuid.u) == 0x2902 && !T.cccd) T.cccd = dsc->handle;
        return 0;
    }
    // fin de la découverte
    if (T.cccd) {
        uint8_t v[2] = {(uint8_t)(uintptr_t)arg, 0};
        if (ble_gattc_write_flat(T.conn, T.cccd, v, 2, cccd_write_cb, NULL) == 0) return 0;
    } else {
        ESP_LOGW(TAG, "pas de CCCD pour la caracteristique %d", T.sub_idx);
    }
    setup_next();
    return 0;
}

static bool subscribe(uint16_t uuid, uint8_t mode /* 1 notify, 2 indicate */)
{
    int i = chr_index(uuid);
    if (i < 0) return false;
    T.sub_idx = i;
    T.cccd = 0;
    // NimBLE attend le handle de la valeur et commence lui-même à +1.
    return ble_gattc_disc_all_dscs(T.conn, T.chrs[i].val, chr_end(i), dsc_cb, (void *)(uintptr_t)mode) == 0;
}

// ---------- Device Information 0x180A (essai du matériel) ----------

#define DIS_UUID 0x180A
static const uint16_t DIS_CHRS[DIS_N] = {0x2A29, 0x2A24, 0x2A26, 0x2A27, 0x2A25};   // ordre de DIS_*
static struct {
    uint16_t start, end;
    uint16_t h[DIS_N];
    int idx;
} D;

static void dis_next(void)
{
    if (!T.connected) return;   // liaison tombée pendant la lecture : la reconnexion recommence tout
    while (D.idx < DIS_N) {
        int i = D.idx++;
        if (D.h[i] && ble_gattc_read(T.conn, D.h[i], dis_read_cb, (void *)(uintptr_t)i) == 0) return;
    }
    control_on_dis(-1, NULL);
    setup_next();
}

static int dis_read_cb(uint16_t conn, const struct ble_gatt_error *err, struct ble_gatt_attr *attr, void *arg)
{
    int i = (int)(uintptr_t)arg;
    if (err->status == 0 && attr) {
        char s[49];
        uint16_t n = OS_MBUF_PKTLEN(attr->om);
        if (n > sizeof s - 1) n = sizeof s - 1;
        os_mbuf_copydata(attr->om, 0, n, s);
        s[n] = 0;
        control_on_dis(i, s);
    }
    dis_next();
    return 0;
}

static int dis_chr_cb(uint16_t conn, const struct ble_gatt_error *err, const struct ble_gatt_chr *chr, void *arg)
{
    if (err->status == 0 && chr) {
        if (chr->uuid.u.type == BLE_UUID_TYPE_16)
            for (int i = 0; i < DIS_N; i++)
                if (ble_uuid_u16(&chr->uuid.u) == DIS_CHRS[i]) D.h[i] = chr->val_handle;
        return 0;
    }
    D.idx = 0;
    dis_next();
    return 0;
}

static int dis_svc_cb(uint16_t conn, const struct ble_gatt_error *err, const struct ble_gatt_svc *svc, void *arg)
{
    if (err->status == 0 && svc) {
        D.start = svc->start_handle;
        D.end = svc->end_handle;
        return 0;
    }
    if (!T.connected) return 0;
    if (!D.start ||ble_gattc_disc_all_chrs(T.conn, D.start, D.end, dis_chr_cb, NULL) != 0) {
        ESP_LOGI(TAG, "pas de service Device Information");
        control_on_dis(-1, NULL);
        setup_next();
    }
    return 0;
}

static bool dis_start(void)
{
    memset(&D, 0, sizeof D);
    return ble_gattc_disc_svc_by_uuid(T.conn, BLE_UUID16_DECLARE(DIS_UUID), dis_svc_cb, NULL) == 0;
}

static void setup_next(void)
{
    // Liaison tombée pendant la mise en route : les procédures en cours se terminent en erreur et
    // rappellent cette fonction. Ne pas continuer (sinon « prêt » sans tapis, reporté à la
    // connexion suivante) : la reconnexion recommence tout.
    if (!T.connected) return;
    for (;;) {
        int step = T.setup_step++;
        switch (step) {
        case 0:
            if (chr_val(FTMS_UUID_FEATURE) &&
                ble_gattc_read(T.conn, chr_val(FTMS_UUID_FEATURE), read_cb, (void *)(uintptr_t)FTMS_UUID_FEATURE) == 0)
                return;
            break;
        case 1:
            if (chr_val(FTMS_UUID_SPEED_RANGE) &&
                ble_gattc_read(T.conn, chr_val(FTMS_UUID_SPEED_RANGE), read_cb, (void *)(uintptr_t)FTMS_UUID_SPEED_RANGE) == 0)
                return;
            ESP_LOGW(TAG, "plage de vitesse non lue");
            break;
        case 2:
            if (chr_val(FTMS_UUID_INCLINE_RANGE) &&
                ble_gattc_read(T.conn, chr_val(FTMS_UUID_INCLINE_RANGE), read_cb, (void *)(uintptr_t)FTMS_UUID_INCLINE_RANGE) == 0)
                return;
            app_event("Tapis : pas de plage d'inclinaison annoncee");
            break;
        case 3:
            if (subscribe(FTMS_UUID_TREADMILL_DATA, 1)) return;
            ESP_LOGW(TAG, "pas de Treadmill Data");
            break;
        case 4:
            if (subscribe(FTMS_UUID_STATUS, 1)) return;
            break;
        case 5:
            if (subscribe(FTMS_UUID_CONTROL_POINT, 2)) return;
            ESP_LOGW(TAG, "pas de Control Point : commande impossible");
            break;
        case 6:
            // Device Information (fabricant, modèle, firmware…) avant « prêt » : aucune commande
            // au Control Point ne peut se croiser avec ces lectures.
            if (dis_start()) return;
            control_on_dis(-1, NULL);
            break;
        case 7:
            q_clear();   // commandes demandées pendant la coupure : périmées (un arrêt récent est renvoyé)
            taskENTER_CRITICAL(&s_mux);
            sc_hurry(&s_stop, app_now_ms());
            taskEXIT_CRITICAL(&s_mux);
            T.ready = true;
            app_event("Tapis pret (abonnements faits)");
            control_on_tm_ready();
            return;
        default:
            return;
        }
    }
}

static int chr_cb(uint16_t conn, const struct ble_gatt_error *err, const struct ble_gatt_chr *chr, void *arg)
{
    if (!T.connected) return 0;
    if (err->status == 0 && chr) {
        if (T.nchr < MAX_CHRS) {
            chr_t *c = &T.chrs[T.nchr++];
            c->def = chr->def_handle;
            c->val = chr->val_handle;
            c->props = chr->properties;
            c->uuid = chr->uuid.u.type == BLE_UUID_TYPE_16 ? ble_uuid_u16(&chr->uuid.u) : 0;
        }
        return 0;
    }
    ESP_LOGI(TAG, "%d caracteristiques FTMS", T.nchr);
    T.setup_step = 0;
    setup_next();
    return 0;
}

// Découverte refusée tout de suite : on coupe et on recommence, sinon le tapis resterait connecté sans servir.
static void disc_started(int rc)
{
    if (rc == 0) return;
    ESP_LOGW(TAG, "decouverte impossible (%d), deconnexion", rc);
    ble_gap_terminate(T.conn, BLE_ERR_REM_USER_CONN_TERM);
}

static int svc_cb(uint16_t conn, const struct ble_gatt_error *err, const struct ble_gatt_svc *svc, void *arg)
{
    if (!T.connected) return 0;
    if (err->status == 0 && svc) {
        T.svc_start = svc->start_handle;
        T.svc_end = svc->end_handle;
        return 0;
    }
    if (!T.svc_start) {
        ESP_LOGW(TAG, "service FTMS introuvable, deconnexion");
        ble_gap_terminate(T.conn, BLE_ERR_REM_USER_CONN_TERM);
        return 0;
    }
    disc_started(ble_gattc_disc_all_chrs(T.conn, T.svc_start, T.svc_end, chr_cb, NULL));
    return 0;
}

// ---------- données reçues ----------

static void on_rx(uint16_t handle, const uint8_t *b, int n)
{
    if (handle == chr_val(FTMS_UUID_TREADMILL_DATA)) {
        ftms_treadmill_data_t d;
        if (T.dumps < 5) {
            T.dumps++;
            hexdump("treadmill data", b, n);
        }
        if (ftms_decode_treadmill_data(b, (size_t)n, &d)) {
            control_on_tm_data(&d);
        } else {
            hexdump("treadmill data REJETE", b, n);
            app_lock();
            g_app.tm_rejected++;
            app_unlock();
        }
    } else if (handle == chr_val(FTMS_UUID_STATUS)) {
        ftms_status_t s;
        if (ftms_decode_status(b, (size_t)n, &s)) control_on_tm_status(&s);
        else hexdump("status illisible", b, n);
    } else if (handle == chr_val(FTMS_UUID_CONTROL_POINT)) {
        ftms_cp_response_t r;
        if (ftms_decode_cp_response(b, (size_t)n, &r)) {
            control_on_cp_response(r.request_op, r.result);   // essai du matériel : code et délai
            if (r.request_op == FTMS_OP_REQUEST_CONTROL) T.have_control = r.result == FTMS_RES_SUCCESS;
            if (r.result == FTMS_RES_NOT_PERMITTED) T.have_control = false;
            if (r.request_op == FTMS_OP_STOP_PAUSE && (r.result == FTMS_RES_SUCCESS || r.result == FTMS_RES_NOT_SUPPORTED ||
                                                          r.result == FTMS_RES_INVALID_PARAM || g_app.tm_speed_cs == 0))
                tm_stop_settled(false);   // répondu (un refus définitif ne changera pas)
            if (r.result != FTMS_RES_SUCCESS)
                app_event("Tapis : commande 0x%02x refusee (code %u)", r.request_op, r.result);
            if (r.request_op == FTMS_OP_SET_INCLINE &&
                (r.result == FTMS_RES_NOT_SUPPORTED || r.result == FTMS_RES_INVALID_PARAM)) {
                app_lock();
                g_app.incline_ok = false;   // le tapis ne sait pas faire : on n'insiste pas
                app_unlock();
                app_event("Tapis : inclinaison refusee, suivi du parcours sans inclinaison");
            }
            // Seuls départ et stop/pause : une consigne refusée est déjà renvoyée par cmdcheck.
            if (r.result == FTMS_RES_NOT_PERMITTED &&
                (r.request_op == FTMS_OP_START || r.request_op == FTMS_OP_STOP_PAUSE) &&
                r.request_op == s_inflight.buf[0] && !s_inflight_is_retry && s_inflight_gen == s_q_gen) {
                app_lock();
                bool susp = g_app.safety.suspended;
                app_unlock();
                // Un STOP se renvoie toujours ; un départ ou une consigne seulement hors suspension.
                if (r.request_op == FTMS_OP_STOP_PAUSE || !susp) {
                    app_event("Tapis : controle redemande, la commande 0x%02x sera renvoyee", r.request_op);
                    q_push(s_inflight.buf, s_inflight.len, true);
                    s_next_is_retry = true;
                }
            }
            else
                app_event("Tapis : commande 0x%02x OK", r.request_op);
            s_busy = false;
        }
    }
}

// ---------- recherche et connexion ----------

static void reset_link(void)
{
    memset(&T, 0, sizeof T);
    q_clear();
    s_busy = false;
}

static int scan_cb(struct ble_gap_event *ev, void *arg)
{
    switch (ev->type) {
    case BLE_GAP_EVENT_DISC: {
        struct ble_hs_adv_fields f;
        if (ble_hs_adv_parse_fields(&f, ev->disc.data, ev->disc.length_data) != 0) return 0;
        bool ftms = false;
        for (int i = 0; i < f.num_uuids16; i++)
            if (ble_uuid_u16(&f.uuids16[i].u) == FTMS_UUID_SERVICE) ftms = true;
        if (!ftms || T.connecting || T.connected || ble_quiet()) return 0;
        ESP_LOGI(TAG, "tapis FTMS trouve (%02x:%02x:%02x:%02x:%02x:%02x, %d dBm), connexion", ev->disc.addr.val[5],
                 ev->disc.addr.val[4], ev->disc.addr.val[3], ev->disc.addr.val[2], ev->disc.addr.val[1],
                 ev->disc.addr.val[0], ev->disc.rssi);
        s_rssi_last = ev->disc.rssi;   // seule mesure si la connexion échoue
        ble_gap_disc_cancel();
        T.scanning = false;
        T.connecting = true;
        // Paramètres explicites : avec le Wi-Fi sur la même radio, les valeurs par défaut
        // (perte de liaison à 2,56 s) faisaient tomber la liaison en boucle.
        struct ble_gap_conn_params cp = {
            .scan_itvl = 160,                 // 100 ms
            .scan_window = 80,                // 50 ms
            .itvl_min = 40,                   // 50 ms
            .itvl_max = 64,                   // 80 ms
            .latency = 0,
            .supervision_timeout = 600,       // 6 s
            .min_ce_len = 0,
            .max_ce_len = 0,
        };
        int rc = ble_gap_connect(g_own_addr_type, &ev->disc.addr, 10000, &cp, gap_cb, NULL);
        if (rc != 0) {
            ESP_LOGW(TAG, "connexion impossible : %d", rc);
            T.connecting = false;
            tm_scan_start();
        }
        return 0;
    }
    case BLE_GAP_EVENT_DISC_COMPLETE:
        T.scanning = false;
        if (!T.connecting && !T.connected) tm_scan_start();
        return 0;
    default:
        return 0;
    }
}

void tm_quiet(void)
{
    if (T.scanning) {
        ble_gap_disc_cancel();
        T.scanning = false;
    }
    if (T.connecting) ble_gap_conn_cancel();
    if (T.connected) ble_gap_terminate(T.conn, BLE_ERR_REM_USER_CONN_TERM);
}

void tm_scan_start(void)
{
    if (ble_quiet()) return;   // mise à jour en cours
    if (T.scanning || T.connecting || T.connected) return;
    // 30 % du temps : un scan continu empêche le Wi-Fi de finir ses connexions.
    struct ble_gap_disc_params p = {0};
    p.itvl = 160;     // 100 ms
    p.window = 48;    // 30 ms
    p.filter_duplicates = 1;
    p.passive = 0;
    int rc = ble_gap_disc(g_own_addr_type, BLE_HS_FOREVER, &p, scan_cb, NULL);
    if (rc == 0) {
        T.scanning = true;
        ESP_LOGI(TAG, "recherche d'un tapis FTMS");
    } else if (rc != BLE_HS_EALREADY) {
        ESP_LOGW(TAG, "scan impossible : %d", rc);
    }
}

static int gap_cb(struct ble_gap_event *ev, void *arg)
{
    switch (ev->type) {
    case BLE_GAP_EVENT_CONNECT:
        T.connecting = false;
        if (ev->connect.status != 0) {
            ESP_LOGW(TAG, "echec de connexion : %d", ev->connect.status);
            tm_scan_start();
            return 0;
        }
        T.connected = true;
        T.conn = ev->connect.conn_handle;
        if (ble_quiet()) {   // connexion finie pendant que la mise à jour commençait
            ble_gap_terminate(T.conn, BLE_ERR_REM_USER_CONN_TERM);
            return 0;
        }
        T.have_control = false;
        s_rssi_due = true;   // première mesure au prochain passage de tm_pump
        app_event("Tapis connecte (signal %d dBm a la decouverte)", s_rssi_last);
        control_on_tm_link(true);
        {
            struct ble_gap_conn_desc d;   // adresse : seulement pour l'identifiant salé (jamais publiée)
            if (ble_gap_conn_find(T.conn, &d) == 0) control_on_tm_addr(d.peer_id_addr.val);
        }
        disc_started(ble_gattc_disc_svc_by_uuid(T.conn, BLE_UUID16_DECLARE(FTMS_UUID_SERVICE), svc_cb, NULL));
        return 0;
    case BLE_GAP_EVENT_DISCONNECT:
        app_event("Tapis deconnecte (raison %d, dernier signal %d dBm)", ev->disconnect.reason, s_rssi_last);
        reset_link();
        control_on_tm_link(false);
        tm_scan_start();
        return 0;
    case BLE_GAP_EVENT_NOTIFY_RX: {
        uint8_t b[64];
        int n = OS_MBUF_PKTLEN(ev->notify_rx.om);
        if (n > (int)sizeof b) n = sizeof b;
        os_mbuf_copydata(ev->notify_rx.om, 0, n, b);
        on_rx(ev->notify_rx.attr_handle, b, n);
        return 0;
    }
    default:
        return 0;
    }
}
