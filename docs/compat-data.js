// Compatibilité du matériel avec Trotalink — le fichier à modifier dans une pull request.
//
// Statuts : "ok" = confirmé : essayé AVEC TROTALINK, ça marche (seulement dans ce cas) ;
//           "ko" = infirmé : essayé et ça ne marche pas, ou impossible d'après une source écrite ;
//           "tbc" = à confirmer (pas encore essayé, même si une source le laisse penser) ;
//           "nt" = non testable (rien ne permet de le provoquer pendant un essai, ex. 0xFF).
// La page affiche aussi « Probable » : statut calculé (pas à saisir) pour le champ de données d'une
// montre du même niveau d'API Connect IQ qu'une montre où il est confirmé. Jamais pour le footpod.
// Pour un essai : mettez le statut, et dans "notes" ce que vous avez vu (version du firmware
// Trotalink, date). Le modèle de pull request « matériel » rappelle quoi vérifier.
// La liste des montres et leurs API vient du SDK Connect IQ (docs/compat-montres.js, généré
// par tools/ciq_compat.py) : ne le modifiez pas, notez les essais et les sources ici.
//
// Ce qui ne vient pas d'un essai porte un niveau de source ("niveau") et ses adresses ("sources",
// https:// seulement) : "fabricant" (manuel, page d'aide), "testeur" (DC Rainmaker, the5krunner…),
// "QZ" (liste de compatibilité de qdomyos-zwift), "utilisateurs" (forums), "déduit" (même
// génération ou même plateforme, sans source directe : jamais présenté comme un fait).
// Sources : recherche du 2026-12-15.

// Comparatifs « tapis compatibles Zwift » consultés le 2026-12-15 (sources de presse, non vérifiées).
var COMPARATIFS = ["https://zwift.run/zwift-compatible-treadmills", "https://homegear360.com/best-zwift-compatible-treadmills/",
  "https://www.myactivetribe.com/zwift-for-running/", "https://www.treadmill.run/what-treadmills-come-with-bluetooth/"];
var QZ = "https://github.com/cagnulein/qdomyos-zwift/wiki/Equipment-Compatibility";
var DCR_2015 = "https://www.dcrainmaker.com/2015/04/garmin-vivoactive-depth-review.html/comment-page-2";
var DCR_2018 = "https://www.dcrainmaker.com/2018/10/garmin-instinct-review.html";

