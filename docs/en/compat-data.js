// Fabriqué par tools/langues.py : modifier docs/compat-data.js et traductions/en/site.json
// Compatibilité du matériel avec Trotalink — le fichier à modifier dans une pull request.
//
// Statuts : "ok" = confirmé : essayé AVEC TROTALINK, ça marche (seulement dans ce cas) ;
//           "ko" = infirmé : essayé et ça ne marche pas, ou impossible d'après une source écrite ;
//           "tbc" = à confirmer (pas encore essayé, même si une source le laisse penser) ;
//           "nt" = non testable (rien ne permet de le provoquer pendant un essai, ex. 0xFF).
// La page affiche aussi “Probable”: statut calculé (pas à saisir) pour le champ de données d'une
// montre du même niveau d'API Connect IQ qu'une montre où il est confirmé. Jamais pour le footpod.
// Pour un essai : mettez le statut, et dans "notes" ce que vous avez vu (version du firmware
// Trotalink, date). Le modèle de pull request “matériel” rappelle quoi vérifier.
// La liste des montres et leurs API vient du SDK Connect IQ (docs/compat-montres.js, généré
// par tools/ciq_compat.py) : ne le modifiez pas, notez les essais et les sources ici.
//
// Ce qui ne vient pas d'un essai porte un niveau de source ("niveau") et ses adresses ("sources",
// https:// seulement) : "fabricant" (manuel, page d'aide), "testeur" (DC Rainmaker, the5krunner…),
// "QZ" (liste de compatibilité de qdomyos-zwift), "utilisateurs" (forums), "déduit" (même
// génération ou même plateforme, sans source directe : jamais présenté comme un fait).
// Sources : recherche du 2026-12-15.

// Comparatifs “tapis compatibles Zwift” consultés le 2026-12-15 (sources de presse, non vérifiées).
var COMPARATIFS = ["https://zwift.run/zwift-compatible-treadmills", "https://homegear360.com/best-zwift-compatible-treadmills/",
  "https://www.myactivetribe.com/zwift-for-running/", "https://www.treadmill.run/what-treadmills-come-with-bluetooth/"];
var QZ = "https://github.com/cagnulein/qdomyos-zwift/wiki/Equipment-Compatibility";
var DCR_2015 = "https://www.dcrainmaker.com/2015/04/garmin-vivoactive-depth-review.html/comment-page-2";
var DCR_2018 = "https://www.dcrainmaker.com/2018/10/garmin-instinct-review.html";

