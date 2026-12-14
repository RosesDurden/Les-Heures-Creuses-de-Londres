# Balade libre dans Londres Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Un prototype jouable en volumes simples où Gabriel se promène librement entre les huit secteurs de `DT_Places`, avec bandeau de secteur lu dans les données et outils de test.

**Architecture:** Logique pure testable (réglages, suivi de secteur, bandeau, recherche) séparée des acteurs Unreal (personnage, contrôleur, volume de secteur, HUD, mode de jeu). Les entrées clavier/manette sont créées en C++ à l'exécution, sans asset d'entrée à fabriquer dans l'éditeur. Le niveau `L_Londres` est assemblé dans l'éditeur à partir d'un tableau de positions fourni ici.

**Tech Stack:** Unreal Engine 5.8, C++ (module `LesHeuresCreuses`), Enhanced Input, Automation Tests. Modules à ajouter dans `LesHeuresCreuses.Build.cs` : `DeveloperSettings`.

**Spec:** `docs/superpowers/specs/2026-12-14-balade-londres-design.md`

## Global Constraints

- Unreal Engine 5.8, module C++ existant `LesHeuresCreuses`, includes depuis la racine du module (`#include "Navigation/..."`).
- Les tests d'automatisation s'exécutent sur le poste de l'équipe (Unreal absent du conteneur cloud) : `"C:\Program Files\Epic Games\UE_5.8\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" "<chemin>\LesHeuresCreuses.uproject" -ExecCmds="Automation RunTests LesHeuresCreuses.Navigation; Quit" -unattended -nullrhi`. Compiler éditeur fermé avec `Build.bat LesHeuresCreusesEditor Win64 Development ... -WaitMutex`.
- Secteurs : exactement `P1` Eltham, `P2` Blackfriars, `P3` Southwark, `P4` Bermondsey, `P5` Rotherhithe, `P6` Deptford, `P7` Rive sud (Waterloo), `P8` Centre. Noms, actions et textes viennent de `DT_Places` : aucun texte du scénario en dur dans le code ou le niveau.
- Vitesses de départ : marche `200` cm/s, course `450` cm/s, réglables (`ULHCNavigationSettings`).
- Un seul niveau persistant `Content/Maps/L_Londres`, sans écran de chargement.
- Texte du jeu en français ; noms de code en anglais, préfixe `LHC`.
- Branches : cette fonctionnalité sur `feature/balade-londres`, PR vers `develop`. Pas de PR sans demande explicite.

## Review Focus

1. Identifiant de secteur absent de `DT_Places` (ou table non importée) : le bandeau affiche une erreur visible en rouge, sans plantage. → Task 2.
2. Deux secteurs qui se chevauchent à la frontière : le secteur courant est le dernier entré encore occupé ; en sortir rend le précédent. → Task 1.
3. `LHC.Goto` avec `p3`, ` P3 `, `P9` ou rien : insensible à la casse et aux espaces ; un identifiant inconnu affiche un message et ne téléporte pas. → Task 5.
4. Gabriel tombe hors du monde (Tamise, bord de niveau) : il réapparaît au dernier secteur visité au lieu d'être détruit. → Task 5.
5. Vitesses mal réglées (course ≤ marche, valeurs négatives) : valeurs corrigées, jamais de personnage immobile. → Task 1.

---

## File Structure

| Fichier (sous `unreal/LesHeuresCreuses/Source/LesHeuresCreuses/`) | Rôle |
|---|---|
| `Navigation/LHCNavigationSettings.h/.cpp` | Réglages (vitesses, chemin de `DT_Places`), correction des valeurs. |
| `Navigation/LHCSectors.h/.cpp` | Identifiants valides, normalisation, `FLHCSectorTracker`. |
| `Navigation/LHCSectorBanner.h/.cpp` | Construction du bandeau depuis `DT_Places`. |
| `Navigation/LHCPlayerCharacter.h/.cpp`, `LHCPlayerController.h/.cpp` | Personnage, caméra à l'épaule, entrées. |
| `Navigation/LHCSectorVolume.h/.cpp`, `LHCHUD.h/.cpp`, `LHCGameMode.h/.cpp` | Secteurs dans le niveau, affichage, mode de jeu. |
| `Navigation/LHCSectorTools.h/.cpp` | Recherche de secteur, commande `LHC.Goto`, réapparition. |
| `Tests/LHCNavigationTests.cpp` | Tests d'automatisation `LesHeuresCreuses.Navigation.*`. |

