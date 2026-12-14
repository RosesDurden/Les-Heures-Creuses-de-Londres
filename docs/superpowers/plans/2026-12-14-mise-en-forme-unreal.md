# Mise en forme de l'histoire pour Unreal Engine — Plan d'implémentation

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Transformer le dossier scénaristique Markdown en données natives Unreal (Data Tables) et en logique de jeu testée (décisions, résolution des cinq fins), sans jamais réécrire l'histoire à la main.

**Architecture:** Le Markdown reste la source de vérité. Un exporteur Python (testé avec pytest) produit des CSV importables dans des Data Tables Unreal. Un module C++ `LesHeuresCreuses` définit les structs de lignes, un sous-système de décisions (sauvegarde, invalidation) et un résolveur de fin, validés par des tests d'automatisation Unreal. Un lecteur de dialogues minimal prouve que les données s'exécutent.

**Tech Stack:** Python 3.11+ et pytest (exporteur) ; Unreal Engine 5.x en C++ (module de jeu, Automation Spec, Data Tables CSV). Version exacte d'UE à confirmer par l'équipe avant la tâche 3 (confirmée : 5.8).

**Spec:** `docs/histoire/README.md` (sommaire), `docs/histoire/05-dialogues.md` (D01–D18), `docs/histoire/14-choix-consequences.md` (registre, règles, fonction `fin`, comptes 35/629/328/72/88/1152), `docs/histoire/17-indices.md` (I01…), `docs/histoire/06-chronologie.md` (chapitres, durées).

## Statut (2026-12-14)

Tâches 1 à 6 réalisées. `pytest tools/story_export` : 10 tests verts. Les 6 tests d'automatisation Unreal 5.8 (`LesHeuresCreuses.*`) passent sur le poste de l'équipe.

Écarts avec le plan initial :
- Les valeurs autorisées des décisions sont en dur dans `LHCDecisionSubsystem.cpp` (miroir de `14-choix-consequences.md`), au lieu d'être lues dans `DT_Decisions`.
- Les CSV sont générés dans `story-data/` puis copiés dans `Content/Data/` du projet Unreal.
- `Build.cs` ajoute `ModuleDirectory` aux chemins d'include. Les tests du sous-système utilisent une `UGameInstance` comme Outer.
- Reste à faire : import des quatre Data Tables dans l'éditeur (assets `.uasset`) et PR vers `develop`.

---

## Global Constraints

- Branches : `main` = prod, `develop` = recette, `feature/<nom>` = développement. Toute PR va de `feature/<nom>` vers `develop`, jamais vers `main`. Cette branche : `feature/mise-en-forme-unreal`.
- Le texte du jeu est en français, UTF-8 sans BOM. Les fichiers sources ont des fins de ligne LF ou CRLF (le poste Windows convertit) : l'exporteur accepte les deux.
- Les fichiers de `docs/histoire/` ne sont jamais modifiés par l'exporteur.
- Neuf décisions et leurs valeurs : A `collectif|trajet` ; B `kit|course` ; C `joint|calcul` ; D `parler|report` ; S `rendre|garder` ; E `frere|hotel` ; F `entrer|sortir` ; G `refus|poste|argent` ; H `tribune|loge|retrait`.
- Cinq fins : `Solitude`, `Illusion`, `Boucle`, `Renaissance`, `Acceptation`. Règles appliquées dans l'ordre : Solitude, Illusion, Boucle, Renaissance, Acceptation (première règle satisfaite).
- La fin ne se résout qu'une fois H confirmée. Un état incomplet ne produit aucune fin.
- Aucun contenu spoiler (`14-choix-consequences.md`, `17-indices.md`) n'est exposé dans une table destinée à l'interface joueur.
- Unreal n'est pas installé dans l'environnement cloud : les tâches 3 à 6 sont écrites ici mais leurs tests Unreal s'exécutent sur le poste de l'équipe (`UnrealEditor-Cmd ... -ExecCmds="Automation RunTests LesHeuresCreuses; Quit"`).

## Review Focus

