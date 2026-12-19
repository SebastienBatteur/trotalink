// Fabriqué par tools/langues.py : modifier docs/compat-data.js et traductions/nl/site.json
// Compatibilité du matériel avec Trotalink — le fichier à modifier dans une pull request.
//
// Statuts : "ok" = confirmé : essayé AVEC TROTALINK, ça marche (seulement dans ce cas) ;
//           "ko" = infirmé : essayé et ça ne marche pas, ou impossible d'après une source écrite ;
//           "tbc" = à confirmer (pas encore essayé, même si une source le laisse penser) ;
//           "nt" = non testable (rien ne permet de le provoquer pendant un essai, ex. 0xFF).
// La page affiche aussi ‘Probable’: statut calculé (pas à saisir) pour le champ de données d'une
// montre du même niveau d'API Connect IQ qu'une montre où il est confirmé. Jamais pour le footpod.
// Pour un essai : mettez le statut, et dans "notes" ce que vous avez vu (version du firmware
// Trotalink, date). Le modèle de pull request ‘matériel’ rappelle quoi vérifier.
// La liste des montres et leurs API vient du SDK Connect IQ (docs/compat-montres.js, généré
// par tools/ciq_compat.py) : ne le modifiez pas, notez les essais et les sources ici.
//
// Ce qui ne vient pas d'un essai porte un niveau de source ("niveau") et ses adresses ("sources",
// https:// seulement) : "fabricant" (manuel, page d'aide), "testeur" (DC Rainmaker, the5krunner…),
// "QZ" (liste de compatibilité de qdomyos-zwift), "utilisateurs" (forums), "déduit" (même
// génération ou même plateforme, sans source directe : jamais présenté comme un fait).
// Sources : recherche du 2026-12-15.

// Comparatifs ‘tapis compatibles Zwift’ consultés le 2026-12-15 (sources de presse, non vérifiées).
var COMPARATIFS = ["https://zwift.run/zwift-compatible-treadmills", "https://homegear360.com/best-zwift-compatible-treadmills/",
  "https://www.myactivetribe.com/zwift-for-running/", "https://www.treadmill.run/what-treadmills-come-with-bluetooth/"];
var QZ = "https://github.com/cagnulein/qdomyos-zwift/wiki/Equipment-Compatibility";
var DCR_2015 = "https://www.dcrainmaker.com/2015/04/garmin-vivoactive-depth-review.html/comment-page-2";
var DCR_2018 = "https://www.dcrainmaker.com/2018/10/garmin-instinct-review.html";

