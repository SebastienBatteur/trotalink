// Wi-Fi : Wi-Fi de la maison (si configuré) et point d'accès « Trotalink » en secours.
//  - pas de Wi-Fi maison : point d'accès seul (http://192.168.4.1) ;
//  - Wi-Fi maison : la carte s'y connecte (http://trotalink.local ou son adresse IP) ; le point
//    d'accès s'éteint après 60 s connecté si personne ne l'utilise, et se rallume si le Wi-Fi
//    maison est perdu plus de 20 s.
#pragma once
#include <stdbool.h>
#include <stddef.h>

void net_start(void);
// ssid vide : oublie le Wi-Fi maison. Retourne NULL si OK, sinon le motif du refus.
const char *net_set_home(const char *ssid, const char *pass);
const char *net_set_ap_pass(const char *pass);
// Mêmes refus, sans rien changer.
const char *net_check_home(const char *ssid, const char *pass);
const char *net_check_ap_pass(const char *pass);
// État en JSON (sans mot de passe).
size_t net_status_json(char *out, size_t n);
// Liste des réseaux visibles en JSON (bloquant ~3 s).
size_t net_scan_json(char *out, size_t n);
bool net_home_connected(void);
// Mise à jour : ne garde que le réseau utile, plus aucune reconnexion ni changement (jusqu'au redémarrage).
void net_quiet(bool via_ap, bool internet);
// Mot de passe du point d'accès encore celui d'origine (public pour les versions publiées) :
// la page refuse alors les commandes, sauf STOP et le changement de ce mot de passe.
bool net_ap_default(void);
void net_reset_ap_pass(void);
// Configuration par Bluetooth (provision.c), Wi-Fi non démarré :
bool net_home_configured(void);
void net_ap_pass(char *out, size_t n);
void net_save_home(const char *ssid, const char *pass);
void net_home(char *ssid, size_t sn, char *pass, size_t pn);   // Wi-Fi maison configuré (sauvegarde)
