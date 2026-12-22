# Sécurité

[English](SECURITY.md) · **Français**

## Signaler une faille

Ne publiez pas de faille dans une *issue* publique. Utilisez le signalement privé de GitHub :
onglet **Security → Report a vulnerability** du dépôt. Décrivez le problème, la version touchée
et, si possible, comment le reproduire. À défaut, écrivez à **contact@trotalink.com** (objet
« Trotalink — sécurité »). Retirez les données personnelles (mots de passe, noms de réseaux
Wi-Fi, adresses) des journaux joints. Le projet est maintenu bénévolement : une première réponse
est visée sous 14 jours, sans engagement.

Une date de publication est convenue avec vous avant la diffusion du correctif et de l'avis de
sécurité (GitHub Security Advisory). Vous êtes cité dans l'avis si vous le souhaitez.

Sont concernés en particulier : tout moyen de faire bouger la bande sans le code d'accès ou sans
l'alerte de 5 s, de contourner le plafond de vitesse, d'installer un firmware non voulu, ou de
lire le mot de passe du Wi-Fi de la maison.

Hors du champ : le firmware du tapis et de la montre (à signaler à Decathlon ou à Garmin), le SDK
Connect IQ, ESP-IDF et ses composants (à signaler à Espressif, sauf si Trotalink les utilise mal),
et les limites décrites plus bas comme connues (liaison montre non chiffrée, page en HTTP, flash
lisible par USB).

**Ne faites jamais d'essai d'une faille sur un tapis avec quelqu'un dessus**, et gardez la clé de
sécurité accrochée.

## Versions suivies

Seule la dernière version publiée (page *Releases*) reçoit des corrections.

## Ce que le boîtier protège, et ce qu'il ne protège pas

- **Page web** : servie en HTTP sur le réseau local seulement (point d'accès WPA2 « Trotalink »
  ou Wi-Fi de la maison). Protections : vérification de l'adresse demandée (contre le *DNS
  rebinding*), en-tête obligatoire sur toute action (contre les requêtes forgées par un autre site),
  en-têtes de sécurité (pas d'affichage dans le cadre d'un autre site, politique de contenu qui
  n'autorise que la carte, pas de *Referer*), code d'accès facultatif (8 caractères au moins,
  dérivé avec sel et 2000 itérations HMAC-SHA-256, 5 essais puis attente croissante, comparaison
  en temps constant).
- **Le code d'accès ne passe pas sur le réseau** : connexion par défi-réponse (défi aléatoire à
  usage unique, réponse HMAC calculée dans la page) ; un nouveau code est envoyé sous forme de clé
  dérivée, chiffrée par l'ancienne.
