// Fabriqué par tools/langues.py : modifier docs/compat-data.js et traductions/de/site.json
// Compatibilité du matériel avec Trotalink — le fichier à modifier dans une pull request.
//
// Statuts : "ok" = confirmé : essayé AVEC TROTALINK, ça marche (seulement dans ce cas) ;
//           "ko" = infirmé : essayé et ça ne marche pas, ou impossible d'après une source écrite ;
//           "tbc" = à confirmer (pas encore essayé, même si une source le laisse penser) ;
//           "nt" = non testable (rien ne permet de le provoquer pendant un essai, ex. 0xFF).
// La page affiche aussi „Probable“: statut calculé (pas à saisir) pour le champ de données d'une
// montre du même niveau d'API Connect IQ qu'une montre où il est confirmé. Jamais pour le footpod.
// Pour un essai : mettez le statut, et dans "notes" ce que vous avez vu (version du firmware
// Trotalink, date). Le modèle de pull request „matériel“ rappelle quoi vérifier.
// La liste des montres et leurs API vient du SDK Connect IQ (docs/compat-montres.js, généré
// par tools/ciq_compat.py) : ne le modifiez pas, notez les essais et les sources ici.
//
// Ce qui ne vient pas d'un essai porte un niveau de source ("niveau") et ses adresses ("sources",
// https:// seulement) : "fabricant" (manuel, page d'aide), "testeur" (DC Rainmaker, the5krunner…),
// "QZ" (liste de compatibilité de qdomyos-zwift), "utilisateurs" (forums), "déduit" (même
// génération ou même plateforme, sans source directe : jamais présenté comme un fait).
// Sources : recherche du 2026-12-15.

// Comparatifs „tapis compatibles Zwift“ consultés le 2026-12-15 (sources de presse, non vérifiées).
var COMPARATIFS = ["https://zwift.run/zwift-compatible-treadmills", "https://homegear360.com/best-zwift-compatible-treadmills/",
  "https://www.myactivetribe.com/zwift-for-running/", "https://www.treadmill.run/what-treadmills-come-with-bluetooth/"];
var QZ = "https://github.com/cagnulein/qdomyos-zwift/wiki/Equipment-Compatibility";
var DCR_2015 = "https://www.dcrainmaker.com/2015/04/garmin-vivoactive-depth-review.html/comment-page-2";
var DCR_2018 = "https://www.dcrainmaker.com/2018/10/garmin-instinct-review.html";

