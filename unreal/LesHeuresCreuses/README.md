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