window.TL_COMPAT = {

// ---------------------------------------------------------------- Tapis
// Tout ce que Trotalink utilise du protocole Bluetooth FTMS (Fitness Machine Service 1.0).
tapisFonctions: [
  { id: "svc",     groupe: "Discovery", nom: "FTMS service 0x1826 advertised",
    detail: "The treadmill is found through this service (its name is not used). Only one connection at a time: close the brand's apps, Kinomap, Zwift…" },
  { id: "feature", groupe: "Discovery", nom: "Fitness Machine Feature 0x2ACC (read)",
    detail: "Functions advertised by the treadmill." },
  { id: "range",   groupe: "Discovery", nom: "Supported Speed Range 0x2AD4 (read)",
    detail: "Min and max speeds and increment. The box's speed limit never exceeds the max read." },
  { id: "speed",   groupe: "Measurements", nom: "Treadmill Data 0x2ACD: instantaneous speed",
    detail: "Notifications (the T900D sends 4 per second). Used for the watch's foot pod and for the charts." },
  { id: "hr",      groupe: "Measurements", nom: "Treadmill Data 0x2ACD: heart rate",
    detail: "Optional: the HR comes from the watch first. 0 = no measurement." },
  { id: "ctrl",    groupe: "Control (Control Point 0x2AD9)", nom: "Request Control 0x00",
    detail: "Takes control before any command; reply 0x80 expected (indication)." },
  { id: "start",   groupe: "Control (Control Point 0x2AD9)", nom: "Start / Resume 0x07",
    detail: "Starts the belt (on the T900D, a speed command alone does not start it)." },
  { id: "setspd",  groupe: "Control (Control Point 0x2AD9)", nom: "Set Target Speed 0x02",
    detail: "Speed command in 0.01 km/h." },
  { id: "stop",    groupe: "Control (Control Point 0x2AD9)", nom: "Stop 0x08 (parameter 1)",
    detail: "STOP on the page, BOOT button, end of session." },
  { id: "pause",   groupe: "Control (Control Point 0x2AD9)", nom: "Pause 0x08 (parameter 2)",
    detail: "Watch timer stopped or paused." },
  { id: "stUser",  groupe: "Events (Machine Status 0x2ADA)", nom: "0x02 stop or pause at the console",
    detail: "The box suspends its control." },
  { id: "stKey",   groupe: "Events (Machine Status 0x2ADA)", nom: "0x03 safety key removed",
    detail: "The box suspends its control." },
  { id: "stStart", groupe: "Events (Machine Status 0x2ADA)", nom: "0x04 start at the console",
    detail: "Lets you resume a suspended session from the console." },
  { id: "stSpeed", groupe: "Events (Machine Status 0x2ADA)", nom: "0x05 speed command",
    detail: "“+” / “−” buttons on the console. The T900D also sends back our own commands: the box recognises this echo." },
  { id: "stLost",  groupe: "Events (Machine Status 0x2ADA)", nom: "0xFF control lost",
    detail: "The box suspends its control and requests control again." },
  { id: "incFeat",  groupe: "Incline (optional: Course function)", nom: "Fitness Machine Feature: bit 3 incline, target bit 1 incline command",
    detail: "Without these bits, the course is followed without incline. The rest of Trotalink does not use them." },
  { id: "incRange", groupe: "Incline (optional: Course function)", nom: "Supported Inclination Range 0x2AD5 (read)",
    detail: "Min and max incline (sint16) and increment (uint16), in 0.1%. If missing: 0% at the lowest." },
  { id: "setinc",   groupe: "Incline (optional: Course function)", nom: "Set Target Inclination 0x03",
    detail: "Incline command (sint16, 0.1%) based on the GPX profile. If refused by the treadmill: course without incline." },
  { id: "stIncl",   groupe: "Incline (optional: Course function)", nom: "Machine Status 0x06 incline command",
    detail: "Echo of our commands recognised (same value, less than 3 s); any other value = action at the console, the incline is suspended." },
  { id: "reco",    groupe: "Miscellaneous", nom: "Reconnection after the connection drops",
    detail: "No command is sent again on reconnection." },
  { id: "usb",     groupe: "Miscellaneous", nom: "Power from the console's USB port",
    detail: "Enough current for both boards, without interruption as long as the treadmill is on." }
],

tapis: [
  { modele: "Domyos T900D", marque: "Decathlon",
    notes: "Reference treadmill. Speed range read: 1 to 18 km/h, increment 0.1. Incline range read: 0 to 10%, increment 0.5. Tests from 2026-12-13 to 2026-12-19. Safety key removed with the belt stopped: the treadmill sends nothing; with the belt moving, the event arrives.",
    statut: { svc: "ok", feature: "ok", range: "ok", speed: "ok", hr: "ok", ctrl: "ok", start: "ok",
              setspd: "ok", stop: "ok", pause: "ok", stUser: "ok", stKey: "ok", stStart: "ok",
              stSpeed: "ok", stLost: "nt", incFeat: "ok", incRange: "ok", setinc: "ok", stIncl: "ok",
              reco: "ok", usb: "ok" } }
  // Ajoutez votre tapis ici (copiez le bloc ci-dessus).
],

// Tapis jamais essayés avec Trotalink, classés par ce que les sources disent du PILOTAGE.
// Trotalink ne parle que le FTMS : il lui faut un tapis qui diffuse ses données FTMS ET accepte
// les consignes FTMS d'une app tierce (Control Point). “Compatible Zwift” ne garantit que les
// données. Un tapis piloté par QZ (qdomyos-zwift) avec un protocole propre à la marque ne suffit pas.
// Un tapis essayé passe dans la liste “tapis” ci-dessus.
// pilotage : "ftms"     = consignes FTMS acceptées d'après la source (candidats) ;
//            "inconnu"  = données FTMS, pilotage par une app tierce non documenté ;
//            "certifie" = pilotage réservé aux apps certifiées par la marque ;
//            "donnees"  = données seulement, pas de pilotage ;
//            "proprio"  = pilotage par un protocole propre à la marque (QZ) : non pris en charge ;
//            "aucun"    = pas de FTMS.
tapisAnnonces: [
  { marque: "NoblePro", modeles: "Elite / Connect (E8s, E8ix, E10i…)", pilotage: "ftms", niveau: "manufacturer",
    notes: "The manufacturer describes FTMS control by an app (only one master app at a time; Runna controls speed and incline). Users report unexpected starts caused by Zwift.",
    sources: ["https://www.noble-pro.com/third-party-apps/what-is-ftms/", "https://www.noble-pro.com/third-party-apps/runna-and-noblepro/",
              "https://forums.zwift.com/t/zwift-keeps-starting-my-treadmill-on-ios-noblepro-treadmill/343050"] },
  { marque: "Wahoo", modeles: "KICKR RUN", pilotage: "ftms", niveau: "manufacturer",
    notes: "Speed through the Wahoo app and “other apps”; incline through Zwift since September 2024. Zwift hands back control as soon as you touch the paddles.",
    sources: ["https://support.wahoofitness.com/hc/en-us/articles/37692407781010-Use-a-KICKR-RUN", "https://zwiftinsider.com/incline-control"] },
  { marque: "Horizon Fitness", modeles: "7.0AT-03, 7.4AT-02, 7.8AT-02 (Studio Series 2020), Paragon X", pilotage: "ftms", niveau: "manufacturer (partial) and QZ",
    notes: "The revision matters (-02, -03): check the treadmill's nameplate. Some models also use their own protocol (55 aa frames).",
    sources: ["https://help.horizonfitness.com/hc/en-us/articles/47019935062036",
              "https://support.horizonfitness.com/hc/en-us/articles/4403493733901-How-Do-I-connect-to-Zwift-or-Peloton-Using-Bluetooth-FTMS-or-a-Bluetooth-Heart-Rate-Strap", QZ] },

  { marque: "Domyos (Decathlon)", modeles: "Run100E, W900, Initial Run, RUN500, Compact Run100, Challenge Run", pilotage: "unknown", niveau: "manufacturer (data) and press",
    notes: "Decathlon documents the FTMS data, not the control. Same family as the T900D: priority candidates for a test. On the RUN500, Zwift reportedly does not control the incline (press).",
    sources: ["https://github.com/Decathlon/domyos-developers", "https://marchons.com/tapis-de-marche/tapis-de-course-domyos-challenge-run/",
              "https://marchons.com/tapis-de-marche/tapis-de-course-domyos-run500/", "https://sportdinterieur.fr/tests-avis/domyos-run100/"] },
  { marque: "Sole", modeles: "Current models (F65, F80…)", pilotage: "unknown", niveau: "manufacturer (data) and users",
    notes: "The manufacturer announces Bluetooth FTMS on its current models. On the F80, users describe a “locked” firmware, controlled only by QZ.",
    sources: ["https://www.soletreadmills.com/blogs/news/3-best-treadmills-to-use-with-zwift-in-2026",
              "https://forums.zwift.com/t/sole-f80-treadmill-speed-incline-support/599737"] },
  { marque: "3G Cardio", modeles: "Elite Runner, Pro Runner X", pilotage: "unknown", niveau: "manufacturer (marketing)",
    notes: "“FreeSync FTMS”; the manufacturer refers users to QZ to control the speed.",
    sources: ["https://www.3gcardio.com/can-ftms-bluetooth-actually-control-your-treadmill-speed-app-limitations-how-qz-fitness-changes-everything"] },
  { marque: "Spirit Fitness", modeles: "XT385", pilotage: "unknown", niveau: "QZ",
    notes: "The QZ list shows speed and incline as controlled, without saying whether this is over FTMS or through the brand's own protocol.",
    sources: [QZ].concat(COMPARATIFS) },
  { marque: "Schwinn", modeles: "810, 815", pilotage: "unknown", niveau: "press",
    notes: "Listed as “Zwift compatible”: data, control not documented.", sources: COMPARATIFS },
  { marque: "Xterra", modeles: "TRX2500", pilotage: "unknown", niveau: "press",
    notes: "Listed as “Zwift compatible”: data, control not documented.", sources: COMPARATIFS },

  { marque: "Technogym", modeles: "Run, MyRun", pilotage: "certifie", niveau: "reviewer and users",
    notes: "FTMS data; control reserved for apps certified by Technogym (QZ on iOS reported to work by users). Only one connection, no ANT+.",
    sources: ["https://dcrainmaker.com/2023/10/technogym-treadmill-review.html",
              "https://forums.garmin.com/sports-fitness/running-multisport/f/forerunner-955-series/399699/control-technogym-myrun-with-955"] },

  { marque: "Bowflex", modeles: "BXT216, T6, Treadmill 10", pilotage: "donnees", niveau: "QZ and press",
    notes: "Speed broadcast, no control.", sources: [QZ].concat(COMPARATIFS) },
  { marque: "Life Fitness", modeles: "T5", pilotage: "donnees", niveau: "QZ", sources: [QZ] },
  { marque: "Octane", modeles: "ZR7, ZR8", pilotage: "donnees", niveau: "QZ", sources: [QZ] },
  { marque: "Nautilus", modeles: "T618", pilotage: "donnees", niveau: "QZ", sources: [QZ] },
  { marque: "ProForm", modeles: "Sport 7.0C", pilotage: "donnees", niveau: "QZ", sources: [QZ] },
  { marque: "Echelon", modeles: "Stride", pilotage: "donnees", niveau: "QZ",
    notes: "The brand's own protocol; the QZ list marks it as not controllable.", sources: [QZ] },
  { marque: "Assault Fitness", modeles: "Motorised treadmills with a Bluetooth console", pilotage: "donnees", niveau: "third-party app (Runna)",
    notes: "They “do not receive commands” according to Runna's help pages.",
    sources: ["https://support.runna.com/en/articles/18489877-how-to-record-a-treadmill-workout"] },

  { marque: "Domyos (older models)", modeles: "T540C, T900C, Intense Run, Incline Run", pilotage: "proprio", niveau: "QZ (protocol deduced)",
    notes: "Controlled by QZ, probably with the old Domyos protocol (f0 frames): Trotalink does not support it.", sources: [QZ] },
  { marque: "Kingsmith / WalkingPad", modeles: "R1 Pro, R2, X21, K12", pilotage: "proprio", niveau: "QZ",
    notes: "Kingsmith protocol.", sources: [QZ, "https://github.com/ph4r05/ph4-walkingpad"] },
  { marque: "Fitshow consoles", modeles: "Sportstech F37, Muscle Squad P300…", pilotage: "proprio", niveau: "QZ and users",
    notes: "Fitshow protocol, used by many brands.",
    sources: [QZ, "https://forums.zwift.com/t/sportstech-f37-fitshow-console-incline-never-returns-to-0-in-zwift-so-elevation-keeps-climbing/672288"] },
  { marque: "NordicTrack / ProForm (iFit)", modeles: "Elite 900, S25i, S30, T6.5S, X11i, 1750 (2022)…", pilotage: "proprio", niveau: "QZ",
    notes: "No FTMS from the factory: QZ goes through an app installed on the console. The only possible route for Trotalink: NordicFTMS on the console (privileged mode, risk to the warranty), which makes the treadmill appear over FTMS. Not tested.",
    sources: [QZ, "https://powertread-fit.pages.dev/support/nordictrack"] },

  { marque: "Horizon Fitness", modeles: "T303", pilotage: "aucun", niveau: "manufacturer",
    notes: "No FTMS.",
    sources: ["https://help.horizonfitness.com/hc/en-us/articles/47020136016276-How-Do-I-connect-to-Zwift-or-Peloton-Using-Bluetooth-FTMS-or-a-Bluetooth-Heart-Rate-Strap"] }
],

// ---------------------------------------------------------------- Montres Garmin
// Fonctions de la montre utilisées par Trotalink.
montreFonctions: [
  { id: "footpod", nom: "Bluetooth foot pod",
    detail: "Running Speed and Cadence 0x1814: pairing “Trotalink” (Sensors → Add New → Foot Pod), pace, distance and cadence in the Treadmill activity. A watch that only accepts a foot pod over ANT+ will never see the box (the ESP32-C3 has no ANT+ radio)." },
  { id: "hrbcast", nom: "Heart rate broadcast",
    detail: "Heart Rate 0x180D read over the foot pod connection (Activity settings → Broadcast Heart Rate). Needed for heart rate control." },
  { id: "api", nom: "Connect IQ APIs for the field",
    detail: "Checked in the SDK: data field, Connect IQ 3.2 or later, BluetoothLowEnergy, Activity.getCurrentWorkoutStep / getNextWorkoutStep, Cryptography (watch code), UserProfile.getHeartRateZones." },
  { id: "field", nom: "“Etape tapis” field on the watch",
    detail: "The field is installed, connects to the relay and sends the steps. It must be compiled for the model (ready-made files in each version for Connect IQ 5.2 or later)." },
  { id: "follow", nom: "The treadmill follows the workout",
    detail: "Start with the timer, pace and HR targets, pause, end of the workout." },
  { id: "autopause", nom: "Auto pause",
    detail: "The activity pauses when the belt stops (the foot pod sends 0)." }
],

// Essais réels, par identifiant Connect IQ (colonne “id” de la liste).
// "api" n'est pas à remplir : il est calculé depuis le SDK.
montres: {
  epix2pro47mm: {
    notes: "Reference watch. Tests from 2026-12-13 to 2026-12-18: foot pod, HR, field and complete following of a workout (pace, HR, pause with the timer). Auto pause: works outside a workout, did not trigger during a structured workout.",
    statut: { footpod: "ok", hrbcast: "ok", field: "ok", follow: "ok", autopause: "tbc" } }
  // Ajoutez votre montre ici : identifiant: { notes: "...", statut: { footpod: "ok", ... } }
},

// Ce que disent les sources, par identifiant Connect IQ et par fonction, SANS essai Trotalink.
// statut "ko" seulement si une source écrite (fabricant ou testeur) dit que c'est impossible ;
// sinon "tbc" ou rien (la note s'affiche sans changer le statut). Un essai (liste “montres”) passe
// toujours avant.
infosMontres: (function () {
  var ANT = { statut: "ko", niveau: "reviewer",
    notes: "Foot pod over ANT+ only (DC Rainmaker, 2015): Trotalink has no ANT+.", sources: [DCR_2015] };
  var ANT_DEDUIT = { statut: "tbc", niveau: "deduced",
    notes: "Generation from before 2018, probably ANT+ foot pod only: Bluetooth foot pod unlikely. Deduction, without a direct source.",
    sources: [DCR_2018] };
  var FENIX5 = { statut: "tbc", niveau: "deduced",
    notes: "DC Rainmaker mentions the Bluetooth foot pod only for the fēnix 5 Plus: probably ANT+ only. Deduction, without a direct source.",
    sources: [DCR_2018] };
  var COUPURE = { niveau: "users",
    notes: "A user reports that any Connect IQ Bluetooth connection to an FTMS treadmill drops after 72–96 s on this watch: to be watched for the field.",
    sources: ["https://forums.garmin.com/developer/connect-iq/f/discussion/447513/fenix-8-pro-and-fenix-e-ble-link-to-ftms-treadmill-drops-at-96-s-every-time-connect-iq-treadmill-stops"] };
  var FR165 = "https://www8.garmin.com/manuals-apac/webhelp/forerunner165series/EN-SG/GUID-3FE02F8C-CD4E-4F31-8D01-A094DA444826-1551.html";
  return {
    fr165: { footpod: { statut: "ko", niveau: "manufacturer",
      notes: "Garmin manual: Bluetooth sensors only on the Music version.", sources: [FR165] } },
    fr165m: { footpod: { niveau: "manufacturer",
      notes: "The Garmin manual allows Bluetooth sensors on the Music version.", sources: [FR165] } },
    fr55: { footpod: { statut: "tbc", niveau: "manufacturer and press",
      notes: "Doubtful: contradictory sources (manual titled “ANT+”). To be tested before announcing it.",
      sources: ["https://static.garmin.com/pumac/forerunner55_OM_EN-SG.pdf",
                "https://www.pocket-lint.com/fr-fr/trackers-de-fitness/analyses/garmin/157696-avis-garmin-forerunner-55"] } },
    fr245: { footpod: { statut: "tbc", niveau: "manufacturer (partial)",
      notes: "Doubtful on the non-Music version (one Forerunner manual reserves Bluetooth sensors for the Music versions). To be tested.",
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
  { modele: "Forerunner 220 and other watches from before 2018 without Connect IQ", notes: "Foot pod over ANT+ only (DC Rainmaker, 2015): Trotalink has no ANT+.",
    sources: [DCR_2015],
    statut: { footpod: "ko", hrbcast: "tbc", api: "ko", field: "ko", follow: "ko", autopause: "ko" } },
  { modele: "vívosmart, vívofit bands", notes: "No Connect IQ: the treadmill cannot follow a workout.",
    statut: { footpod: "tbc", hrbcast: "tbc", api: "ko", field: "ko", follow: "ko", autopause: "tbc" } },
  { modele: "Lily, vívomove, Bounce watches", notes: "No Connect IQ or no data field.",
    statut: { footpod: "tbc", hrbcast: "tbc", api: "ko", field: "ko", follow: "ko", autopause: "tbc" } }
]
};
