"""Prépare tout ce qu'il faut pour se promener dans le vrai Londres (OpenStreetMap) :
importe les Data Tables, construit le niveau L_Londres, enregistre.

Éditeur ouvert : Tools > Execute Python Script > Scripts/setup_londres.py
Ou en ligne de commande (éditeur fermé) :
  UnrealEditor-Cmd.exe <chemin>\\LesHeuresCreuses.uproject -ExecutePythonScript="<chemin>\\Scripts\\setup_londres.py" -unattended
Relançable sans risque : les tables sont réimportées et le niveau est recréé.
"""
import os
import unreal

PROJECT = unreal.SystemLibrary.get_project_directory()
CSV_DIR = os.path.normpath(os.path.join(PROJECT, "..", "..", "story-data"))
MAP = "/Game/Maps/L_Londres"

TABLES = {  # table -> structure de ligne
    "DT_Dialogues": "LHCDialogueRow",
    "DT_Chapters": "LHCChapterRow",
    "DT_Clues": "LHCClueRow",
    "DT_Decisions": "LHCDecisionRow",
    "DT_Places": "LHCPlaceRow",
    "DT_Relations": "LHCRelationRow",
    "DT_Missions": "LHCMissionRow",
}

REPO = os.path.normpath(os.path.join(PROJECT, "..", ".."))
DATA_OUT = os.path.join(PROJECT, "Data", "Londres")  # hors de Content : l'éditeur proposerait d'importer les JSON

def log(msg):
    unreal.log("[LHC setup] " + msg)


def import_tables():
    tools = unreal.AssetToolsHelpers.get_asset_tools()
    tasks = []
    for name, struct_name in TABLES.items():
        csv = os.path.join(CSV_DIR, name + ".csv")
        struct = unreal.load_object(None, "/Script/LesHeuresCreuses." + struct_name)
        if not os.path.exists(csv) or struct is None:
            unreal.log_error("[LHC setup] %s ignoré (csv=%s, structure=%s)" % (name, os.path.exists(csv), struct))
            continue
        settings = unreal.CSVImportSettings()
        settings.set_editor_property("import_row_struct", struct)
        settings.set_editor_property("import_type", unreal.CSVImportType.ECSV_DATA_TABLE)
        factory = unreal.CSVImportFactory()
        factory.set_editor_property("automated_import_settings", settings)
        task = unreal.AssetImportTask()
        task.set_editor_property("filename", csv)
        task.set_editor_property("destination_path", "/Game/Data")
        task.set_editor_property("destination_name", name)
        task.set_editor_property("factory", factory)
        task.set_editor_property("automated", True)
        task.set_editor_property("replace_existing", True)
        task.set_editor_property("save", True)
        tasks.append(task)
    tools.import_asset_tasks(tasks)
    log("%d tables importées dans /Game/Data" % len(tasks))


def fetch_london():
    """Télécharge Londres (OpenStreetMap) si les fichiers manquent. Peut durer quelques minutes."""
    import sys
    if REPO not in sys.path:
        sys.path.insert(0, REPO)
    from tools.london_data import build
    try:
        build.build(DATA_OUT, log=log)
    except Exception as exc:  # pas de réseau, quota Overpass…
        unreal.log_error("[LHC setup] téléchargement de Londres impossible : %s" % exc)


def cube(actors, label, cx_m, cy_m, cz_m, sx_m, sy_m, sz_m):
    """Cube : centre et taille en mètres (le cube de base fait 1 m)."""
    mesh = unreal.load_asset("/Engine/BasicShapes/Cube")
    actor = actors.spawn_actor_from_class(
        unreal.StaticMeshActor, unreal.Vector(cx_m * 100, cy_m * 100, cz_m * 100))
    actor.set_actor_label(label)
    actor.static_mesh_component.set_static_mesh(mesh)
    actor.set_actor_scale3d(unreal.Vector(sx_m, sy_m, sz_m))
    return actor


def build_level():
    import sys
    if REPO not in sys.path:
        sys.path.insert(0, REPO)
    from tools.london_data.sectors import SECTORS, sector_xy

    levels = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    if unreal.EditorAssetLibrary.does_asset_exist(MAP):
        levels.load_level(MAP)
        for old in actors.get_all_level_actors():
            actors.destroy_actor(old)
    elif not levels.new_level(MAP):
        unreal.log_error("[LHC setup] impossible de créer le niveau " + MAP)
        return

    # Sol unique sous toute la ville (marge de 3 km autour des secteurs)
    pos = [sector_xy(pid) for pid in SECTORS]
    xs, ys = [p[0] for p in pos], [p[1] for p in pos]
    cube(actors, "Sol", (min(xs) + max(xs)) / 2, (min(ys) + max(ys)) / 2, -0.5,
         max(xs) - min(xs) + 6000, max(ys) - min(ys) + 6000, 1)

    # Londres : tuiles chargées autour du joueur, Tamise et monuments toujours présents
    actors.spawn_actor_from_class(unreal.LHCCityStreamer, unreal.Vector(0, 0, 0)).set_actor_label("Londres_Tuiles")
    for name in ("Thames", "Landmarks"):
        district = actors.spawn_actor_from_class(unreal.LHCDistrict, unreal.Vector(0, 0, 0))
        district.set_editor_property("data_file", name + ".json")
        district.set_actor_label("Londres_" + name)

    actors.spawn_actor_from_class(unreal.DirectionalLight, unreal.Vector(0, 0, 3000), unreal.Rotator(0, -45, 30))
    actors.spawn_actor_from_class(unreal.SkyLight, unreal.Vector(0, 0, 3000))
    actors.spawn_actor_from_class(unreal.SkyAtmosphere, unreal.Vector(0, 0, 0))

    # Secteurs (volumes de 1 km de côté), cinématiques, repères
    for pid, (label, lat, lon, scene) in SECTORS.items():
        x, y = sector_xy(pid)
        volume = actors.spawn_actor_from_class(unreal.LHCSectorVolume, unreal.Vector(x * 100, y * 100, 0))
        volume.set_editor_property("place_id", pid)
        volume.set_actor_label("Secteur_" + pid)
        box = volume.get_component_by_class(unreal.BoxComponent)
        if box:
            box.set_editor_property("box_extent", unreal.Vector(50000, 50000, 20000))
        cube(actors, "Repere_" + pid, x, y, 15, 2, 2, 30)
        trigger = actors.spawn_actor_from_class(unreal.LHCCutsceneTrigger, unreal.Vector(x * 100, (y + 20) * 100, 150))
        trigger.set_editor_property("scene_id", scene)
        trigger.set_actor_label("Cinematique_%s_%s" % (scene, pid))
        tbox = trigger.get_component_by_class(unreal.BoxComponent)
        if tbox:
            tbox.set_editor_property("box_extent", unreal.Vector(600, 600, 300))

    # Départ à Blackfriars, à quelques pas de la première cinématique (D01)
    x, y = sector_xy("P2")
    actors.spawn_actor_from_class(unreal.PlayerStart, unreal.Vector(x * 100, (y - 15) * 100, 120))

    levels.save_current_level()
    log("niveau %s enregistré" % MAP)


fetch_london()
import_tables()
build_level()
log("terminé : appuyez sur Play (Alt+P)")