window.TL_COMPAT = {

// ---------------------------------------------------------------- Tapis
// Tout ce que Trotalink utilise du protocole Bluetooth FTMS (Fitness Machine Service 1.0).
tapisFonctions: [
  { id: "svc",     groupe: "Vinden", nom: "FTMS-service 0x1826 aangekondigd",
    detail: "De loopband wordt gevonden via deze service (zijn naam wordt niet gebruikt). Slechts één verbinding tegelijk: sluit de apps van het merk, Kinomap, Zwift…" },
  { id: "feature", groupe: "Vinden", nom: "Fitness Machine Feature 0x2ACC (lezen)",
    detail: "Functies die de loopband aankondigt." },
  { id: "range",   groupe: "Vinden", nom: "Supported Speed Range 0x2AD4 (lezen)",
    detail: "Min. en max. snelheid en stapgrootte. De snelheidslimiet van het kastje gaat nooit boven het gelezen maximum." },
  { id: "speed",   groupe: "Metingen", nom: "Treadmill Data 0x2ACD: huidige snelheid",
    detail: "Meldingen (de T900D stuurt er 4 per seconde). Gebruikt voor de footpod van het horloge en de grafieken." },
  { id: "hr",      groupe: "Metingen", nom: "Treadmill Data 0x2ACD: hartslag",
    detail: "Optioneel: de HS komt in de eerste plaats van het horloge. 0 = geen meting." },
  { id: "ctrl",    groupe: "Bediening (Control Point 0x2AD9)", nom: "Request Control 0x00",
    detail: "Besturing overnemen voor elke opdracht; antwoord 0x80 verwacht (indicatie)." },
  { id: "start",   groupe: "Bediening (Control Point 0x2AD9)", nom: "Start / Resume 0x07",
    detail: "Start de band (op de T900D is een snelheidsopdracht alleen niet genoeg om hem te laten lopen)." },
  { id: "setspd",  groupe: "Bediening (Control Point 0x2AD9)", nom: "Set Target Speed 0x02",
    detail: "Snelheidsopdracht in 0,01 km/h." },
  { id: "stop",    groupe: "Bediening (Control Point 0x2AD9)", nom: "Stop 0x08 (parameter 1)",
    detail: "STOP op de pagina, BOOT-knop, einde van de sessie." },
  { id: "pause",   groupe: "Bediening (Control Point 0x2AD9)", nom: "Pauze 0x08 (parameter 2)",
    detail: "Timer van het horloge gestopt of gepauzeerd." },
  { id: "stUser",  groupe: "Gebeurtenissen (Machine Status 0x2ADA)", nom: "0x02 stop of pauze op de console",
    detail: "Het kastje onderbreekt zijn bediening." },
  { id: "stKey",   groupe: "Gebeurtenissen (Machine Status 0x2ADA)", nom: "0x03 veiligheidssleutel weggehaald",
    detail: "Het kastje onderbreekt zijn bediening." },
  { id: "stStart", groupe: "Gebeurtenissen (Machine Status 0x2ADA)", nom: "0x04 start op de console",
    detail: "Hiermee kun je een onderbroken sessie hervatten vanaf de console." },
  { id: "stSpeed", groupe: "Gebeurtenissen (Machine Status 0x2ADA)", nom: "0x05 snelheidsopdracht",
    detail: "Toetsen ‘+’ / ‘−’ van de console. De T900D stuurt ook onze eigen opdrachten terug: het kastje herkent die echo." },
  { id: "stLost",  groupe: "Gebeurtenissen (Machine Status 0x2ADA)", nom: "0xFF besturing verloren",
    detail: "Het kastje onderbreekt zijn bediening en vraagt de besturing opnieuw aan." },
  { id: "incFeat",  groupe: "Helling (optioneel: functie Parcours)", nom: "Fitness Machine Feature: bit 3 helling, doel bit 1 hellingopdracht",
    detail: "Zonder deze bits wordt het parcours gevolgd zonder helling. De rest van Trotalink gebruikt ze niet." },
  { id: "incRange", groupe: "Helling (optioneel: functie Parcours)", nom: "Supported Inclination Range 0x2AD5 (lezen)",
    detail: "Min. en max. helling (sint16) en stapgrootte (uint16), in 0,1 %. Ontbreekt deze: 0 % als laagste waarde." },
  { id: "setinc",   groupe: "Helling (optioneel: functie Parcours)", nom: "Set Target Inclination 0x03",
    detail: "Hellingopdracht (sint16, 0,1 %) volgens het GPX-profiel. Geweigerd door de loopband: parcours zonder helling." },
  { id: "stIncl",   groupe: "Helling (optioneel: functie Parcours)", nom: "Machine Status 0x06 hellingopdracht",
    detail: "Echo van onze opdrachten herkend (zelfde waarde, minder dan 3 s); een andere waarde = handeling op de console, de helling wordt onderbroken." },
  { id: "reco",    groupe: "Overig", nom: "Opnieuw verbinden na een onderbreking",
    detail: "Bij het opnieuw verbinden wordt geen enkele opdracht opnieuw verzonden." },
  { id: "usb",     groupe: "Overig", nom: "Voeding via de USB-poort van de console",
    detail: "Genoeg stroom voor beide kaarten, zonder onderbreking zolang de loopband aanstaat." }
],

tapis: [
  { modele: "Domyos T900D", marque: "Decathlon",
    notes: "Referentieloopband. Gelezen snelheid: 1 tot 18 km/h, stapgrootte 0,1. Gelezen helling: 0 tot 10 %, stapgrootte 0,5. Tests van 2026-12-13 tot 2026-12-19. Sleutel weggehaald terwijl de band stilstaat: de loopband stuurt niets; terwijl de band draait, komt de gebeurtenis aan.",
    statut: { svc: "ok", feature: "ok", range: "ok", speed: "ok", hr: "ok", ctrl: "ok", start: "ok",
              setspd: "ok", stop: "ok", pause: "ok", stUser: "ok", stKey: "ok", stStart: "ok",
              stSpeed: "ok", stLost: "nt", incFeat: "ok", incRange: "ok", setinc: "ok", stIncl: "ok",
              reco: "ok", usb: "ok" } }
  // Ajoutez votre tapis ici (copiez le bloc ci-dessus).
],

// Tapis jamais essayés avec Trotalink, classés par ce que les sources disent du PILOTAGE.
// Trotalink ne parle que le FTMS : il lui faut un tapis qui diffuse ses données FTMS ET accepte
// les consignes FTMS d'une app tierce (Control Point). ‘Compatible Zwift’ ne garantit que les
// données. Un tapis piloté par QZ (qdomyos-zwift) avec un protocole propre à la marque ne suffit pas.
// Un tapis essayé passe dans la liste ‘tapis’ ci-dessus.
// pilotage : "ftms"     = consignes FTMS acceptées d'après la source (candidats) ;
//            "inconnu"  = données FTMS, pilotage par une app tierce non documenté ;
//            "certifie" = pilotage réservé aux apps certifiées par la marque ;
//            "donnees"  = données seulement, pas de pilotage ;
//            "proprio"  = pilotage par un protocole propre à la marque (QZ) : non pris en charge ;
//            "aucun"    = pas de FTMS.
tapisAnnonces: [
  { marque: "NoblePro", modeles: "Elite / Connect (E8s, E8ix, E10i…)", pilotage: "ftms", niveau: "fabrikant",
    notes: "De fabrikant beschrijft FTMS-besturing door een app (slechts één sturende app tegelijk; Runna stuurt snelheid en helling). Gebruikers melden ongewenste starts door Zwift.",
    sources: ["https://www.noble-pro.com/third-party-apps/what-is-ftms/", "https://www.noble-pro.com/third-party-apps/runna-and-noblepro/",
              "https://forums.zwift.com/t/zwift-keeps-starting-my-treadmill-on-ios-noblepro-treadmill/343050"] },
  { marque: "Wahoo", modeles: "KICKR RUN", pilotage: "ftms", niveau: "fabrikant",
    notes: "Snelheid via de Wahoo-app en ‘andere apps’; helling via Zwift sinds september 2024. Zwift geeft de bediening terug zodra je de hendels aanraakt.",
    sources: ["https://support.wahoofitness.com/hc/en-us/articles/37692407781010-Use-a-KICKR-RUN", "https://zwiftinsider.com/incline-control"] },
  { marque: "Horizon Fitness", modeles: "7.0AT-03, 7.4AT-02, 7.8AT-02 (Studio Series 2020), Paragon X", pilotage: "ftms", niveau: "fabrikant (gedeeltelijk) en QZ",
    notes: "De revisie is belangrijk (-02, -03): kijk op het typeplaatje van de loopband. Sommige modellen gebruiken ook een eigen protocol (frames 55 aa).",
    sources: ["https://help.horizonfitness.com/hc/en-us/articles/47019935062036",
              "https://support.horizonfitness.com/hc/en-us/articles/4403493733901-How-Do-I-connect-to-Zwift-or-Peloton-Using-Bluetooth-FTMS-or-a-Bluetooth-Heart-Rate-Strap", QZ] },

  { marque: "Domyos (Decathlon)", modeles: "Run100E, W900, Initial Run, RUN500, Compact Run100, Challenge Run", pilotage: "onbekend", niveau: "fabrikant (gegevens) en pers",
    notes: "Decathlon documenteert de FTMS-gegevens, niet de besturing. Zelfde familie als de T900D: eerste kandidaten voor een test. Op de RUN500 zou Zwift de helling niet kunnen bedienen (pers).",
    sources: ["https://github.com/Decathlon/domyos-developers", "https://marchons.com/tapis-de-marche/tapis-de-course-domyos-challenge-run/",
              "https://marchons.com/tapis-de-marche/tapis-de-course-domyos-run500/", "https://sportdinterieur.fr/tests-avis/domyos-run100/"] },
  { marque: "Sole", modeles: "Huidige modellen (F65, F80…)", pilotage: "onbekend", niveau: "fabrikant (gegevens) en gebruikers",
    notes: "De fabrikant vermeldt bluetooth FTMS op zijn huidige modellen. Bij de F80 beschrijven gebruikers een ‘vergrendelde’ firmware, die alleen door QZ wordt gestuurd.",
    sources: ["https://www.soletreadmills.com/blogs/news/3-best-treadmills-to-use-with-zwift-in-2026",
              "https://forums.zwift.com/t/sole-f80-treadmill-speed-incline-support/599737"] },
  { marque: "3G Cardio", modeles: "Elite Runner, Pro Runner X", pilotage: "onbekend", niveau: "fabrikant (marketing)",
    notes: "‘FreeSync FTMS’; de fabrikant verwijst naar QZ om de snelheid te bedienen.",
    sources: ["https://www.3gcardio.com/can-ftms-bluetooth-actually-control-your-treadmill-speed-app-limitations-how-qz-fitness-changes-everything"] },
  { marque: "Spirit Fitness", modeles: "XT385", pilotage: "onbekend", niveau: "QZ",
    notes: "De QZ-lijst vermeldt dat snelheid en helling worden gestuurd, maar niet of dat via FTMS of via een eigen protocol gebeurt.",
    sources: [QZ].concat(COMPARATIFS) },
  { marque: "Schwinn", modeles: "810, 815", pilotage: "onbekend", niveau: "pers",
    notes: "Genoemd als ‘compatibel met Zwift’: gegevens, besturing niet gedocumenteerd.", sources: COMPARATIFS },
  { marque: "Xterra", modeles: "TRX2500", pilotage: "onbekend", niveau: "pers",
    notes: "Genoemd als ‘compatibel met Zwift’: gegevens, besturing niet gedocumenteerd.", sources: COMPARATIFS },

  { marque: "Technogym", modeles: "Run, MyRun", pilotage: "certifie", niveau: "tester en gebruikers",
    notes: "FTMS-gegevens; besturing alleen voor apps die door Technogym zijn gecertificeerd (QZ op iOS werkt volgens gebruikers). Slechts één verbinding, geen ANT+.",
    sources: ["https://dcrainmaker.com/2023/10/technogym-treadmill-review.html",
              "https://forums.garmin.com/sports-fitness/running-multisport/f/forerunner-955-series/399699/control-technogym-myrun-with-955"] },

  { marque: "Bowflex", modeles: "BXT216, T6, Treadmill 10", pilotage: "donnees", niveau: "QZ en pers",
    notes: "Snelheid wordt uitgezonden, geen bediening.", sources: [QZ].concat(COMPARATIFS) },
  { marque: "Life Fitness", modeles: "T5", pilotage: "donnees", niveau: "QZ", sources: [QZ] },
  { marque: "Octane", modeles: "ZR7, ZR8", pilotage: "donnees", niveau: "QZ", sources: [QZ] },
  { marque: "Nautilus", modeles: "T618", pilotage: "donnees", niveau: "QZ", sources: [QZ] },
  { marque: "ProForm", modeles: "Sport 7.0C", pilotage: "donnees", niveau: "QZ", sources: [QZ] },
  { marque: "Echelon", modeles: "Stride", pilotage: "donnees", niveau: "QZ",
    notes: "Eigen protocol van het merk; volgens de QZ-lijst niet te sturen.", sources: [QZ] },
  { marque: "Assault Fitness", modeles: "Gemotoriseerde loopbanden met bluetoothconsole", pilotage: "donnees", niveau: "app van derden (Runna)",
    notes: "Ze ‘ontvangen de opdrachten niet’, volgens de hulppagina van Runna.",
    sources: ["https://support.runna.com/en/articles/18489877-how-to-record-a-treadmill-workout"] },

  { marque: "Domyos (oudere)", modeles: "T540C, T900C, Intense Run, Incline Run", pilotage: "proprio", niveau: "QZ (protocol afgeleid)",
    notes: "Gestuurd door QZ, waarschijnlijk met het oude Domyos-protocol (frames f0): Trotalink ondersteunt dat niet.", sources: [QZ] },
  { marque: "Kingsmith / WalkingPad", modeles: "R1 Pro, R2, X21, K12", pilotage: "proprio", niveau: "QZ",
    notes: "Kingsmith-protocol.", sources: [QZ, "https://github.com/ph4r05/ph4-walkingpad"] },
  { marque: "Fitshow-consoles", modeles: "Sportstech F37, Muscle Squad P300…", pilotage: "proprio", niveau: "QZ en gebruikers",
    notes: "Fitshow-protocol, gebruikt door veel merken.",
    sources: [QZ, "https://forums.zwift.com/t/sportstech-f37-fitshow-console-incline-never-returns-to-0-in-zwift-so-elevation-keeps-climbing/672288"] },
  { marque: "NordicTrack / ProForm (iFit)", modeles: "Elite 900, S25i, S30, T6.5S, X11i, 1750 (2022)…", pilotage: "proprio", niveau: "QZ",
    notes: "Standaard geen FTMS: QZ werkt via een app die op de console is geïnstalleerd. Enige denkbare weg voor Trotalink: NordicFTMS op de console (geprivilegieerde modus, risico voor de garantie), dat de loopband via FTMS aanbiedt. Niet getest.",
    sources: [QZ, "https://powertread-fit.pages.dev/support/nordictrack"] },

  { marque: "Horizon Fitness", modeles: "T303", pilotage: "aucun", niveau: "fabrikant",
    notes: "Geen FTMS.",
    sources: ["https://help.horizonfitness.com/hc/en-us/articles/47020136016276-How-Do-I-connect-to-Zwift-or-Peloton-Using-Bluetooth-FTMS-or-a-Bluetooth-Heart-Rate-Strap"] }
],

// ---------------------------------------------------------------- Montres Garmin
// Fonctions de la montre utilisées par Trotalink.
montreFonctions: [
  { id: "footpod", nom: "Bluetooth-voetsensor",
    detail: "Running Speed and Cadence 0x1814: ‘Trotalink’ koppelen (Sensoren → Voeg toe → Voetsensor), tempo, afstand en cadans in de activiteit Loopband. Een horloge dat de footpod alleen via ANT+ aanvaardt, zal het kastje nooit zien (de ESP32-C3 heeft geen ANT+-radio)." },
  { id: "hrbcast", nom: "Delen van de HS",
    detail: "Heart Rate 0x180D gelezen via de verbinding van de footpod (Instellingen van de activiteit → Deel hartslag). Nodig om op HS te sturen." },
  { id: "api", nom: "Connect IQ-API's van het veld",
    detail: "Gecontroleerd in de SDK: gegevensveld, Connect IQ 3.2 of hoger, BluetoothLowEnergy, Activity.getCurrentWorkoutStep / getNextWorkoutStep, Cryptography (horlogecode), UserProfile.getHeartRateZones." },
  { id: "field", nom: "Veld ‘Etape tapis’ op het horloge",
    detail: "Het veld is geïnstalleerd, maakt verbinding met het relais en stuurt de stappen. Het moet voor het model gecompileerd zijn (kant-en-klare bestanden in elke versie voor Connect IQ 5.2 of hoger)." },
  { id: "follow", nom: "De loopband volgt de training",
    detail: "Start met de timer, tempo- en HS-doelen, pauze, einde van de training." },
  { id: "autopause", nom: "Automatische pauze",
    detail: "De activiteit pauzeert als de band stopt (de footpod stuurt 0)." }
],

// Essais réels, par identifiant Connect IQ (colonne ‘id’ de la liste).
// "api" n'est pas à remplir : il est calculé depuis le SDK.
montres: {
  epix2pro47mm: {
    notes: "Referentiehorloge. Tests van 2026-12-13 tot 2026-12-18: footpod, HS, veld en een volledige training gevolgd (tempo, HS, pauze met de timer). Automatische pauze: werkt buiten een training, trad niet in werking tijdens een gestructureerde training.",
    statut: { footpod: "ok", hrbcast: "ok", field: "ok", follow: "ok", autopause: "tbc" } }
  // Ajoutez votre montre ici : identifiant: { notes: "...", statut: { footpod: "ok", ... } }
},

// Ce que disent les sources, par identifiant Connect IQ et par fonction, SANS essai Trotalink.
// statut "ko" seulement si une source écrite (fabricant ou testeur) dit que c'est impossible ;
// sinon "tbc" ou rien (la note s'affiche sans changer le statut). Un essai (liste ‘montres’) passe
// toujours avant.
infosMontres: (function () {
  var ANT = { statut: "ko", niveau: "tester",
    notes: "Footpod alleen via ANT+ (DC Rainmaker, 2015): Trotalink heeft geen ANT+.", sources: [DCR_2015] };
  var ANT_DEDUIT = { statut: "tbc", niveau: "afgeleid",
    notes: "Generatie van voor 2018, waarschijnlijk alleen footpod via ANT+: bluetooth-footpod onwaarschijnlijk. Afleiding, zonder directe bron.",
    sources: [DCR_2018] };
  var FENIX5 = { statut: "tbc", niveau: "afgeleid",
    notes: "DC Rainmaker noemt de bluetooth-footpod alleen voor de fēnix 5 Plus: waarschijnlijk alleen ANT+. Afleiding, zonder directe bron.",
    sources: [DCR_2018] };
  var COUPURE = { niveau: "gebruikers",
    notes: "Een gebruiker meldt dat elke Connect IQ-bluetoothverbinding met een FTMS-loopband op dit horloge na 72–96 s wegvalt: in de gaten te houden voor het veld.",
    sources: ["https://forums.garmin.com/developer/connect-iq/f/discussion/447513/fenix-8-pro-and-fenix-e-ble-link-to-ftms-treadmill-drops-at-96-s-every-time-connect-iq-treadmill-stops"] };
  var FR165 = "https://www8.garmin.com/manuals-apac/webhelp/forerunner165series/EN-SG/GUID-3FE02F8C-CD4E-4F31-8D01-A094DA444826-1551.html";
  return {
    fr165: { footpod: { statut: "ko", niveau: "fabrikant",
      notes: "Volgens de Garmin-handleiding: bluetoothsensoren alleen op de Music-versie.", sources: [FR165] } },
    fr165m: { footpod: { niveau: "fabrikant",
      notes: "Volgens de Garmin-handleiding zijn bluetoothsensoren toegestaan op de Music-versie.", sources: [FR165] } },
    fr55: { footpod: { statut: "tbc", niveau: "fabrikant en pers",
      notes: "Twijfelachtig: tegenstrijdige bronnen (handleiding met ‘ANT+’ in de titel). Eerst testen voordat we het vermelden.",
      sources: ["https://static.garmin.com/pumac/forerunner55_OM_EN-SG.pdf",
                "https://www.pocket-lint.com/fr-fr/trackers-de-fitness/analyses/garmin/157696-avis-garmin-forerunner-55"] } },
    fr245: { footpod: { statut: "tbc", niveau: "fabrikant (gedeeltelijk)",
      notes: "Twijfelachtig op de versie zonder Music (een Forerunner-handleiding beperkt bluetoothsensoren tot de Music-versies). Te testen.",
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
  { modele: "Forerunner 220 en andere horloges van voor 2018 zonder Connect IQ", notes: "Footpod alleen via ANT+ (DC Rainmaker, 2015): Trotalink heeft geen ANT+.",
    sources: [DCR_2015],
    statut: { footpod: "ko", hrbcast: "tbc", api: "ko", field: "ko", follow: "ko", autopause: "ko" } },
  { modele: "Armbanden vívosmart, vívofit", notes: "Geen Connect IQ: de loopband kan geen training volgen.",
    statut: { footpod: "tbc", hrbcast: "tbc", api: "ko", field: "ko", follow: "ko", autopause: "tbc" } },
  { modele: "Horloges Lily, vívomove, Bounce", notes: "Geen Connect IQ of geen gegevensveld.",
    statut: { footpod: "tbc", hrbcast: "tbc", api: "ko", field: "ko", follow: "ko", autopause: "tbc" } }
]
};