---

### Task 1: Réglages et suivi de secteur

**Files:**
- Create: `Navigation/LHCNavigationSettings.h/.cpp`, `Navigation/LHCSectors.h/.cpp`, `Tests/LHCNavigationTests.cpp`
- Modify: `LesHeuresCreuses.Build.cs` (ajouter `"DeveloperSettings"` aux dépendances publiques)

**Interfaces:**
- Produces:
  - `UCLASS(Config=Game, DefaultConfig) class ULHCNavigationSettings : public UDeveloperSettings` avec `UPROPERTY(Config, EditAnywhere) float WalkSpeed = 200.f; float RunSpeed = 450.f; FSoftObjectPath PlacesTable = FSoftObjectPath("/Game/Data/DT_Places.DT_Places");` ; `static void ClampSpeeds(float& Walk, float& Run)` ; `static float GetWalkSpeed()` ; `static float GetRunSpeed()` (valeurs corrigées).
  - `namespace LHCSectors { const TArray<FName>& AllIds(); /* P1..P8 */ FName Normalize(const FString& Raw); /* NAME_None si invalide */ }`
  - `struct FLHCSectorTracker { void Enter(FName Id); void Leave(FName Id); FName Current() const; FName LastVisited() const; }`

- [ ] **Step 1: Write the failing tests** (`LesHeuresCreuses.Navigation.*`) :
  - `Settings.Defaults` : `ClampSpeeds` sur `(200, 450)` laisse `(200, 450)`.
  - `Settings.ClampsBadValues` : `(-10, 100)` donne `Walk >= 50` ; `(300, 200)` donne `Run == Walk + 50` ; `(1000, 2000)` donne `Walk == 600`.
  - `Sectors.Normalize` : `"p3"`, `" P3 "` donnent `P3` ; `"P9"`, `""`, `"Eltham"` donnent `NAME_None` ; `AllIds().Num() == 8`.
  - `Tracker.OverlapKeepsLastEntered` : `Enter(P3)`, `Enter(P4)` donne `Current()==P4` ; `Leave(P4)` donne `Current()==P3` ; `Leave(P3)` donne `Current()==NAME_None` et `LastVisited()==P3`.
- [ ] **Step 2: Run** `Automation RunTests LesHeuresCreuses.Navigation` — Expected: build error / tests missing (FAIL).
- [ ] **Step 3: Implement** les trois éléments. `ClampSpeeds` : `Walk = Clamp(Walk, 50, 600)`, `Run = Max(Run, Walk + 50)`. `FLHCSectorTracker` : pile des secteurs occupés, `Current` = sommet, `LastVisited` mémorise le dernier `Current` non vide ; ignorer `Enter` d'un identifiant invalide.
- [ ] **Step 4: Run** — Expected: PASS (4 tests).
- [ ] **Step 5: Commit**

```bash
git add unreal
git commit -m "feat(navigation): réglages de vitesse et suivi de secteur"
```

### Task 2: Bandeau de secteur lu dans DT_Places

**Files:**
- Create: `Navigation/LHCSectorBanner.h/.cpp`
- Test: `Tests/LHCNavigationTests.cpp`

**Interfaces:**
- Consumes: `FLHCPlaceRow` (`Data/LHCRows.h`, champs `Sector`, `Action`, `Build`, `Transformation`).
- Produces: `struct FLHCSectorBanner { FText Title; FText Body; bool bError = false; }` ; `FLHCSectorBanner LHCBuildBanner(FName PlaceId, const UDataTable* Table)` : `Title` = champ `Sector`, `Body` = champ `Action`. Si la table est nulle ou la ligne absente : `bError = true`, `Title` = l'identifiant, `Body` = `"Secteur absent de DT_Places"`.

- [ ] **Step 1: Write the failing tests** avec une `UDataTable` en mémoire (`RowStruct = FLHCPlaceRow::StaticStruct()`, une ligne `P6` : `Sector="Deptford"`, `Action="Retourner des meubles"`) :
  - `Banner.FromTable` : `Title == "Deptford"`, `Body == "Retourner des meubles"`, `!bError`.
  - `Banner.MissingRow` : `LHCBuildBanner("P3", Table)` donne `bError` et `Title == "P3"`.
  - `Banner.NullTable` : `LHCBuildBanner("P1", nullptr)` donne `bError` sans plantage.
