# Balade libre dans Londres : prototype jouable · Design

*Version courte. Statut : approuvé (2026-12-14).*

## Intention
Pouvoir se promener librement dans un Londres en volumes simples, à la troisième personne, pour **sentir la structure du monde** (distances, enchaînement des quartiers, rythme des trajets) avant d'investir dans de vrais décors. Ce n'est pas encore le jeu : il n'y a ni dialogue, ni enquête, ni choix.

Le dossier scénaristique décrit huit secteurs récurrents et des trajets « elliptiques » (la ville se vit en allers-retours émotionnels plus qu'en cartographie exacte). Le prototype doit dire si cette géographie fonctionne en marchant.

## Objectifs
- Contrôler Gabriel à la troisième personne : marche, course, caméra à l'épaule.
- Un seul niveau continu (aucun écran de chargement) contenant les huit secteurs de `DT_Places`, reliés par des rues.
- En entrant dans un secteur : son nom et son « action qui n'existe qu'ici » s'affichent, lus dans `DT_Places` (pas de texte écrit en dur dans le niveau).
- Un point de repère visible par secteur (volume ou panneau en volumes simples).
- Un saut de debug vers n'importe quel secteur.

## Hors périmètre (v1)
Dialogues, indices, décisions, missions, véhicule, transports en commun, textures et assets finaux, intérieurs, PNJ, son, jour/nuit, carte réelle de Londres, Eltham/lycée/maison au bord de l'eau en tant que décors travaillés (voir plus bas).

## Anti-objectifs
Un prototype beau mais dont on ne sait plus lire les distances. Un niveau dont les distances ne se règlent qu'en déplaçant des dizaines d'objets à la main. Des noms de lieux ou des textes du scénario recopiés dans le niveau, qui divergeraient de `DT_Places`.

## Approches envisagées
| | Principe | Avantages | Limites |
|---|---|---|---|
| **A · Niveau unique en volumes simples** (retenue) | Un niveau persistant, blocs gris, huit secteurs placés à la main, réglages de vitesse et de distance en constantes | Rapide, itérable, aucune dépendance externe, répond à la question « le rythme marche-t-il ? » | Aucune vraie géographie, pas de beauté |
| B · Carte réelle (données de villes 3D en ligne) | Londres réelle importée dans Unreal | Géographie exacte | Dépendance réseau et licence, énorme, intérieurs fictifs de toute façon, hors de portée d'un prototype |
| C · Un niveau par secteur avec chargements | Huit petits niveaux et des écrans de chargement | Simple à construire | Casse la balade libre, qui est le but |

Choix : **A**, retenue par vous (« oui » à la proposition de design).

## Design retenu

### Le monde
Un niveau persistant. Géographie schématique, nord en haut (échelle compressée) :

```
                 Centre (P8)
                     │
              Blackfriars (P2)
          ═══════ Tamise ═══════   (3 ponts)
   Rive sud/Waterloo (P7)   Southwark (P3)
                         Bermondsey (P4)   Rotherhithe (P5)
                                Deptford (P6)
                                      ╲  (long trajet)
                                       Eltham (P1)
```

- Un secteur = un petit quartier de blocs gris (≈ 150 m de côté), un repère haut et reconnaissable, et un volume de déclenchement.
- Distances entre secteurs voisins : 1 à 3 minutes à pied. Eltham est volontairement isolé, à plusieurs minutes de marche, pour tester le ressenti d'un trajet long.
- La Tamise est un obstacle (volume bloquant) franchissable uniquement par des ponts.
- Les huit secteurs correspondent aux lignes `P1` à `P8` de `DT_Places` (Eltham, Blackfriars, Southwark, Bermondsey, Rotherhithe, Deptford, Rive sud, Centre).

### Le joueur
Gabriel, mannequin neutre, troisième personne, caméra à l'épaule. Marche lente par défaut, course à la demande. Vitesses et distances sont des constantes réglables (valeurs de départ proposées : marche 200 cm/s, course 450 cm/s), pas du code dispersé.

### Lecture des données
Au démarrage, le jeu lit `DT_Places`. Un `AActor` de secteur porte un identifiant (`P1`…`P8`) ; à l'entrée de son volume, le HUD affiche le nom du secteur et son action unique, trouvés dans la table. Si la ligne manque, le HUD l'indique en rouge (erreur visible, pas silencieuse).

### Outils de test
- Commande console `LHC.Goto <P1..P8>` : téléporte Gabriel au secteur.
- HUD de debug minimal (secteur courant, vitesse, temps passé dans le niveau).
- Liste de contrôle de playtest dans le README : combien de temps de Deptford à Blackfriars, d'Eltham au reste, quel secteur paraît trop loin ou trop proche.

## Contraintes
Unreal 5.8, module C++ existant `LesHeuresCreuses`. Données issues de `DT_Places` (importée depuis `story-data/DT_Places.csv`). Les tests d'automatisation Unreal passent sur le poste de l'équipe : pas d'Unreal dans le conteneur cloud. Branches : `feature/...` vers `develop`.

## Mes choix (à corriger si besoin)
- HUD en C++ (`AHUD`, texte simple) plutôt qu'en UMG : moins de configuration dans l'éditeur.
- Le niveau est construit dans l'éditeur par vous ou par une « carte de niveau » décrite en données ; la construction à la main dans l'éditeur reste la méthode par défaut, car je ne peux pas piloter l'éditeur. Je livre donc le code (personnage, caméra, secteurs, HUD, commande) et un niveau de base à compléter ensemble.
- Eltham, le lycée en France et la maison au bord de l'eau : Eltham est un secteur du niveau ; les deux décors hors Londres sont reportés.

## Reste au constructeur
Positions exactes des huit secteurs, forme des ponts, réglage fin des constantes de vitesse, apparence des repères, noms des acteurs et des fichiers.


## Addendum — cinématiques (demande du 2026-12-14)

Les dialogues, d'abord hors périmètre, entrent dans cette fonctionnalité sous forme de cinématiques pilotées par le code : un déclencheur dans un secteur joue une scène de `DT_Dialogues` (bandes noires, locuteur, sous-titre, caméra de plan facultative). Choix : pas de Level Sequence (non fabricable hors éditeur), lecture au rythme de la lecture (≈ 15 caractères/s, 2,5–12 s), avancer = Espace/Entrée/clic, passer = Échap. Scènes placées : D01 P2, D02 P3, D03 P4, D07 P7, D08 P1, D09 P5, D11 P6, D14 P8 (mon choix, modifiable en déplaçant les déclencheurs). Hors périmètre : voix, animation des personnages, choix de dialogue interactifs.


## Addendum — Londres réel (demande du 2026-12-14)

Le plan stylisé (secteurs à 1 km, Tamise en bande, ponts) est remplacé par la géographie réelle : les huit secteurs sont placés par latitude/longitude (`tools/london_data/sectors.py`, origine Blackfriars), des volumes de 1 km de côté. Bâtiments (hauteur réelle ou 9 m par défaut), rues et Tamise (ruban de 250 m) viennent d'OpenStreetMap (© contributeurs OpenStreetMap, licence ODbL), téléchargés sur le poste de développement par `Scripts/setup_londres.py` dans `Content/Londres/*.json` (ignorés par git) et construits au lancement du jeu (`ALHCDistrict`). Chaque secteur est un carré de 800 m de côté ; hors de ces carrés, il n'y a que le sol nu. Le fleuve est visuel (non bloquant) dans ce prototype ; les ponts ne sont pas modélisés à part. Choix de positions (mes appels) : Eltham 51.4528/0.0520, Blackfriars 51.5120/-0.1045, Southwark 51.5045/-0.0865, Bermondsey 51.4979/-0.0637, Rotherhithe 51.5010/-0.0520, Deptford 51.4793/-0.0263, Waterloo 51.5031/-0.1132, Centre (Strand) 51.5110/-0.1200. Les distances sont réelles (Blackfriars-Eltham ≈ 13 km) : `LHC.Goto` sert à s'y rendre. Départ à Blackfriars.

### Précision (même jour) : ville continue et monuments
Les carrés de 800 m par secteur ne couvraient pas les monuments. Les données sont désormais une zone continue (Westminster–Rotherhithe, 51.488/-0.138 à 51.522/-0.040) plus deux carrés de 1,2 km à Deptford et Eltham, découpée en tuiles de 500 m chargées autour du joueur (rayon de 2 tuiles, une tuile par quart de seconde). Les ponts sont les rues OpenStreetMap qui franchissent le fleuve (plates, sans structure). Sept monuments sont modélisés en volumes simples à leur position réelle (`tools/london_data/landmarks.py`) : Elizabeth Tower, Victoria Tower, London Eye, Tower Bridge, Shard, Gherkin, St Paul's. Hors périmètre : intérieurs, textures, relations OpenStreetMap (grands bâtiments à cour), relief, véhicules.
