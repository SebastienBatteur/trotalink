## Matériel essayé

<!-- Une pull request par appareil, qui modifie docs/compat-data.js. Ça marche ou non : les deux sont utiles. -->

- Appareil : <!-- ex. Domyos T540C, ou Forerunner 965 (identifiant Connect IQ : fr965) -->
- Firmware de l'appareil : <!-- version du tapis ou de la montre, si connue -->
- Version de Trotalink : <!-- page du boîtier, Réglages → Entretien -->
- Date des essais :

## Conditions de sécurité (tapis)

- [ ] Clé de sécurité accrochée pendant tous les essais
- [ ] Vitesse maximale basse dans les réglages pour les premiers essais

## Résultats

<!-- Pour chaque fonction du tableau de docs/compatibilite.html : ok (confirmé), ko (infirmé) ou tbc (pas essayé).
     Tapis : découverte (0x1826, 0x2ACC, 0x2AD4), vitesse et FC (0x2ACD), commandes (Request Control, Start,
     vitesse, Stop, Pause), événements de la console (Status 0x02 à 0x05, 0xFF), reconnexion, alimentation USB.
     Inclinaison (facultatif, seulement pour la fonction Parcours) : bits du Feature 0x2ACC, plage 0x2AD5,
     consigne 0x03, Status 0x06 (inclinaison changée à la console).
     Montre : capteur de foulée, diffusion FC, champ « Etape tapis », suivi de l'entraînement, pause automatique.
     Champ : le fichier de votre modèle est dans le zip « toutes-montres » de la release ; s'il n'y est pas, ajoutez le
     modèle à garmin/stepfield/manifest.xml et recompilez. -->

| Fonction | Statut | Observation |
|---|---|---|
| | | |

## Comportement inattendu

<!-- Bande qui part seule, consigne ignorée, arrêt qui ne marche pas, déconnexions… Joindre l'extrait du
     Journal de la page ou de la console série, ou GARMIN\APPS\LOGS\STEPFIELD.TXT pour la montre. -->

## Licence

<!-- Cochez au moins une case. Les résultats d'essai sont versés au domaine public (CC0 1.0), sans accord
     de contribution ; si la demande modifie aussi du code ou de la documentation, il faut en plus
     accepter le CLA (CLA.md). Les données Decathlon de docs/compat-data.js restent sous CC-BY-4.0. -->

- [ ] Résultats d'essai seulement, sans code : je les verse au domaine public (CC0 1.0)
- [ ] J'accepte l'accord de contribution (CLA) Trotalink v1.0 ([CLA.md](../blob/main/CLA.md)) pour le code ou la documentation de cette demande
- Nom complet : <!-- obligatoire avec la case CLA (article 8.1 du CLA) -->