1. Fichier source en CRLF : l'exporteur doit produire exactement les mêmes lignes qu'en LF.
2. Bloc `**Si le joueur …**` dans un dialogue : les répliques suivantes doivent porter la condition, jusqu'à `**Reprise**`, et non être lues comme linéaires.
3. Réplique contenant une virgule, un guillemet ou un saut de ligne : le CSV doit rester importable par Unreal sans décalage de colonnes.
4. Décision enregistrée avec une valeur hors liste (ex. `G = "peut-être"`) : le sous-système la refuse et l'état reste inchangé.
5. Retour en sélection de chapitre : les décisions des chapitres suivants sont invalidées et aucune fin n'est calculée tant que H manque.

---

## File Structure

| Chemin | Responsabilité |
|---|---|
| `tools/story_export/dialogues.py` | Parse `05-dialogues.md` en lignes de dialogue. |
| `tools/story_export/registry.py` | Parse chapitres, décisions et indices en tables. |
| `tools/story_export/export.py` | Point d'entrée CLI, écrit les CSV. |
| `tools/story_export/tests/` | Tests pytest et mini-fixtures Markdown. |
| `unreal/LesHeuresCreuses/Source/LesHeuresCreuses/Data/` | Structs de lignes (`FLHCDialogueRow`, `FLHCChapterRow`, `FLHCClueRow`). |
| `unreal/LesHeuresCreuses/Source/LesHeuresCreuses/Narrative/` | `ULHCDecisionSubsystem`, `LHCEndingResolver`, `ULHCDialogueRunner`. |
| `story-data/*.csv` | CSV générés, à importer en Data Tables. |
| `unreal/LesHeuresCreuses/README.md` | Procédure d'import et de test sur le poste de l'équipe. |

---

### Task 1: Exporteur de dialogues (D01–D18)

**Files:**
- Create: `tools/story_export/dialogues.py`, `tools/story_export/tests/test_dialogues.py`, `tools/story_export/tests/fixtures/mini_dialogues.md`

**Interfaces:**
- Produces: `parse_dialogues(text: str) -> list[DialogueRow]` avec `DialogueRow(scene_id: str, scene_title: str, order: int, kind: str, speaker: str, condition: str, text: str)`.
  `kind` ∈ `heading_note` (italique de contexte), `line` (réplique), `stage` (didascalie en italique), `branch` (en-tête `**Si …**`). `condition` est le libellé du dernier `branch` actif, vide après `**Reprise**` ou hors branche. `scene_id` vaut `D01`…`D18`, `SOUV1`/`SOUV2` pour « Deux souvenirs » ; les « trajets » suivent la même règle.