- [ ] **Step 2: Run** — Expected: FAIL.
- [ ] **Step 3: Implement** `LHCBuildBanner` (`Table->FindRow<FLHCPlaceRow>`).
- [ ] **Step 4: Run** — Expected: PASS.
- [ ] **Step 5: Commit** `git add unreal && git commit -m "feat(navigation): bandeau de secteur depuis DT_Places"`

### Task 3: Personnage, caméra à l'épaule et entrées

**Files:**
- Create: `Navigation/LHCPlayerCharacter.h/.cpp`, `Navigation/LHCPlayerController.h/.cpp`
- Test: `Tests/LHCNavigationTests.cpp`

**Interfaces:**
- Consumes: `ULHCNavigationSettings::GetWalkSpeed()/GetRunSpeed()`, `FLHCSectorTracker` (Task 1).
- Produces: `class ALHCPlayerCharacter : public ACharacter` avec `void SetRunning(bool)`, `bool IsRunning() const`, `FLHCSectorTracker SectorTracker`, `void NotifySectorEntered(FName)`, `void NotifySectorLeft(FName)`, `FName GetCurrentSector() const`, `USpringArmComponent* CameraBoom` (longueur 250, décalage `(0, 60, 60)`), `UCameraComponent* FollowCamera`. `class ALHCPlayerController : public APlayerController` créant à l'exécution les `UInputAction` Move (axe 2D), Look (axe 2D), Run (booléen) et un `UInputMappingContext` : déplacement `Z Q S D`, `W A S D` et flèches, regard souris et stick droit, course `Left Shift` ou gâchette gauche.

- [ ] **Step 1: Write the failing test** `Character.RunTogglesSpeed` : un `ALHCPlayerCharacter` construit par `NewObject` dans le paquet transitoire (repli : spawn dans un monde de test) a `MaxWalkSpeed == 200` ; après `SetRunning(true)`, `450` ; après `SetRunning(false)`, `200`.
- [ ] **Step 2: Run** — Expected: FAIL.
- [ ] **Step 3: Implement** le personnage (vitesse initiale = marche, mouvement orienté vers la caméra) et le contrôleur ; les entrées sont créées dans `SetupInputComponent` via `NewObject<UInputAction>`.
- [ ] **Step 4: Run** — Expected: PASS ; compilation sans erreur.
- [ ] **Step 5: Commit** `git add unreal && git commit -m "feat(navigation): personnage, caméra à l'épaule et entrées"`

### Task 4: Volumes de secteur, HUD et mode de jeu

**Files:**
- Create: `Navigation/LHCSectorVolume.h/.cpp`, `Navigation/LHCHUD.h/.cpp`, `Navigation/LHCGameMode.h/.cpp`
- Modify: `unreal/LesHeuresCreuses/Config/DefaultEngine.ini` (`[/Script/EngineSettings.GameMapsSettings]` : `GlobalDefaultGameMode=/Script/LesHeuresCreuses.LHCGameMode`)
- Test: `Tests/LHCNavigationTests.cpp`

**Interfaces:**
- Consumes: `ALHCPlayerCharacter::NotifySectorEntered/Left/GetCurrentSector` (Task 3), `LHCBuildBanner` (Task 2), `LHCSectors::Normalize` (Task 1).
- Produces: `class ALHCSectorVolume : public AActor` avec `UBoxComponent* Trigger` (demi-étendue par défaut `(7500, 7500, 1000)`), `UPROPERTY(EditAnywhere) FName PlaceId` ; sur chevauchement d'un `ALHCPlayerCharacter`, appelle `NotifySectorEntered/Left`. `class ALHCHUD : public AHUD` affichant 4 s le bandeau à chaque changement de secteur (rouge si `bError`). `class ALHCGameMode : public AGameModeBase` (pawn, contrôleur et HUD ci-dessus).

- [ ] **Step 1: Write the failing test** `SectorVolume.IdIsValidated` : `ALHCSectorVolume::IsPlaceIdValid(FName)` (statique) est vrai pour `P1`..`P8` et faux pour `P9`, `NAME_None`.
- [ ] **Step 2: Run** — Expected: FAIL.
- [ ] **Step 3: Implement** les trois classes et `IsPlaceIdValid` ; `PostEditChangeProperty` journalise un avertissement si l'identifiant est invalide.
- [ ] **Step 4: Run** — Expected: PASS.
- [ ] **Step 5: Commit** `git add unreal && git commit -m "feat(navigation): volumes de secteur, HUD et mode de jeu"`

### Task 5: Outils de test : LHC.Goto, réapparition, HUD de debug