window.TL_COMPAT = {

// ---------------------------------------------------------------- Tapis
// Tout ce que Trotalink utilise du protocole Bluetooth FTMS (Fitness Machine Service 1.0).
tapisFonctions: [
  { id: "svc",     groupe: "Erkennung", nom: "FTMS-Dienst 0x1826 gemeldet",
    detail: "Das Laufband wird über diesen Dienst gefunden (sein Name wird nicht benutzt). Nur eine Verbindung gleichzeitig: die Apps der Marke, Kinomap, Zwift… schließen." },
  { id: "feature", groupe: "Erkennung", nom: "Fitness Machine Feature 0x2ACC (Lesen)",
    detail: "Vom Laufband gemeldete Funktionen." },
  { id: "range",   groupe: "Erkennung", nom: "Supported Speed Range 0x2AD4 (Lesen)",
    detail: "Mindest- und Höchstgeschwindigkeit und Schrittweite. Das Geschwindigkeitslimit der Box überschreitet nie den gelesenen Höchstwert." },
  { id: "speed",   groupe: "Messwerte", nom: "Treadmill Data 0x2ACD: aktuelle Geschwindigkeit",
    detail: "Benachrichtigungen (das T900D sendet 4 pro Sekunde). Für den Laufsensor der Uhr und die Diagramme." },
  { id: "hr",      groupe: "Messwerte", nom: "Treadmill Data 0x2ACD: Herzfrequenz",
    detail: "Optional: Die HF kommt in erster Linie von der Uhr. 0 = keine Messung." },
  { id: "ctrl",    groupe: "Steuerung (Control Point 0x2AD9)", nom: "Request Control 0x00",
    detail: "Übernahme der Steuerung vor jedem Befehl; Antwort 0x80 erwartet (Indication)." },
  { id: "start",   groupe: "Steuerung (Control Point 0x2AD9)", nom: "Start / Resume 0x07",
    detail: "Startet das Band (beim T900D läuft es durch eine Geschwindigkeitsvorgabe allein nicht an)." },
  { id: "setspd",  groupe: "Steuerung (Control Point 0x2AD9)", nom: "Set Target Speed 0x02",
    detail: "Geschwindigkeitsvorgabe in 0,01 km/h." },
  { id: "stop",    groupe: "Steuerung (Control Point 0x2AD9)", nom: "Stopp 0x08 (Parameter 1)",
    detail: "STOP der Seite, BOOT-Taste, Ende der Einheit." },
  { id: "pause",   groupe: "Steuerung (Control Point 0x2AD9)", nom: "Pause 0x08 (Parameter 2)",
    detail: "Timer der Uhr gestoppt oder in Pause." },
  { id: "stUser",  groupe: "Ereignisse (Machine Status 0x2ADA)", nom: "0x02 Stopp oder Pause an der Konsole",
    detail: "Die Box setzt ihre Steuerung aus." },
  { id: "stKey",   groupe: "Ereignisse (Machine Status 0x2ADA)", nom: "0x03 Sicherheitsschlüssel abgezogen",
    detail: "Die Box setzt ihre Steuerung aus." },
  { id: "stStart", groupe: "Ereignisse (Machine Status 0x2ADA)", nom: "0x04 Start an der Konsole",
    detail: "Damit lässt sich eine ausgesetzte Einheit von der Konsole aus fortsetzen." },
  { id: "stSpeed", groupe: "Ereignisse (Machine Status 0x2ADA)", nom: "0x05 Geschwindigkeitsvorgabe",
    detail: "Tasten „+“ / „−“ der Konsole. Das T900D sendet auch unsere eigenen Vorgaben zurück: Die Box erkennt dieses Echo." },
  { id: "stLost",  groupe: "Ereignisse (Machine Status 0x2ADA)", nom: "0xFF Steuerung verloren",
    detail: "Die Box setzt ihre Steuerung aus und fordert die Steuerung erneut an." },
  { id: "incFeat",  groupe: "Steigung (optional: Funktion Strecke)", nom: "Fitness Machine Feature: Bit 3 Steigung, Ziel-Bit 1 Steigungsvorgabe",
    detail: "Ohne diese Bits wird die Strecke ohne Steigung verfolgt. Der Rest von Trotalink nutzt sie nicht." },
  { id: "incRange", groupe: "Steigung (optional: Funktion Strecke)", nom: "Supported Inclination Range 0x2AD5 (Lesen)",
    detail: "Kleinste und größte Steigung (sint16) und Schrittweite (uint16), in 0,1 %. Nicht vorhanden: mindestens 0 %." },
  { id: "setinc",   groupe: "Steigung (optional: Funktion Strecke)", nom: "Set Target Inclination 0x03",
    detail: "Steigungsvorgabe (sint16, 0,1 %) nach dem Profil der GPX-Datei. Vom Laufband abgelehnt: Strecke ohne Steigung." },
  { id: "stIncl",   groupe: "Steigung (optional: Funktion Strecke)", nom: "Machine Status 0x06 Steigungsvorgabe",
    detail: "Echo unserer Vorgaben erkannt (gleicher Wert, weniger als 3 s); ein anderer Wert = Eingriff an der Konsole, die Steigung wird ausgesetzt." },
  { id: "reco",    groupe: "Sonstiges", nom: "Wiederverbindung nach einer Unterbrechung",
    detail: "Bei der Wiederverbindung wird keine Vorgabe erneut gesendet." },
  { id: "usb",     groupe: "Sonstiges", nom: "Stromversorgung über den USB-Anschluss der Konsole",
    detail: "Genug Strom für beide Platinen, ohne Unterbrechung, solange das Laufband eingeschaltet ist." }
],

tapis: [
  { modele: "Domyos T900D", marque: "Decathlon",
    notes: "Referenz-Laufband. Gelesene Geschwindigkeit: 1 bis 18 km/h, Schrittweite 0,1. Gelesene Steigung: 0 bis 10 %, Schrittweite 0,5. Tests vom 2026-12-13 bis 2026-12-19. Schlüssel bei stehendem Band abgezogen: Das Laufband sendet nichts; bei laufendem Band kommt das Ereignis an.",
    statut: { svc: "ok", feature: "ok", range: "ok", speed: "ok", hr: "ok", ctrl: "ok", start: "ok",
              setspd: "ok", stop: "ok", pause: "ok", stUser: "ok", stKey: "ok", stStart: "ok",
              stSpeed: "ok", stLost: "nt", incFeat: "ok", incRange: "ok", setinc: "ok", stIncl: "ok",
              reco: "ok", usb: "ok" } }
  // Ajoutez votre tapis ici (copiez le bloc ci-dessus).
],

// Tapis jamais essayés avec Trotalink, classés par ce que les sources disent du PILOTAGE.
// Trotalink ne parle que le FTMS : il lui faut un tapis qui diffuse ses données FTMS ET accepte
// les consignes FTMS d'une app tierce (Control Point). „Compatible Zwift“ ne garantit que les
// données. Un tapis piloté par QZ (qdomyos-zwift) avec un protocole propre à la marque ne suffit pas.
// Un tapis essayé passe dans la liste „tapis“ ci-dessus.
// pilotage : "ftms"     = consignes FTMS acceptées d'après la source (candidats) ;
//            "inconnu"  = données FTMS, pilotage par une app tierce non documenté ;
//            "certifie" = pilotage réservé aux apps certifiées par la marque ;
//            "donnees"  = données seulement, pas de pilotage ;
//            "proprio"  = pilotage par un protocole propre à la marque (QZ) : non pris en charge ;
//            "aucun"    = pas de FTMS.
tapisAnnonces: [
  { marque: "NoblePro", modeles: "Elite / Connect (E8s, E8ix, E10i…)", pilotage: "ftms", niveau: "Hersteller",
    notes: "Der Hersteller beschreibt die FTMS-Steuerung durch eine App (nur eine steuernde App gleichzeitig; Runna steuert Geschwindigkeit und Steigung). Benutzer melden ungewollte Starts durch Zwift.",
    sources: ["https://www.noble-pro.com/third-party-apps/what-is-ftms/", "https://www.noble-pro.com/third-party-apps/runna-and-noblepro/",
              "https://forums.zwift.com/t/zwift-keeps-starting-my-treadmill-on-ios-noblepro-treadmill/343050"] },
  { marque: "Wahoo", modeles: "KICKR RUN", pilotage: "ftms", niveau: "Hersteller",
    notes: "Geschwindigkeit über die Wahoo-App und „andere Apps“; Steigung über Zwift seit September 2024. Zwift gibt die Kontrolle ab, sobald man die Bedienhebel berührt.",
    sources: ["https://support.wahoofitness.com/hc/en-us/articles/37692407781010-Use-a-KICKR-RUN", "https://zwiftinsider.com/incline-control"] },
  { marque: "Horizon Fitness", modeles: "7.0AT-03, 7.4AT-02, 7.8AT-02 (Studio Series 2020), Paragon X", pilotage: "ftms", niveau: "Hersteller (teilweise) und QZ",
    notes: "Die Revision ist wichtig (-02, -03): Prüfen Sie das Typenschild des Laufbands. Einige Modelle sprechen auch ein eigenes Protokoll (55-aa-Frames).",
    sources: ["https://help.horizonfitness.com/hc/en-us/articles/47019935062036",
              "https://support.horizonfitness.com/hc/en-us/articles/4403493733901-How-Do-I-connect-to-Zwift-or-Peloton-Using-Bluetooth-FTMS-or-a-Bluetooth-Heart-Rate-Strap", QZ] },

  { marque: "Domyos (Decathlon)", modeles: "Run100E, W900, Initial Run, RUN500, Compact Run100, Challenge Run", pilotage: "unbekannt", niveau: "Hersteller (Daten) und Presse",
    notes: "Decathlon dokumentiert die FTMS-Daten, nicht die Steuerung. Gleiche Familie wie das T900D: vorrangige Kandidaten für einen Test. Beim RUN500 soll Zwift die Steigung nicht steuern (Presse).",
    sources: ["https://github.com/Decathlon/domyos-developers", "https://marchons.com/tapis-de-marche/tapis-de-course-domyos-challenge-run/",
              "https://marchons.com/tapis-de-marche/tapis-de-course-domyos-run500/", "https://sportdinterieur.fr/tests-avis/domyos-run100/"] },
  { marque: "Sole", modeles: "Aktuelle Modelle (F65, F80…)", pilotage: "unbekannt", niveau: "Hersteller (Daten) und Benutzer",
    notes: "Der Hersteller gibt für seine aktuellen Modelle Bluetooth FTMS an. Beim F80 beschreiben Benutzer eine „gesperrte“ Firmware, die nur von QZ gesteuert wird.",
    sources: ["https://www.soletreadmills.com/blogs/news/3-best-treadmills-to-use-with-zwift-in-2026",
              "https://forums.zwift.com/t/sole-f80-treadmill-speed-incline-support/599737"] },
  { marque: "3G Cardio", modeles: "Elite Runner, Pro Runner X", pilotage: "unbekannt", niveau: "Hersteller (Marketing)",
    notes: "„FreeSync FTMS“; für die Steuerung der Geschwindigkeit verweist der Hersteller auf QZ.",
    sources: ["https://www.3gcardio.com/can-ftms-bluetooth-actually-control-your-treadmill-speed-app-limitations-how-qz-fitness-changes-everything"] },
  { marque: "Spirit Fitness", modeles: "XT385", pilotage: "unbekannt", niveau: "QZ",
    notes: "Die QZ-Liste gibt an, dass Geschwindigkeit und Steigung gesteuert werden, ohne zu sagen, ob über FTMS oder ein eigenes Protokoll.",
    sources: [QZ].concat(COMPARATIFS) },
  { marque: "Schwinn", modeles: "810, 815", pilotage: "unbekannt", niveau: "Presse",
    notes: "Als „Zwift-kompatibel“ genannt: Daten, Steuerung nicht dokumentiert.", sources: COMPARATIFS },
  { marque: "Xterra", modeles: "TRX2500", pilotage: "unbekannt", niveau: "Presse",
    notes: "Als „Zwift-kompatibel“ genannt: Daten, Steuerung nicht dokumentiert.", sources: COMPARATIFS },

  { marque: "Technogym", modeles: "Run, MyRun", pilotage: "certifie", niveau: "Tester und Benutzer",
    notes: "FTMS-Daten; Steuerung nur für von Technogym zertifizierte Apps (QZ auf iOS funktioniert laut Benutzern). Nur eine Verbindung, kein ANT+.",
    sources: ["https://dcrainmaker.com/2023/10/technogym-treadmill-review.html",
              "https://forums.garmin.com/sports-fitness/running-multisport/f/forerunner-955-series/399699/control-technogym-myrun-with-955"] },

  { marque: "Bowflex", modeles: "BXT216, T6, Treadmill 10", pilotage: "donnees", niveau: "QZ und Presse",
    notes: "Geschwindigkeit wird gesendet, keine Steuerung.", sources: [QZ].concat(COMPARATIFS) },
  { marque: "Life Fitness", modeles: "T5", pilotage: "donnees", niveau: "QZ", sources: [QZ] },
  { marque: "Octane", modeles: "ZR7, ZR8", pilotage: "donnees", niveau: "QZ", sources: [QZ] },
  { marque: "Nautilus", modeles: "T618", pilotage: "donnees", niveau: "QZ", sources: [QZ] },
  { marque: "ProForm", modeles: "Sport 7.0C", pilotage: "donnees", niveau: "QZ", sources: [QZ] },
  { marque: "Echelon", modeles: "Stride", pilotage: "donnees", niveau: "QZ",
    notes: "Markeneigenes Protokoll; in der QZ-Liste als nicht steuerbar markiert.", sources: [QZ] },
  { marque: "Assault Fitness", modeles: "Motorisierte Laufbänder mit Bluetooth-Konsole", pilotage: "donnees", niveau: "Drittanbieter-App (Runna)",
    notes: "Sie „empfangen keine Vorgaben“, laut der Hilfe von Runna.",
    sources: ["https://support.runna.com/en/articles/18489877-how-to-record-a-treadmill-workout"] },

  { marque: "Domyos (ältere)", modeles: "T540C, T900C, Intense Run, Incline Run", pilotage: "proprio", niveau: "QZ (Protokoll abgeleitet)",
    notes: "Von QZ gesteuert, wahrscheinlich mit dem alten Domyos-Protokoll (f0-Frames): Trotalink spricht es nicht.", sources: [QZ] },
  { marque: "Kingsmith / WalkingPad", modeles: "R1 Pro, R2, X21, K12", pilotage: "proprio", niveau: "QZ",
    notes: "Kingsmith-Protokoll.", sources: [QZ, "https://github.com/ph4r05/ph4-walkingpad"] },
  { marque: "Fitshow-Konsolen", modeles: "Sportstech F37, Muscle Squad P300…", pilotage: "proprio", niveau: "QZ und Benutzer",
    notes: "Fitshow-Protokoll, von vielen Marken benutzt.",
    sources: [QZ, "https://forums.zwift.com/t/sportstech-f37-fitshow-console-incline-never-returns-to-0-in-zwift-so-elevation-keeps-climbing/672288"] },
  { marque: "NordicTrack / ProForm (iFit)", modeles: "Elite 900, S25i, S30, T6.5S, X11i, 1750 (2022)…", pilotage: "proprio", niveau: "QZ",
    notes: "Ab Werk kein FTMS: QZ arbeitet über eine auf der Konsole installierte App. Einzig denkbarer Weg für Trotalink: NordicFTMS auf der Konsole (privilegierter Modus, Risiko für die Garantie), das das Laufband per FTMS anbietet. Nicht getestet.",
    sources: [QZ, "https://powertread-fit.pages.dev/support/nordictrack"] },

  { marque: "Horizon Fitness", modeles: "T303", pilotage: "aucun", niveau: "Hersteller",
    notes: "Kein FTMS.",
    sources: ["https://help.horizonfitness.com/hc/en-us/articles/47020136016276-How-Do-I-connect-to-Zwift-or-Peloton-Using-Bluetooth-FTMS-or-a-Bluetooth-Heart-Rate-Strap"] }
],

// ---------------------------------------------------------------- Montres Garmin
// Fonctions de la montre utilisées par Trotalink.
montreFonctions: [
  { id: "footpod", nom: "Bluetooth-Laufsensor",
    detail: "Running Speed and Cadence 0x1814: Kopplung von „Trotalink“ (Sensoren → Neu hinzufügen → Laufsensor), Pace, Distanz und Kadenz in der Aktivität Laufband. Eine Uhr, die Laufsensoren nur per ANT+ annimmt, wird die Box nie sehen (der ESP32-C3 hat keinen ANT+-Funk)." },
  { id: "hrbcast", nom: "Senden der HF",
    detail: "Heart Rate 0x180D, gelesen über die Verbindung des Laufsensors (Einstellungen der Aktivität → Herzfrequenz senden). Nötig für die Regelung nach HF." },
  { id: "api", nom: "Connect-IQ-API des Datenfelds",
    detail: "Im SDK geprüft: Datenfeld, Connect IQ 3.2 oder neuer, BluetoothLowEnergy, Activity.getCurrentWorkoutStep / getNextWorkoutStep, Cryptography (Uhrencode), UserProfile.getHeartRateZones." },
  { id: "field", nom: "Datenfeld „Etape tapis“ auf der Uhr",
    detail: "Das Datenfeld ist installiert, verbindet sich mit dem Relais und sendet die Schritte. Es muss für das Modell kompiliert sein (fertige Dateien in jeder Version für Connect IQ 5.2 oder neuer)." },
  { id: "follow", nom: "Das Laufband folgt dem Training",
    detail: "Start mit dem Timer, Pace- und HF-Ziele, Pause, Ende des Trainings." },
  { id: "autopause", nom: "Automatische Pause",
    detail: "Die Aktivität geht in Pause, wenn das Band anhält (der Laufsensor sendet 0)." }
],

// Essais réels, par identifiant Connect IQ (colonne „id“ de la liste).
// "api" n'est pas à remplir : il est calculé depuis le SDK.
montres: {
  epix2pro47mm: {
    notes: "Referenz-Uhr. Tests vom 2026-12-13 bis 2026-12-18: Laufsensor, HF, Datenfeld und vollständiges Folgen eines Trainings (Pace, HF, Pause am Timer). Automatische Pause: funktioniert außerhalb eines Trainings, wurde während eines strukturierten Trainings nicht ausgelöst.",
    statut: { footpod: "ok", hrbcast: "ok", field: "ok", follow: "ok", autopause: "tbc" } }
  // Ajoutez votre montre ici : identifiant: { notes: "...", statut: { footpod: "ok", ... } }
},

// Ce que disent les sources, par identifiant Connect IQ et par fonction, SANS essai Trotalink.
// statut "ko" seulement si une source écrite (fabricant ou testeur) dit que c'est impossible ;
// sinon "tbc" ou rien (la note s'affiche sans changer le statut). Un essai (liste „montres“) passe
// toujours avant.
infosMontres: (function () {
  var ANT = { statut: "ko", niveau: "Tester",
    notes: "Laufsensor nur per ANT+ (DC Rainmaker, 2015): Trotalink hat kein ANT+.", sources: [DCR_2015] };
  var ANT_DEDUIT = { statut: "tbc", niveau: "abgeleitet",
    notes: "Generation vor 2018, wahrscheinlich Laufsensor nur per ANT+: Bluetooth-Laufsensor unwahrscheinlich. Schlussfolgerung, ohne direkte Quelle.",
    sources: [DCR_2018] };
  var FENIX5 = { statut: "tbc", niveau: "abgeleitet",
    notes: "DC Rainmaker nennt den Bluetooth-Laufsensor nur für die fēnix 5 Plus: wahrscheinlich nur ANT+. Schlussfolgerung, ohne direkte Quelle.",
    sources: [DCR_2018] };
  var COUPURE = { niveau: "Benutzer",
    notes: "Ein Benutzer meldet, dass auf dieser Uhr jede Bluetooth-Verbindung von Connect IQ mit einem FTMS-Laufband nach 72–96 s abbricht: beim Datenfeld im Auge behalten.",
    sources: ["https://forums.garmin.com/developer/connect-iq/f/discussion/447513/fenix-8-pro-and-fenix-e-ble-link-to-ftms-treadmill-drops-at-96-s-every-time-connect-iq-treadmill-stops"] };
  var FR165 = "https://www8.garmin.com/manuals-apac/webhelp/forerunner165series/EN-SG/GUID-3FE02F8C-CD4E-4F31-8D01-A094DA444826-1551.html";
  return {
    fr165: { footpod: { statut: "ko", niveau: "Hersteller",
      notes: "Laut Garmin-Handbuch: Bluetooth-Sensoren nur bei der Version Music.", sources: [FR165] } },
    fr165m: { footpod: { niveau: "Hersteller",
      notes: "Das Garmin-Handbuch erlaubt Bluetooth-Sensoren bei der Version Music.", sources: [FR165] } },
    fr55: { footpod: { statut: "tbc", niveau: "Hersteller und Presse",
      notes: "Zweifelhaft: widersprüchliche Quellen (Handbuch mit dem Titel „ANT+“). Vor einer Aussage testen.",
      sources: ["https://static.garmin.com/pumac/forerunner55_OM_EN-SG.pdf",
                "https://www.pocket-lint.com/fr-fr/trackers-de-fitness/analyses/garmin/157696-avis-garmin-forerunner-55"] } },
    fr245: { footpod: { statut: "tbc", niveau: "Hersteller (teilweise)",
      notes: "Zweifelhaft bei der Version ohne Music (laut einem Forerunner-Handbuch gibt es Bluetooth-Sensoren nur bei den Music-Versionen). Noch zu testen.",
      sources: ["https://www8.garmin.com/manuals-apac/webhelp/forerunner245245music/EN-SG/GUID-D1ECBDFB-B70D-43DD-89ED-0A494A2989E5-7017.html"] } },
    vivoactive: { footpod: ANT }, fr920xt: { footpod: ANT },
    fr235: { footpod: ANT_DEDUIT }, fr645: { footpod: ANT_DEDUIT }, fr645m: { footpod: ANT_DEDUIT },
    fr735xt: { footpod: ANT_DEDUIT }, fr935: { footpod: ANT_DEDUIT },
    fenix3: { footpod: ANT_DEDUIT }, fenix3_hr: { footpod: ANT_DEDUIT }, vivoactive_hr: { footpod: ANT_DEDUIT },
    fenix5: { footpod: FENIX5 }, fenix5s: { footpod: FENIX5 }, fenix5x: { footpod: FENIX5 },
    fenix8pro47mm: { field: COUPURE }, fenixe: { field: COUPURE }
  };
})(),

// Bracelets et montres sans Connect IQ : pas dans le SDK, donc pas de champ de données.
autresGarmin: [
  { modele: "Forerunner 220 und andere Uhren von vor 2018 ohne Connect IQ", notes: "Laufsensor nur per ANT+ (DC Rainmaker, 2015): Trotalink hat kein ANT+.",
    sources: [DCR_2015],
    statut: { footpod: "ko", hrbcast: "tbc", api: "ko", field: "ko", follow: "ko", autopause: "ko" } },
  { modele: "Armbänder vívosmart, vívofit", notes: "Kein Connect IQ: Das Laufband kann keinem Training folgen.",
    statut: { footpod: "tbc", hrbcast: "tbc", api: "ko", field: "ko", follow: "ko", autopause: "tbc" } },
  { modele: "Uhren Lily, vívomove, Bounce", notes: "Kein Connect IQ oder kein Datenfeld.",
    statut: { footpod: "tbc", hrbcast: "tbc", api: "ko", field: "ko", follow: "ko", autopause: "tbc" } }
]
};