- [ ] **Step 1: Write the failing test** — `test_parse_linear_scene` : la fixture contient `## D01 · Une heure de gagnée`, une note italique, `**Collègue** — Il est cinq heures et demie.`, une didascalie `*Il pousse du pied.*`. Assertions : 4 lignes, `rows[1] == DialogueRow("D01", "Une heure de gagnée", 2, "line", "Collègue", "", "Il est cinq heures et demie.")`, `rows[2].kind == "stage"`.
- [ ] **Step 2: Run** `pytest tools/story_export/tests/test_dialogues.py -v` — Expected: FAIL (`parse_dialogues` absent).
- [ ] **Step 3: Implement** `parse_dialogues` dans `dialogues.py`. Découper sur `^## `, normaliser `\r\n` en `\n`, reconnaître `**Nom** — texte` par regex ; une réplique peut continuer sur la ligne suivante uniquement si elle n'est pas vide.
- [ ] **Step 4: Run** le test — Expected: PASS.
- [ ] **Step 5: Test branches** — `test_branch_condition_applies_until_reprise` (fixture D02 : après `**Si le joueur lui reproche le procédé**` les deux répliques ont `condition == "Si le joueur lui reproche le procédé"` ; après `**Reprise**` la suivante a `condition == ""`) et `test_crlf_equals_lf` (même résultat avec `\r\n`). Implémenter la condition, puis run : PASS.
- [ ] **Step 6: Test sur la vraie source** — `test_real_file_has_18_scenes_and_2_memories` lit `docs/histoire/05-dialogues.md` : exactement D01…D18 présents, scène non vide, aucune réplique vide. Run : PASS (corriger le parseur, pas la source, en cas d'échec).
- [ ] **Step 7: Commit**

```bash
git add tools/story_export
git commit -m "feat(export): parse les dialogues D01-D18"
```

### Task 2: Tables de chapitres, de décisions et d'indices + CLI CSV

**Files:**
- Create: `tools/story_export/registry.py`, `tools/story_export/export.py`, `tools/story_export/tests/test_registry.py`, `tools/story_export/tests/test_export.py`
- 

**Interfaces:**
- Consumes: `parse_dialogues` (Task 1).
- Produces: `parse_decisions(text) -> list[DecisionRow(key: str, location: str, values: list[str])]` (tableau « Registre en ordre de jeu », 9 lignes) ; `parse_clues(text) -> list[ClueRow(id: str, title: str, access: str, conclusion: str, limit: str)]` (tableau « Registre » de `17-indices.md`) ; `parse_chapters(text) -> list[ChapterRow(id: str, title: str, day: str, minutes: int, decisions: str)]` (tableau « Semaine jouable » de `06-chronologie.md`) ; `write_csv(rows, path)` ; CLI `python -m tools.story_export.export --src docs/histoire --out story-data`.
- Les CSV ont une colonne `Name` (clé de ligne Unreal, unique : `D01_001`, `A`, `I01`, `CH1`), encodage UTF-8, champs entre guillemets, guillemets doublés.

- [ ] **Step 1: Write failing tests** — `test_decisions_nine_keys_in_play_order`: `[r.key for r in parse_decisions(real)] == list("ABCD") + ["S","E","F","G","H"]` et `values_of("G") == ["refus","poste","argent"]` (valeurs lues entre accents graves). `test_clues_start_with_I01_papier_rose`. `test_chapters_main_part_455_minutes`: somme des minutes des 8 blocs jouables = 455.
- [ ] **Step 2: Run** — Expected: FAIL.
- [ ] **Step 3: Implement** les trois parseurs de tableaux Markdown (séparer sur `|`, ignorer la ligne `---`, retirer les accents graves).
- [ ] **Step 4: Run** — Expected: PASS.
- [ ] **Step 5: Test CSV** — `test_csv_roundtrip_with_comma_quote_and_newline` : une réplique `Il dit « oui, "peut-être" »\nsuite` relue par `csv.DictReader` est identique ; `test_names_unique` sur `DT_Dialogues.csv` généré (aucun doublon de `Name`). Implémenter `write_csv` et `export.py` ; run : PASS.
- [ ] **Step 6: Générer** les CSV avec la commande CLI et vérifier : `DT_Dialogues.csv` > 500 lignes, `DT_Decisions.csv` = 9 lignes + en-tête.
- [ ] **Step 7: Commit**

```bash
git add tools/story_export story-data
git commit -m "feat(export): tables chapitres, décisions, indices et CSV Unreal"
```

### Task 3: Squelette du module Unreal et structs de lignes

**Files:**
- Create: `unreal/LesHeuresCreuses/LesHeuresCreuses.uproject`, `Source/LesHeuresCreuses.Target.cs`, `Source/LesHeuresCreusesEditor.Target.cs`, `Source/LesHeuresCreuses/LesHeuresCreuses.Build.cs`, `Source/LesHeuresCreuses/Data/LHCRows.h`
- Create: `unreal/LesHeuresCreuses/.gitignore` (Binaries, Intermediate, Saved, DerivedDataCache, .vs)

**Interfaces:**
- Produces (dans `LHCRows.h`, tous `USTRUCT(BlueprintType)` dérivant de `FTableRowBase`) :
  `FLHCDialogueRow { FString SceneId; FString SceneTitle; int32 Order; FString Kind; FString Speaker; FString Condition; FText Text; }` ;
  `FLHCChapterRow { FString Id; FText Title; FString Day; int32 Minutes; FString Decisions; }` ;
  `FLHCClueRow { FString Id; FText Title; FString Access; FText Conclusion; FText Limit; }`.
  Les noms de propriétés correspondent exactement aux en-têtes CSV de la tâche 2 (Unreal exige cette égalité).

- [ ] **Step 1:** Créer le projet C++ vide (module `LesHeuresCreuses`, dépendances `Core`, `CoreUObject`, `Engine`, `InputCore`). Confirmer d'abord la version d'UE avec l'équipe et renseigner `EngineAssociation` dans le `.uproject`.
- [ ] **Step 2:** Ajouter `LHCRows.h` avec les trois structs ci-dessus.
- [ ] **Step 3: Verify** — Générer les fichiers projet et compiler (`Build.bat LesHeuresCreusesEditor Win64 Development ...`). Expected: compilation sans erreur.
- [ ] **Step 4: Import** — Dans l'éditeur, importer chaque CSV en Data Table avec le struct correspondant, sauvegarder en `Content/Data/DT_*.uasset`. Expected: aucun avertissement d'import « property not found ».
- [ ] **Step 5: Commit**

```bash
git add unreal
git commit -m "feat(unreal): squelette du module et structs de Data Tables"
```

### Task 4: Résolveur de fin

**Files:**
- Create: `Source/LesHeuresCreuses/Narrative/LHCEndingResolver.h`, `.cpp`, `Source/LesHeuresCreuses/Tests/LHCEndingResolverSpec.cpp`

**Interfaces:**
- Produces: `enum class ELHCEnding : uint8 { Solitude, Illusion, Boucle, Renaissance, Acceptation };` et `struct FLHCDecisions { FName A, B, C, D, S, E, F, G, H; }` ; `ELHCEnding ULHCEndingResolver::Resolve(const FLHCDecisions& D)` (statique, `UFUNCTION(BlueprintPure)` dans un `UBlueprintFunctionLibrary`). Traduction exacte de la fonction `fin` de `14-choix-consequences.md`.

- [ ] **Step 1: Write failing spec** (`BEGIN_DEFINE_SPEC`, flag `ApplicationContextMask | ProductFilter`) :
  - `It("matches the eight reference parties")` : les huit lignes du tableau « Huit parties de référence » donnent la fin attendue (ex. `collectif/course/joint/parler/rendre/hotel/entrer/refus/loge` = `Renaissance` ; `collectif/course/calcul/report/garder/hotel/entrer/argent/retrait` = `Solitude`).
  - `It("distributes the 1152 paths 35/629/328/72/88")` : énumération des 2×2×2×2×2×2×2×3×3 combinaisons, compteurs `Renaissance 35`, `Acceptation 629`, `Illusion 328`, `Solitude 72`, `Boucle 88`, total 1152 (ces valeurs ont été revérifiées avec la fonction Python de la spec).
- [ ] **Step 2: Run** `Automation RunTests LesHeuresCreuses.Ending` — Expected: FAIL (non compilable / non défini).
- [ ] **Step 3: Implement** `Resolve` en appliquant les règles dans l'ordre Solitude, Illusion (`marche_tenu`, `facade`), Boucle, Renaissance, sinon Acceptation.
- [ ] **Step 4: Run** — Expected: PASS (2 tests).
- [ ] **Step 5: Commit**

```bash
git add unreal
git commit -m "feat(narrative): résolveur des cinq fins avec tests exhaustifs"
```

### Task 5: Sous-système de décisions (sauvegarde, validation, invalidation)

**Files:**
- Create: `Source/LesHeuresCreuses/Narrative/LHCDecisionSubsystem.h`, `.cpp`, `Source/LesHeuresCreuses/Tests/LHCDecisionSubsystemSpec.cpp`

**Interfaces:**
- Consumes: `FLHCDecisions`, `ELHCEnding`, `ULHCEndingResolver::Resolve` (Task 4).
- Produces: `UCLASS ULHCDecisionSubsystem : UGameInstanceSubsystem` avec
  `bool SetDecision(FName Key, FName Value)` (faux et sans effet si clé inconnue ou valeur hors liste du registre) ;
  `FName GetDecision(FName Key) const` (`NAME_None` si non posée) ;
  `void RewindToChapter(int32 Chapter)` (efface les décisions des chapitres strictement postérieurs ; mapping : A→1, B→2, C et D→3, S et E→4, F et G→5, H→6) ;
  `TOptional<ELHCEnding> TryResolveEnding() const` (vide tant que H est absente ou qu'une autre décision manque) ;
  `USaveGame` sérialisant les neuf valeurs.

- [ ] **Step 1: Write failing spec** :
  - `It("rejects an unknown value")` : `SetDecision("G","peut-être")` est faux et `GetDecision("G")` vaut `NAME_None`.
  - `It("returns no ending before H")` : huit décisions posées, `TryResolveEnding().IsSet()` est faux ; après `H=retrait`, vrai.
  - `It("rewinds later chapters only")` : neuf décisions posées, `RewindToChapter(3)` conserve A, B, C, D et vide S, E, F, G, H.
  - `It("keeps a confirmed choice")` : deuxième `SetDecision("D","report")` après `parler` est refusée tant que `RewindToChapter(3)` n'a pas eu lieu.
- [ ] **Step 2: Run** — Expected: FAIL.
- [ ] **Step 3: Implement** avec la table des valeurs autorisées lue dans `DT_Decisions` (colonne `Values`, séparée par `|`) pour éviter de dupliquer le registre.
- [ ] **Step 4: Run** — Expected: PASS (4 tests).
- [ ] **Step 5: Commit**

```bash
git add unreal
git commit -m "feat(narrative): sous-système de décisions avec sauvegarde et invalidation"
```

### Task 6: Lecteur de dialogues minimal

**Files:**
- Create: `Source/LesHeuresCreuses/Narrative/LHCDialogueRunner.h`, `.cpp`, `Source/LesHeuresCreuses/Tests/LHCDialogueRunnerSpec.cpp`

**Interfaces:**
- Consumes: `FLHCDialogueRow`, `DT_Dialogues`.
- Produces: `UCLASS ULHCDialogueRunner : UObject` avec `void Start(UDataTable* Table, FString SceneId)`, `bool Next(FLHCDialogueRow& Out)` (ignore les lignes dont `Condition` n'est pas dans l'ensemble actif), `void SetActiveCondition(FString Condition)`, `bool IsFinished() const`.

- [ ] **Step 1: Write failing spec** : sur une table de test en mémoire, `Start(T,"D02")` : sans condition active, `Next` ne renvoie aucune ligne dont `Condition` est non vide ; après `SetActiveCondition("Si le joueur évoque Eddie")` la réplique `Il aurait adoré ça.` est renvoyée et les répliques de l'autre branche non ; `IsFinished()` vrai à la fin.
- [ ] **Step 2: Run** — Expected: FAIL.
- [ ] **Step 3: Implement** le parcours par `Order` croissant, filtrage par condition.
- [ ] **Step 4: Run** — Expected: PASS.
- [ ] **Step 5: Commit**

```bash
git add unreal
git commit -m "feat(narrative): lecteur de dialogues avec branches conditionnelles"
```

### Task 7: Documentation d'équipe et ouverture de la PR

**Files:**
- Create: `unreal/LesHeuresCreuses/README.md`, `tools/story_export/README.md`

- [ ] **Step 1:** Documenter : régénérer les CSV (`python -m tools.story_export.export ...`), réimporter les Data Tables, lancer `pytest` et la commande d'automatisation Unreal, convention de branches et de PR.
- [ ] **Step 2: Verify** — `pytest tools/story_export -v` : tous les tests passent ; l'équipe confirme que les tests Unreal passent sur son poste.
- [ ] **Step 3: Commit et push**

```bash
git add tools unreal
git commit -m "docs: procédure d'export et de test"
git push -u origin feature/mise-en-forme-unreal
```

- [ ] **Step 4:** Ouvrir la PR `feature/mise-en-forme-unreal` → `develop` uniquement sur demande explicite de l'équipe.

---

## Self-review

- **Couverture** : dialogues D01–D18 et souvenirs (T1), chapitres/décisions/indices (T2), structs et projet (T3), règles de fin et comptes 1152 (T4), sauvegarde et reprise de `14` (T5), lecture des variantes de dialogue (T6), conventions de branches (Global Constraints, T7). Hors périmètre volontaire : missions secondaires (`18`), décors (`15`), relations (`16`), qui peuvent suivre en plan séparé avec le même exporteur.
- **Cohérence des types** : `FLHCDecisions`, `ELHCEnding`, `Resolve` définis en T4 et consommés en T5 ; noms de colonnes CSV (T2) égaux aux propriétés des structs (T3).
- **Hypothèse à confirmer** : version d'Unreal Engine, et si le texte doit utiliser les Data Tables seules ou aussi la localisation (`FText` prépare ce second cas).
