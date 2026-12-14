# Les Heures creuses · Projet Unreal Engine 5.8

Module C++ `LesHeuresCreuses`. Le scénario reste la source de vérité dans `docs/histoire/`.

## Importer les données de l'histoire
1. Régénérer les CSV depuis la racine du dépôt (Python 3.11+) :
   `python -m tools.story_export.export` (écrit dans `story-data/`).
2. Copier `story-data/*.csv` dans `unreal/LesHeuresCreuses/Content/Data/`.
3. Dans le Content Browser, glisser chaque CSV et choisir la structure de ligne :
   `DT_Dialogues` → `LHCDialogueRow`, `DT_Chapters` → `LHCChapterRow`,
   `DT_Clues` → `LHCClueRow`, `DT_Decisions` → `LHCDecisionRow`,
   `DT_Places` → `LHCPlaceRow`, `DT_Relations` → `LHCRelationRow`, `DT_Missions` → `LHCMissionRow`.
   Pour mettre à jour : clic droit sur la Data Table, *Reimport*.

## Lancer les tests
Éditeur : *Tools > Session Frontend > Automation*, filtre `LesHeuresCreuses`.
Ligne de commande :
`UnrealEditor-Cmd.exe <chemin>\LesHeuresCreuses.uproject -ExecCmds="Automation RunTests LesHeuresCreuses; Quit" -unattended -nullrhi`

## Balade dans Londres (niveau `L_Londres`)
Le niveau est assemblé dans l'éditeur (fichier `.umap`, non généré par le code). Le jeu utilise déjà `ALHCGameMode` (`DefaultEngine.ini`).

### Mise en place automatique (recommandé)
Après compilation, éditeur ouvert : *Tools > Execute Python Script* → `Scripts/setup_londres.py`
(ou, éditeur fermé : `UnrealEditor-Cmd.exe <chemin>\LesHeuresCreuses.uproject -ExecutePythonScript="<chemin>\Scripts\setup_londres.py" -unattended`).
Le script télécharge d'abord Londres depuis OpenStreetMap (de Westminster à Rotherhithe, plus Deptford et Eltham ; environ 10 à 20 minutes, éditeur figé pendant ce temps, une seule fois : les blocs sont mis en cache dans `Content/Londres/_cache`, une relance reprend où elle s'est arrêtée ; fichiers ignorés par git), importe les 7 Data Tables dans `/Game/Data`, construit `L_Londres` (sol, 8 secteurs sur la vraie géographie, 8 cinématiques, départ à Blackfriars) et l'enregistre. Les tuiles de 500 m (bâtiments, rues, voies ferrées) se chargent autour du joueur pendant la marche ; Big Ben, Victoria Tower, London Eye, Tower Bridge, Shard, Gherkin et St Paul's sont modélisés en volumes et toujours visibles. Données © contributeurs OpenStreetMap (ODbL). Ensuite : **Play (Alt+P)**. Relançable à volonté. Les plugins Python sont activés dans le `.uproject` (l'éditeur proposera de redémarrer la première fois).

### Construire le niveau à la main (repli)
1. Importer `DT_Places` et `DT_Dialogues` dans `Content/Data/` (voir plus haut ; noms exacts `DT_Places`, `DT_Dialogues`).
2. *File > New Level > Basic*, enregistrer sous `Content/Maps/L_Londres`. Garder un sol (gros plan 3000 × 3000 m ou plusieurs cubes aplatis) et un **PlayerStart**.
3. Placer 8 **LHCSectorVolume** (Place Actors > chercher « LHCSectorVolume ») ; renseigner `PlaceId` et la position en mètres (X nord, Y est ; ×100 pour les unités Unreal) :

| PlaceId | Secteur | X (m) | Y (m) |
|---|---|---|---|
| P8 | Centre | 300 | 0 |
| P2 | Blackfriars | 120 | 0 |
| P3 | Southwark | -20 | 20 |
| P7 | Rive sud (Waterloo) | -20 | -180 |
| P4 | Bermondsey | -160 | 160 |
| P5 | Rotherhithe | -140 | 400 |
| P6 | Deptford | -320 | 300 |
| P1 | Eltham | -1000 | 700 |

4. Tamise : bande plate bleue entre X 30 et 70 m, Y -300..600 m, trois ponts (cubes) à Y -120, 40 et 220 m. Facultatif : cubes de repère par secteur.
5. Cinématiques : placer des **LHCCutsceneTrigger** (boîte ajustable) dans les secteurs, avec `SceneId` : D01 (P2), D02 (P3), D03 (P4), D07 (P7), D08 (P1), D09 (P5), D11 (P6), D14 (P8). Facultatif : un `CameraActor` dans `ShotCamera` pour un plan fixe.
6. *Project Settings > Maps & Modes* : Editor Startup Map et Game Default Map = `L_Londres`.

### Liste de contrôle du playtest
- ZQSD/WASD/flèches, souris, Maj = course ; manette : sticks + gâchette gauche.
- Entrer dans un secteur affiche le bandeau 4 s (nom + action lus dans `DT_Places`) ; bandeau rouge = identifiant absent de la table.
- Console (touche `²`) : `LHC.Goto p3` téléporte ; `LHC.Goto p9` affiche « Secteur inconnu ».
- Sauter dans la Tamise sous le niveau / sortir du sol : retour au dernier secteur visité.
- Traverser un déclencheur : bandes noires, locuteur + sous-titre ; Espace/Entrée/clic = suite, Tab = passer (Échap ferme la partie en PIE, mais passe en jeu packagé) ; une seule lecture par déclencheur.
- Vitesses réglables : *Project Settings > Game > Les Heures creuses - Balade*.