window.TL_COMPAT = {

// ---------------------------------------------------------------- Tapis
// Tout ce que Trotalink utilise du protocole Bluetooth FTMS (Fitness Machine Service 1.0).
tapisFonctions: [
  { id: "svc",     groupe: "Découverte", nom: "Service FTMS 0x1826 annoncé",
    detail: "Le tapis est trouvé par ce service (son nom n'est pas utilisé). Une seule connexion à la fois : fermer les apps de la marque, Kinomap, Zwift…" },
  { id: "feature", groupe: "Découverte", nom: "Fitness Machine Feature 0x2ACC (lecture)",
    detail: "Fonctions annoncées par le tapis." },
  { id: "range",   groupe: "Découverte", nom: "Supported Speed Range 0x2AD4 (lecture)",
    detail: "Vitesses min, max et pas. La limite de vitesse du boîtier ne dépasse jamais le max lu." },
  { id: "speed",   groupe: "Mesures", nom: "Treadmill Data 0x2ACD : vitesse instantanée",
    detail: "Notifications (le T900D en envoie 4 par seconde). Sert au footpod de la montre et aux graphiques." },
  { id: "hr",      groupe: "Mesures", nom: "Treadmill Data 0x2ACD : fréquence cardiaque",
    detail: "Facultatif : la FC vient d'abord de la montre. 0 = pas de mesure." },
  { id: "ctrl",    groupe: "Commande (Control Point 0x2AD9)", nom: "Request Control 0x00",
    detail: "Prise de contrôle avant toute commande ; réponse 0x80 attendue (indication)." },
  { id: "start",   groupe: "Commande (Control Point 0x2AD9)", nom: "Start / Resume 0x07",
    detail: "Démarre la bande (sur le T900D, une consigne de vitesse seule ne la fait pas partir)." },
  { id: "setspd",  groupe: "Commande (Control Point 0x2AD9)", nom: "Set Target Speed 0x02",
    detail: "Consigne de vitesse en 0,01 km/h." },
  { id: "stop",    groupe: "Commande (Control Point 0x2AD9)", nom: "Stop 0x08 (paramètre 1)",
    detail: "STOP de la page, bouton BOOT, fin de séance." },
  { id: "pause",   groupe: "Commande (Control Point 0x2AD9)", nom: "Pause 0x08 (paramètre 2)",
    detail: "Chrono de la montre arrêté ou en pause." },
  { id: "stUser",  groupe: "Événements (Machine Status 0x2ADA)", nom: "0x02 arrêt ou pause à la console",
    detail: "Le boîtier suspend sa commande." },
  { id: "stKey",   groupe: "Événements (Machine Status 0x2ADA)", nom: "0x03 clé de sécurité retirée",
    detail: "Le boîtier suspend sa commande." },
  { id: "stStart", groupe: "Événements (Machine Status 0x2ADA)", nom: "0x04 démarrage à la console",
    detail: "Permet de reprendre une séance suspendue depuis la console." },
  { id: "stSpeed", groupe: "Événements (Machine Status 0x2ADA)", nom: "0x05 consigne de vitesse",
    detail: "Touches « + » / « − » de la console. Le T900D renvoie aussi nos propres consignes : le boîtier reconnaît cet écho." },
  { id: "stLost",  groupe: "Événements (Machine Status 0x2ADA)", nom: "0xFF contrôle perdu",
    detail: "Le boîtier suspend sa commande et redemande le contrôle." },
  { id: "incFeat",  groupe: "Inclinaison (facultatif : fonction Parcours)", nom: "Fitness Machine Feature : bit 3 inclinaison, cible bit 1 consigne d'inclinaison",
    detail: "Sans ces bits, le parcours est suivi sans inclinaison. Le reste de Trotalink ne s'en sert pas." },
  { id: "incRange", groupe: "Inclinaison (facultatif : fonction Parcours)", nom: "Supported Inclination Range 0x2AD5 (lecture)",
    detail: "Inclinaisons min et max (sint16) et pas (uint16), en 0,1 %. Absente : 0 % au plus bas." },
  { id: "setinc",   groupe: "Inclinaison (facultatif : fonction Parcours)", nom: "Set Target Inclination 0x03",
    detail: "Consigne d'inclinaison (sint16, 0,1 %) d'après le profil du GPX. Refusée par le tapis : parcours sans inclinaison." },
  { id: "stIncl",   groupe: "Inclinaison (facultatif : fonction Parcours)", nom: "Machine Status 0x06 consigne d'inclinaison",
    detail: "Écho de nos consignes reconnu (même valeur, moins de 3 s) ; une autre valeur = geste à la console, l'inclinaison est suspendue." },
  { id: "reco",    groupe: "Divers", nom: "Reconnexion après une coupure",
    detail: "Aucune consigne n'est renvoyée à la reconnexion." },
  { id: "usb",     groupe: "Divers", nom: "Alimentation par le port USB de la console",
    detail: "Courant suffisant pour les deux cartes, sans coupure tant que le tapis est allumé." }
],

tapis: [
  { modele: "Domyos T900D", marque: "Decathlon",
    notes: "Tapis de référence. Vitesse lue : 1 à 18 km/h, pas 0,1. Inclinaison lue : 0 à 10 %, pas 0,5. Essais du 2026-12-13 au 2026-12-19. Clé retirée bande arrêtée : le tapis n'envoie rien ; bande en marche, l'événement arrive.",
    statut: { svc: "ok", feature: "ok", range: "ok", speed: "ok", hr: "ok", ctrl: "ok", start: "ok",
              setspd: "ok", stop: "ok", pause: "ok", stUser: "ok", stKey: "ok", stStart: "ok",
              stSpeed: "ok", stLost: "nt", incFeat: "ok", incRange: "ok", setinc: "ok", stIncl: "ok",
              reco: "ok", usb: "ok" } }
  // Ajoutez votre tapis ici (copiez le bloc ci-dessus).
],

// Tapis jamais essayés avec Trotalink, classés par ce que les sources disent du PILOTAGE.
// Trotalink ne parle que le FTMS : il lui faut un tapis qui diffuse ses données FTMS ET accepte
// les consignes FTMS d'une app tierce (Control Point). « Compatible Zwift » ne garantit que les
// données. Un tapis piloté par QZ (qdomyos-zwift) avec un protocole propre à la marque ne suffit pas.
// Un tapis essayé passe dans la liste « tapis » ci-dessus.
// pilotage : "ftms"     = consignes FTMS acceptées d'après la source (candidats) ;
//            "inconnu"  = données FTMS, pilotage par une app tierce non documenté ;
//            "certifie" = pilotage réservé aux apps certifiées par la marque ;
//            "donnees"  = données seulement, pas de pilotage ;
//            "proprio"  = pilotage par un protocole propre à la marque (QZ) : non pris en charge ;
//            "aucun"    = pas de FTMS.
tapisAnnonces: [
  { marque: "NoblePro", modeles: "Elite / Connect (E8s, E8ix, E10i…)", pilotage: "ftms", niveau: "fabricant",
    notes: "Le fabricant décrit le pilotage FTMS par une app (une seule app maître à la fois ; Runna pilote vitesse et inclinaison). Des utilisateurs signalent des démarrages intempestifs par Zwift.",
    sources: ["https://www.noble-pro.com/third-party-apps/what-is-ftms/", "https://www.noble-pro.com/third-party-apps/runna-and-noblepro/",
              "https://forums.zwift.com/t/zwift-keeps-starting-my-treadmill-on-ios-noblepro-treadmill/343050"] },
  { marque: "Wahoo", modeles: "KICKR RUN", pilotage: "ftms", niveau: "fabricant",
    notes: "Vitesse par l'app Wahoo et « d'autres apps » ; inclinaison par Zwift depuis septembre 2024. Zwift rend la main dès qu'on touche les palettes.",
    sources: ["https://support.wahoofitness.com/hc/en-us/articles/37692407781010-Use-a-KICKR-RUN", "https://zwiftinsider.com/incline-control"] },
  { marque: "Horizon Fitness", modeles: "7.0AT-03, 7.4AT-02, 7.8AT-02 (Studio Series 2020), Paragon X", pilotage: "ftms", niveau: "fabricant (partiel) et QZ",
    notes: "La révision compte (-02, -03) : vérifiez la plaque du tapis. Certains modèles parlent aussi un protocole propre (trames 55 aa).",
    sources: ["https://help.horizonfitness.com/hc/en-us/articles/47019935062036",
              "https://support.horizonfitness.com/hc/en-us/articles/4403493733901-How-Do-I-connect-to-Zwift-or-Peloton-Using-Bluetooth-FTMS-or-a-Bluetooth-Heart-Rate-Strap", QZ] },

  { marque: "Domyos (Decathlon)", modeles: "Run100E, W900, Initial Run, RUN500, Compact Run100, Challenge Run", pilotage: "inconnu", niveau: "fabricant (données) et presse",
    notes: "Decathlon documente les données FTMS, pas le pilotage. Même famille que le T900D : candidats prioritaires pour un essai. Sur le RUN500, Zwift ne commanderait pas la pente (presse).",
    sources: ["https://github.com/Decathlon/domyos-developers", "https://marchons.com/tapis-de-marche/tapis-de-course-domyos-challenge-run/",
              "https://marchons.com/tapis-de-marche/tapis-de-course-domyos-run500/", "https://sportdinterieur.fr/tests-avis/domyos-run100/"] },
  { marque: "Sole", modeles: "Modèles actuels (F65, F80…)", pilotage: "inconnu", niveau: "fabricant (données) et utilisateurs",
    notes: "Le fabricant annonce le Bluetooth FTMS sur ses modèles actuels. Sur le F80, des utilisateurs décrivent un firmware « verrouillé », piloté seulement par QZ.",
    sources: ["https://www.soletreadmills.com/blogs/news/3-best-treadmills-to-use-with-zwift-in-2026",
              "https://forums.zwift.com/t/sole-f80-treadmill-speed-incline-support/599737"] },
  { marque: "3G Cardio", modeles: "Elite Runner, Pro Runner X", pilotage: "inconnu", niveau: "fabricant (marketing)",
    notes: "« FreeSync FTMS » ; le fabricant renvoie à QZ pour commander la vitesse.",
    sources: ["https://www.3gcardio.com/can-ftms-bluetooth-actually-control-your-treadmill-speed-app-limitations-how-qz-fitness-changes-everything"] },
  { marque: "Spirit Fitness", modeles: "XT385", pilotage: "inconnu", niveau: "QZ",
    notes: "La liste QZ indique vitesse et inclinaison pilotées, sans dire si c'est en FTMS ou par un protocole propre.",
    sources: [QZ].concat(COMPARATIFS) },
  { marque: "Schwinn", modeles: "810, 815", pilotage: "inconnu", niveau: "presse",
    notes: "Cités « compatibles Zwift » : données, pilotage non documenté.", sources: COMPARATIFS },
  { marque: "Xterra", modeles: "TRX2500", pilotage: "inconnu", niveau: "presse",
    notes: "Cité « compatible Zwift » : données, pilotage non documenté.", sources: COMPARATIFS },

  { marque: "Technogym", modeles: "Run, MyRun", pilotage: "certifie", niveau: "testeur et utilisateurs",
    notes: "Données FTMS ; pilotage réservé aux apps certifiées par Technogym (QZ sur iOS signalé fonctionnel par des utilisateurs). Une seule liaison, pas d'ANT+.",
    sources: ["https://dcrainmaker.com/2023/10/technogym-treadmill-review.html",
              "https://forums.garmin.com/sports-fitness/running-multisport/f/forerunner-955-series/399699/control-technogym-myrun-with-955"] },

  { marque: "Bowflex", modeles: "BXT216, T6, Treadmill 10", pilotage: "donnees", niveau: "QZ et presse",
    notes: "Vitesse diffusée, pas de commande.", sources: [QZ].concat(COMPARATIFS) },
  { marque: "Life Fitness", modeles: "T5", pilotage: "donnees", niveau: "QZ", sources: [QZ] },
  { marque: "Octane", modeles: "ZR7, ZR8", pilotage: "donnees", niveau: "QZ", sources: [QZ] },
  { marque: "Nautilus", modeles: "T618", pilotage: "donnees", niveau: "QZ", sources: [QZ] },
  { marque: "ProForm", modeles: "Sport 7.0C", pilotage: "donnees", niveau: "QZ", sources: [QZ] },
  { marque: "Echelon", modeles: "Stride", pilotage: "donnees", niveau: "QZ",
    notes: "Protocole propre à la marque ; la liste QZ le marque non pilotable.", sources: [QZ] },
  { marque: "Assault Fitness", modeles: "Tapis motorisés à console Bluetooth", pilotage: "donnees", niveau: "app tierce (Runna)",
    notes: "Ils « ne reçoivent pas les consignes » d'après l'aide de Runna.",
    sources: ["https://support.runna.com/en/articles/18489877-how-to-record-a-treadmill-workout"] },

  { marque: "Domyos (anciens)", modeles: "T540C, T900C, Intense Run, Incline Run", pilotage: "proprio", niveau: "QZ (protocole déduit)",
    notes: "Pilotés par QZ, probablement avec l'ancien protocole Domyos (trames f0) : Trotalink ne le parle pas.", sources: [QZ] },
  { marque: "Kingsmith / WalkingPad", modeles: "R1 Pro, R2, X21, K12", pilotage: "proprio", niveau: "QZ",
    notes: "Protocole Kingsmith.", sources: [QZ, "https://github.com/ph4r05/ph4-walkingpad"] },
  { marque: "Consoles Fitshow", modeles: "Sportstech F37, Muscle Squad P300…", pilotage: "proprio", niveau: "QZ et utilisateurs",
    notes: "Protocole Fitshow, utilisé par de nombreuses marques.",
    sources: [QZ, "https://forums.zwift.com/t/sportstech-f37-fitshow-console-incline-never-returns-to-0-in-zwift-so-elevation-keeps-climbing/672288"] },
  { marque: "NordicTrack / ProForm (iFit)", modeles: "Elite 900, S25i, S30, T6.5S, X11i, 1750 (2022)…", pilotage: "proprio", niveau: "QZ",
    notes: "Pas de FTMS d'origine : QZ passe par une app installée sur la console. Seule voie envisageable pour Trotalink : NordicFTMS sur la console (mode privilégié, risque pour la garantie), qui présente le tapis en FTMS. Non essayé.",
    sources: [QZ, "https://powertread-fit.pages.dev/support/nordictrack"] },

  { marque: "Horizon Fitness", modeles: "T303", pilotage: "aucun", niveau: "fabricant",
    notes: "Pas de FTMS.",
    sources: ["https://help.horizonfitness.com/hc/en-us/articles/47020136016276-How-Do-I-connect-to-Zwift-or-Peloton-Using-Bluetooth-FTMS-or-a-Bluetooth-Heart-Rate-Strap"] }
],

// ---------------------------------------------------------------- Montres Garmin
// Fonctions de la montre utilisées par Trotalink.
montreFonctions: [
  { id: "footpod", nom: "Capteur de foulée Bluetooth",
    detail: "Running Speed and Cadence 0x1814 : appairage de « Trotalink » (Capteurs → Ajouter → Foulée), allure, distance et cadence dans l'activité Tapis de course. Une montre qui n'accepte le footpod qu'en ANT+ ne verra jamais le boîtier (l'ESP32-C3 n'a pas de radio ANT+)." },
  { id: "hrbcast", nom: "Diffusion de la FC",
    detail: "Heart Rate 0x180D lue sur la liaison du footpod (Paramètres de l'activité → Diffusion de la FC). Nécessaire pour la régulation sur la FC." },
  { id: "api", nom: "API Connect IQ du champ",
    detail: "Vérifié dans le SDK : champ de données, Connect IQ 3.2 ou plus, BluetoothLowEnergy, Activity.getCurrentWorkoutStep / getNextWorkoutStep, Cryptography (code montre), UserProfile.getHeartRateZones." },
  { id: "field", nom: "Champ « Etape tapis » sur la montre",
    detail: "Le champ est installé, se connecte au relais et envoie les étapes. Il doit être compilé pour le modèle (fichiers prêts dans chaque version pour Connect IQ 5.2 ou plus)." },
  { id: "follow", nom: "Le tapis suit l'entraînement",
    detail: "Départ au chrono, cibles d'allure et de FC, pause, fin de l'entraînement." },
  { id: "autopause", nom: "Pause automatique",
    detail: "L'activité se met en pause quand la bande s'arrête (le footpod envoie 0)." }
],

// Essais réels, par identifiant Connect IQ (colonne « id » de la liste).
// "api" n'est pas à remplir : il est calculé depuis le SDK.
montres: {
  epix2pro47mm: {
    notes: "Montre de référence. Essais du 2026-12-13 au 2026-12-18 : footpod, FC, champ et suivi complet d'un entraînement (allure, FC, pause au chrono). Pause automatique : fonctionne hors entraînement, ne s'est pas déclenchée pendant un entraînement structuré.",
    statut: { footpod: "ok", hrbcast: "ok", field: "ok", follow: "ok", autopause: "tbc" } }
  // Ajoutez votre montre ici : identifiant: { notes: "...", statut: { footpod: "ok", ... } }
},

// Ce que disent les sources, par identifiant Connect IQ et par fonction, SANS essai Trotalink.
// statut "ko" seulement si une source écrite (fabricant ou testeur) dit que c'est impossible ;
// sinon "tbc" ou rien (la note s'affiche sans changer le statut). Un essai (liste « montres ») passe
// toujours avant.
infosMontres: (function () {
  var ANT = { statut: "ko", niveau: "testeur",
    notes: "Footpod en ANT+ seulement (DC Rainmaker, 2015) : Trotalink n'a pas d'ANT+.", sources: [DCR_2015] };
  var ANT_DEDUIT = { statut: "tbc", niveau: "déduit",
    notes: "Génération d'avant 2018, probablement footpod ANT+ seulement : footpod Bluetooth peu probable. Déduction, sans source directe.",
    sources: [DCR_2018] };
  var FENIX5 = { statut: "tbc", niveau: "déduit",
    notes: "DC Rainmaker ne cite le footpod Bluetooth que pour la fēnix 5 Plus : probablement ANT+ seulement. Déduction, sans source directe.",
    sources: [DCR_2018] };
  var COUPURE = { niveau: "utilisateurs",
    notes: "Un utilisateur signale une coupure à 72–96 s de toute liaison Bluetooth Connect IQ avec un tapis FTMS sur cette montre : à surveiller pour le champ.",
    sources: ["https://forums.garmin.com/developer/connect-iq/f/discussion/447513/fenix-8-pro-and-fenix-e-ble-link-to-ftms-treadmill-drops-at-96-s-every-time-connect-iq-treadmill-stops"] };
  var FR165 = "https://www8.garmin.com/manuals-apac/webhelp/forerunner165series/EN-SG/GUID-3FE02F8C-CD4E-4F31-8D01-A094DA444826-1551.html";
  return {
    fr165: { footpod: { statut: "ko", niveau: "fabricant",
      notes: "Le manuel Garmin : capteurs Bluetooth seulement sur la version Music.", sources: [FR165] } },
    fr165m: { footpod: { niveau: "fabricant",
      notes: "Le manuel Garmin autorise les capteurs Bluetooth sur la version Music.", sources: [FR165] } },
    fr55: { footpod: { statut: "tbc", niveau: "fabricant et presse",
      notes: "Douteux : sources contradictoires (manuel titré « ANT+ »). À essayer avant de l'annoncer.",
      sources: ["https://static.garmin.com/pumac/forerunner55_OM_EN-SG.pdf",
                "https://www.pocket-lint.com/fr-fr/trackers-de-fitness/analyses/garmin/157696-avis-garmin-forerunner-55"] } },
    fr245: { footpod: { statut: "tbc", niveau: "fabricant (partiel)",
      notes: "Douteux sur la version non Music (un manuel Forerunner réserve les capteurs Bluetooth aux versions Music). À essayer.",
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
  { modele: "Forerunner 220 et autres montres d'avant 2018 sans Connect IQ", notes: "Footpod en ANT+ seulement (DC Rainmaker, 2015) : Trotalink n'a pas d'ANT+.",
    sources: [DCR_2015],
    statut: { footpod: "ko", hrbcast: "tbc", api: "ko", field: "ko", follow: "ko", autopause: "ko" } },
  { modele: "Bracelets vívosmart, vívofit", notes: "Pas de Connect IQ : le tapis ne peut pas suivre un entraînement.",
    statut: { footpod: "tbc", hrbcast: "tbc", api: "ko", field: "ko", follow: "ko", autopause: "tbc" } },
  { modele: "Montres Lily, vívomove, Bounce", notes: "Pas de Connect IQ ou pas de champ de données.",
    statut: { footpod: "tbc", hrbcast: "tbc", api: "ko", field: "ko", follow: "ko", autopause: "tbc" } }
]
};