- **Chaque commande est signée** par une clé propre à l'appareil, calculée des deux côtés à la
  connexion et jamais envoyée : signature HMAC-SHA-256 de la méthode, du chemin, du corps et d'un
  compteur toujours croissant. Une commande capturée sur le réseau ne peut être ni rejouée ni
  modifiée. Les mots de passe Wi-Fi et le code montre saisis dans la page sont chiffrés par cette
  clé (sauf avant le premier code, sur le point d'accès seulement). Liste des appareils autorisés
  dans Réglages → Code d'accès, avec « Oublier » pour un téléphone perdu ou prêté ; un appareil qui
  n'a pas servi depuis 90 jours est oublié (compté sur l'horloge des appareils, le boîtier n'a pas
  d'heure), 6 au plus. Limites : quelqu'un qui écoute une connexion peut chercher un code court hors
  ligne (d'où les 8 caractères, plus c'est long, mieux c'est) ; la clé dérivée gardée par le relais
  suffit à se connecter (une copie de la flash vaut donc le code) ; la clé de l'appareil est gardée
  par le navigateur (stockage local de la page) ; l'état affiché et le STOP restent libres.
- **Sans code d'accès**, les commandes ne sont possibles que depuis le point d'accès. Sur le Wi-Fi
  de la maison, la page exige d'abord un code.
- **Mot de passe d'origine du point d'accès** : public et documenté, « changez-moi », le même pour
  tous les boîtiers flashés avec une version publiée (il se lirait de toute façon dans le fichier).
  **Tant qu'il n'a pas été changé, la page refuse toute commande** (sauf STOP et le changement de
  ce mot de passe), y compris le choix du premier code d'accès. Le nouveau mot de passe passe
  lui-même sur un réseau dont le mot de passe est public : changez-le dès la première utilisation,
  seul à portée. Le bouton BOOT du relais tenu 10 s remet le mot de passe d'origine (et bloque à
  nouveau les commandes). Il sert aussi de code pour la configuration du Wi-Fi par
  Bluetooth (mode ouvert seulement au premier démarrage, par le bouton BOOT du relais ou depuis la
  page).
- **Liaison montre → relais** (Bluetooth) : non chiffrée. Un « code montre » facultatif
  l'authentifie (défi aléatoire à chaque connexion, réponse HMAC-SHA-256) ; sans lui, une montre ou
  un appareil à portée peut envoyer des étapes (toujours soumises au plafond de vitesse et à
  l'alerte de 5 s). Un code court peut être retrouvé hors ligne par quelqu'un qui a enregistré un
  échange : la page en impose 8 au moins.
- **Mises à jour** : téléchargées depuis GitHub en HTTPS (certificat vérifié) ou envoyées depuis la
  page (code d'accès). Les images sont **signées** (RSA-3072 PSS, bloc Secure Boot V2 d'ESP-IDF) et
  chaque carte vérifie elle-même, à la fin de la réception et avant de la rendre démarrable, que la
  nouvelle image est signée par une **clé de confiance** : la clé du projet ou la **clé de secours**
  (gardée hors ligne, hors de la CI), dont les empreintes sont compilées dans le firmware, ou la clé
  de l'image qui tourne (versions de développement). La carte principale vérifie ce que le relais
  lui transmet : un relais compromis ne suffit pas. Une clé du projet perdue ou volée se remplace
  par une version signée avec la clé de secours qui ne fait plus confiance à l'ancienne.
  **Retour en arrière refusé** : une version publiée plus ancienne que celle qui tourne n'est pas
  installée (une version réparée ne peut pas être remplacée par celle qui avait la faille) ; pour
  revenir en arrière volontairement, flashez par USB.
  Signature des releases : la compilation de la CI ne voit jamais la clé ; un job séparé signe les
  images, seulement sur un tag de version et après approbation dans l'environnement GitHub
  protégé « release ». Actions GitHub fixées par empreinte de commit. Il n'y a ni secure boot
  matériel ni eFuse gravé : le flash par USB reste libre (accès physique), et une carte flashée
  avec une image signée par une autre clé (ou non signée) n'accepte que les mises à jour signées
  par une clé de confiance. Les versions antérieures à la signature acceptent encore n'importe
  quelle image : installez une version signée.
- **Flash non chiffrée** : quelqu'un qui a la carte en main et un câble USB peut copier sa mémoire
  en quelques secondes et y lire le mot de passe du Wi-Fi de la maison et celui du point d'accès,
  le code montre et les clés d'appairage de la montre, et retrouver hors ligne un code d'accès court.
  Choix assumé : le chiffrement de la flash grave des eFuses de façon irréversible et empêcherait
  d'installer sa propre version, et sans secure boot un chiffrement de la seule NVS se contourne
  en flashant un firmware qui la lit. **Avant de donner, vendre, renvoyer ou jeter un boîtier :
  Réglages → Entretien → Remise à zéro complète** (ou commande `usine` sur la console de la carte
  principale) : efface la NVS des deux cartes (codes, Wi-Fi, réglages, parcours, appairages) en
  gardant le firmware. Carte isolée ou injoignable : `esptool --chip esp32c3 -p COMx erase-region
  0x9000 0x6000` efface la même zone ; sur le relais, ajoutez `erase-region 0x3E0000 0x20000` (journal des séances). Ne réutilisez pas ailleurs le code d'accès ; si possible,
  mettez le boîtier sur un Wi-Fi invité.
- **Fichier de sauvegarde** (Entretien → Sauvegarder / restaurer) : il contient les mots de passe du
  Wi-Fi et du point d'accès, le code montre et de quoi se connecter avec le code d'accès. Il est
  chiffré dans la page par une phrase de passe que le boîtier ne voit jamais ; sa solidité dépend
  d'elle (20 000 tours de dérivation seulement, la page n'a pas de cryptographie native en HTTP) :
  choisissez une phrase longue, rangez le fichier comme un mot de passe.
- **STOP** et la lecture de l'état restent toujours accessibles, volontairement. La lecture comprend
  les profils des montres (nom, limite, FC et vitesses apprises) : toute personne sur le même réseau
  peut les voir. Les modifier demande le code d'accès. **Tant qu'aucun code n'est choisi**, tout appareil
  connecté au point d'accès peut les modifier, comme les autres réglages : choisissez un code.
- **La sécurité de la bande** ne dépend jamais du relais ni de la page : plafond de vitesse,
  alerte avant toute hausse de 0,5 km/h ou plus, suspension au moindre geste à la console. La clé de sécurité du
  tapis reste la protection ultime : gardez-la toujours accrochée.