**Files:**
- Create: `Navigation/LHCSectorTools.h/.cpp`
- Modify: `Navigation/LHCPlayerCharacter.cpp` (`FellOutOfWorld`), `Navigation/LHCHUD.cpp` (lignes de debug)
- Test: `Tests/LHCNavigationTests.cpp`

**Interfaces:**
- Consumes: `ALHCSectorVolume::PlaceId`, `LHCSectors::Normalize`, `FLHCSectorTracker::LastVisited`.
- Produces: `ALHCSectorVolume* LHCFindSector(const TArray<ALHCSectorVolume*>& Volumes, FName PlaceId)` (nullptr si absent) ; commande console `LHC.Goto <P1..P8>` (via `FAutoConsoleCommandWithWorldAndArgs`) qui normalise l'argument, téléporte le joueur au centre du volume (+ 100 cm de hauteur) ou écrit `"Secteur inconnu : <arg>"` dans le journal et à l'écran ; `ALHCPlayerCharacter::FellOutOfWorld` surchargé : téléporte au dernier secteur visité (ou au premier volume du niveau si aucun) au lieu de détruire le personnage ; HUD de debug : secteur courant, vitesse en m/s, temps écoulé.

- [ ] **Step 1: Write the failing tests** :
  - `Tools.FindSector` : trois volumes `P2`, `P3`, `P6` ; `LHCFindSector(.., "P3")` renvoie le deuxième ; `LHCFindSector(.., "P7")` renvoie `nullptr`.
  - `Tools.GotoArgumentIsNormalized` : l'analyse de l'argument de `LHC.Goto` (fonction `FName LHCParseGotoArgument(const TArray<FString>& Args)`) donne `P3` pour `{"p3"}`, `NAME_None` pour `{}` et pour `{"P9"}`.
- [ ] **Step 2: Run** — Expected: FAIL.
- [ ] **Step 3: Implement** les deux fonctions, la commande et la surcharge de `FellOutOfWorld`.
- [ ] **Step 4: Run** — Expected: PASS.
- [ ] **Step 5: Commit** `git add unreal && git commit -m "feat(navigation): LHC.Goto, réapparition et HUD de debug"`

### Task 6: Cinématiques (ajout demandé après validation du design)

**Files:**
- Create: `Cutscene/LHCCutscene.h/.cpp`, `Cutscene/LHCCutsceneTrigger.h/.cpp`
- Modify: `Navigation/LHCNavigationSettings.h/.cpp` (`DialoguesTable`), `Navigation/LHCPlayerController.h/.cpp` (lecture), `Navigation/LHCHUD.cpp` (bandes noires + sous-titres), `Tests/LHCNavigationTests.cpp`

**Interfaces:**
- Consumes: `ULHCDialogueRunner` (Narrative), `FLHCDialogueRow`, `ULHCNavigationSettings::DialoguesTable` (`/Game/Data/DT_Dialogues.DT_Dialogues`).
- Produces: `struct FLHCCutsceneLine { FString Speaker; FText Text; bool bStage; }` ; `float LHCLineDuration(const FText&)` (= longueur / 15 s, bornée à 2,5..12 s) ; `TArray<FLHCCutsceneLine> LHCBuildCutsceneLines(UDataTable*, const FString& SceneId, const FString& Condition)` (lignes `line` et `stage`, table nulle ou scène absente : tableau vide) ; `struct FLHCCutsceneState { void Begin(TArray<FLHCCutsceneLine>); void Tick(float Dt); void Advance(); void Skip(); bool IsActive() const; const FLHCCutsceneLine* Current() const; }` ; `ALHCCutsceneTrigger` (boîte, `SceneId`, `bPlayOnce`, `ACameraActor* ShotCamera` facultative) qui appelle `ALHCPlayerController::StartCutscene(SceneId, ShotCamera)` ; pendant la lecture : mouvement et regard bloqués, bandes noires haut/bas, locuteur + sous-titre, Espace/Entrée/clic/bouton bas = ligne suivante, Échap = passer.

Correspondance scène → secteur (choix d'implémentation, à ajuster dans l'éditeur par le placement des déclencheurs) : D01 P2, D02 P3, D03 P4, D07 P7, D08 P1, D09 P5, D11 P6, D14 P8. Les autres scènes (D04–D06, D10, D12, D13, D15–D18) ne sont pas placées : pas de lieu unique dans le scénario.

