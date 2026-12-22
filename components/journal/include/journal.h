// Journal des séances (relais) : événements et points (vitesse, consigne, FC) gardés en flash, dans un anneau de
// secteurs de 4 Ko. Les plus anciens sont effacés quand la place manque (taille fixe, pas un nombre de séances).
// Composant pur : la flash est donnée par trois fonctions (testé sur PC avec une flash en mémoire).
//
// Secteur : en-tête de 17 octets ("TLJ2", n° de secteur u32, n° de séance u32, temps de la séance au début du
// secteur u32 en 0,1 s, octet de validation 0xA5), puis des enregistrements jusqu'au premier octet 0xFF, chacun suivi
// de son octet de validation 0xA5 :
//   0x01 SEG   len u8, heure u32 (s depuis 1970, 0 : inconnue), temps de marche du relais u32 (s), texte (len - 8)
//   0x02 EVT   dt u16, len u8, texte
//   0x03 PT    dt u16, vitesse u16, consigne u16 (0,01 km/h), FC u8
//   0x04 TIME  dt u16, heure u32 (heure connue à cet instant)
//   0x05 GAP   dt u32 (écart de plus de 6553,5 s)
//   0x06 HR    dt u8, FC u8 (point dont vitesse et consigne n'ont pas changé)
// dt : temps depuis l'enregistrement précédent de la séance, en 0,1 s. Une coupure de courant pendant une écriture ne
// perd que l'enregistrement en cours (le suivant repart dans un secteur neuf) : l'octet de validation, écrit à part
// après lui, doit valoir exactement 0xA5 (sinon écriture coupée ou octet à moitié programmé). Chaque secteur a un PT
// avant son premier HR.
#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define JR_SECTOR 4096
#define JR_HDR 17
#define JR_TEXT_MAX 120

typedef struct {
    bool (*read)(void *ctx, uint32_t off, void *buf, uint32_t n);
    bool (*write)(void *ctx, uint32_t off, const void *buf, uint32_t n);
    bool (*erase)(void *ctx, uint32_t off);   // un secteur
    void *ctx;
} jr_flash_t;

typedef enum { JR_SEG = 1, JR_EVT, JR_PT, JR_TIME, JR_GAP, JR_HR } jr_type_t;

typedef struct {
    jr_flash_t f;
    uint16_t nsec;
    bool ok;              // monté (flash lisible)
    uint16_t head;        // secteur en cours d'écriture
    uint32_t off;         // position d'écriture dans ce secteur
    uint32_t seq;         // n° du secteur en cours
    uint32_t seg;         // n° de la séance en cours
    uint32_t seg_t;       // temps de la séance au dernier enregistrement (0,1 s)
    uint32_t last_ms;     // horloge de l'appelant au dernier enregistrement
    bool seg_points;      // la séance en cours a des points
    uint16_t belt, cmd;   // dernier point écrit
    uint16_t ready;       // secteur suivant déjà effacé (n° + 1 ; 0 : aucun)
    bool sec_pt;          // le secteur en cours a déjà un point complet (PT)
} journal_t;

// Enregistrement relu, avec sa séance et son temps depuis le début de la séance (0,1 s).
typedef struct {
    jr_type_t type;
    uint32_t seg;
    uint32_t t;
    uint32_t epoch;       // SEG, TIME
    uint32_t uptime_s;    // SEG
    uint16_t belt, cmd;   // PT, HR (repris du point précédent)
    uint8_t hr;
    char text[JR_TEXT_MAX + 1];
} jr_rec_t;

// Lit la flash et retrouve la fin du journal ; false si elle est illisible (le journal ne fait alors plus rien).
bool jr_mount(journal_t *j, const jr_flash_t *f, uint16_t nsec);
// Ouvre le journal. clean false (pas de marque « journal de ce boîtier » : remise à zéro, marque illisible) : tout est
// effacé avant toute lecture ; si l'effacement échoue, rien n'est monté (false) et j reste prêt pour un nouvel essai
// de jr_erase_all.
bool jr_open(journal_t *j, const jr_flash_t *f, uint16_t nsec, bool clean);
// Nouvelle séance : démarrage du relais, ou départ d'une course (si la séance en cours a déjà des points).
void jr_segment(journal_t *j, uint32_t now_ms, uint32_t epoch, uint32_t uptime_s, const char *text, bool force);
void jr_event(journal_t *j, uint32_t now_ms, const char *text);
void jr_point(journal_t *j, uint32_t now_ms, uint16_t belt_cs, uint16_t cmd_cs, uint8_t hr);
void jr_time(journal_t *j, uint32_t now_ms, uint32_t epoch);
// Efface à l'avance le secteur suivant (moment calme : l'effacement bloque la puce ~50 ms).
void jr_prepare(journal_t *j);
// Efface tout (remise à zéro complète). Un secteur qui ne s'efface pas est mis à zéro ; false s'il reste lisible.
bool jr_erase_all(journal_t *j);
// Remise à zéro complète, dans l'ordre qui ne laisse jamais relire l'ancien journal : 1) retirer la marque « journal
// de ce boîtier » (jr_open) ; si c'est impossible, effacer d'abord toute la NVS (qui l'emporte) ; si ça l'est aussi,
// arrêt sans rien effacer ; 2) effacer le journal ; 3) effacer la NVS (si pas déjà fait). Chaque étape est essayée
// 3 fois. Une coupure à n'importe quel moment laisse soit la marque et tout le reste (rien effacé), soit plus de marque
// (journal effacé au démarrage avant toute lecture).
typedef enum {
    JR_RESET_OK,            // tout effacé : redémarrer
    JR_RESET_JOURNAL_KEPT,  // NVS effacée, journal pas effacé mais plus marqué : redémarrer (réeffacé au démarrage)
    JR_RESET_SETTINGS_KEPT, // NVS pas effacée : remise à zéro ratée, ne pas redémarrer, le dire
    JR_RESET_UNSAFE,        // ni marque retirée ni NVS effacée : rien effacé, ne pas redémarrer, le dire
} jr_reset_t;
typedef struct {
    bool (*unmark)(void *ctx);           // retire la marque (écrite et validée)
    bool (*erase_journal)(void *ctx);    // jr_erase_all, sous le verrou de l'appelant
    bool (*erase_settings)(void *ctx);   // efface toute la NVS
    void *ctx;
} jr_reset_ops_t;
jr_reset_t jr_factory(const jr_reset_ops_t *ops);
// Parcourt les enregistrements du plus ancien au plus récent ; cb rend false pour arrêter.
void jr_iter(const journal_t *j, bool (*cb)(const jr_rec_t *r, void *ctx), void *ctx);
// Octets occupés.
uint32_t jr_used(const journal_t *j);

#ifdef __cplusplus
}
#endif