- [ ] **Step 1: Tests** `Cutscene.Duration` (court = 2,5 s ; très long = 12 s), `Cutscene.StateFlow` (Begin 2 lignes ; Advance passe à la 2e ; Advance termine ; Skip termine ; Tick au-delà de la durée avance), `Cutscene.EmptyScene` (scène inconnue : tableau vide, `Begin` vide = inactif), `Cutscene.BuildFromTable` (table mémoire : `heading_note` ignorée, `line`/`stage` conservées dans l'ordre).
- [ ] **Step 2: Run** — Expected: FAIL.
- [ ] **Step 3: Implement** logique pure, déclencheur, contrôleur (`StartCutscene`, blocage d'entrées, blend caméra), HUD.
- [ ] **Step 4: Run** — Expected: PASS.
- [ ] **Step 5: Commit** `git add unreal && git commit -m "feat(cinematiques): scènes de dialogue déclenchées dans Londres"`

### Task 7: Niveau L_Londres, liste de contrôle et README

**Files:**
- Create (éditeur) : `unreal/LesHeuresCreuses/Content/Maps/L_Londres.umap`, `Content/Data/DT_Places.uasset` (import de `story-data/DT_Places.csv` avec `LHCPlaceRow`)
- Modify: `unreal/LesHeuresCreuses/README.md` (section « Balade »), `Config/DefaultEngine.ini` (`EditorStartupMap`, `GameDefaultMap` = `/Game/Maps/L_Londres`)

**Interfaces:**
- Consumes: `ALHCSectorVolume` (Task 4), `ULHCNavigationSettings::PlacesTable` (Task 1).

- [ ] **Step 1:** Importer `DT_Places.csv` en `Content/Data/DT_Places` (structure `LHCPlaceRow`).
- [ ] **Step 2:** Créer `L_Londres` : sol plat 3 000 m × 2 000 m, un `PlayerStart`, un bloc bas par secteur (≈ 150 m de côté), un repère haut par secteur, un `ALHCSectorVolume` par secteur avec le `PlaceId` ci-dessous. Positions du centre en mètres (X nord, Y est) :

  | Secteur | X | Y |
  |---|---:|---:|
  | P8 Centre | 300 | 0 |
  | P2 Blackfriars | 120 | 0 |
  | P3 Southwark | −20 | 20 |
  | P7 Rive sud | −20 | −180 |
  | P4 Bermondsey | −160 | 160 |
  | P5 Rotherhithe | −140 | 400 |
  | P6 Deptford | −320 | 300 |
  | P1 Eltham | −1000 | 700 |

  Tamise : bande entre X = 30 et X = 70, de Y = −300 à Y = 600, volume bloquant (eau non franchissable), trois ponts à Y = −120, 40 et 220.
- [ ] **Step 3: Verify** par un parcours de jeu (PIE) : Gabriel marche et court ; le bandeau (nom et action de `DT_Places`) apparaît à l'entrée de chacun des huit secteurs ; `LHC.Goto p6` téléporte à Deptford ; sauter dans le vide ramène Gabriel au dernier secteur.
- [ ] **Step 4:** Remplir la liste de contrôle du README : temps de marche mesurés Deptford → Blackfriars, Bermondsey → Rotherhithe, Rive sud → Southwark, Centre → Blackfriars (attendu : 1 à 3 minutes), Eltham → Deptford (attendu : plusieurs minutes), et les secteurs jugés trop proches ou trop éloignés.
- [ ] **Step 5: Commit** (`.umap` et `.uasset` inclus) :

```bash
git add unreal story-data
git commit -m "feat(navigation): niveau L_Londres et liste de contrôle de balade"
git push
```

---

## Self-review

- **Couverture du design** : contrôle et caméra (T3), un niveau continu avec huit secteurs et Tamise (T6), bandeau lu dans `DT_Places` (T2, T4), repères visibles (T6), saut de debug (T5), HUD de debug (T5), liste de contrôle (T6). Hors périmètre respecté : aucun dialogue, véhicule, texture ni décor hors Londres.
- **Cohérence des types** : `FLHCSectorTracker`, `LHCSectors::Normalize`, `FLHCSectorBanner`/`LHCBuildBanner`, `ALHCSectorVolume::PlaceId` sont définis avant usage.
- **Risque assumé** : T3 teste un `ACharacter` hors monde ; si `NewObject` pose problème, le repli est un spawn dans un monde de test. Les tâches 3 à 6 ne sont validées qu'au playtest sur le poste de l'équipe.
