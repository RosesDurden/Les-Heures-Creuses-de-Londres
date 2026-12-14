"""Prépare tout ce qu'il faut pour se promener dans Londres :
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

# secteur -> (X nord, Y est) en mètres ; cinématique placée dans le secteur
SECTORS = {
    "P8": (300, 0, "D14"), "P2": (120, 0, "D01"), "P3": (-20, 20, "D02"),
    "P7": (-20, -180, "D07"), "P4": (-160, 160, "D03"), "P5": (-140, 400, "D09"),
    "P6": (-320, 300, "D11"), "P1": (-1000, 700, "D08"),
}
BRIDGES_Y = (-120, 40, 220)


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


def cube(actors, label, cx_m, cy_m, cz_m, sx_m, sy_m, sz_m):
    """Cube de repère : centre et taille en mètres (le cube de base fait 1 m)."""
    mesh = unreal.load_asset("/Engine/BasicShapes/Cube")
    actor = actors.spawn_actor_from_class(
        unreal.StaticMeshActor, unreal.Vector(cx_m * 100, cy_m * 100, cz_m * 100))
    actor.set_actor_label(label)
    actor.static_mesh_component.set_static_mesh(mesh)
    actor.set_actor_scale3d(unreal.Vector(sx_m, sy_m, sz_m))
    return actor


def build_level():
    levels = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    if not levels.new_level(MAP):
        unreal.log_error("[LHC setup] impossible de créer le niveau " + MAP)
        return

    # Sol : rive nord (X 70..500), rive sud (X -1200..30). La Tamise (X 30..70) est vide : on y tombe.
    cube(actors, "Rive_Nord", 285, 250, -0.5, 430, 1300, 1)
    cube(actors, "Rive_Sud", -585, 250, -0.5, 1230, 1300, 1)
    for i, y in enumerate(BRIDGES_Y):
        cube(actors, "Pont_%d" % (i + 1), 50, y, -0.5, 44, 10, 1)
    cube(actors, "Tamise_Eau", 50, 250, -40, 60, 1300, 1)  # repère visuel sous le niveau

    # Lumières
    actors.spawn_actor_from_class(unreal.DirectionalLight, unreal.Vector(0, 0, 3000), unreal.Rotator(0, -45, 30))
    actors.spawn_actor_from_class(unreal.SkyLight, unreal.Vector(0, 0, 3000))
    actors.spawn_actor_from_class(unreal.SkyAtmosphere, unreal.Vector(0, 0, 0))

    # Secteurs, repères et déclencheurs de cinématiques
    for pid, (x, y, scene) in SECTORS.items():
        volume = actors.spawn_actor_from_class(unreal.LHCSectorVolume, unreal.Vector(x * 100, y * 100, 0))
        volume.set_editor_property("place_id", pid)
        volume.set_actor_label("Secteur_" + pid)
        cube(actors, "Repere_" + pid, x, y, 10, 3, 3, 20)
        trigger = actors.spawn_actor_from_class(unreal.LHCCutsceneTrigger, unreal.Vector(x * 100, (y + 20) * 100, 150))
        trigger.set_editor_property("scene_id", scene)
        trigger.set_actor_label("Cinematique_%s_%s" % (scene, pid))
        box = trigger.get_component_by_class(unreal.BoxComponent)
        if box:
            box.set_editor_property("box_extent", unreal.Vector(600, 600, 300))

    # Départ au Centre, à l'écart du déclencheur D14
    actors.spawn_actor_from_class(unreal.PlayerStart, unreal.Vector(300 * 100, -30 * 100, 100))

    levels.save_current_level()
    log("niveau %s enregistré" % MAP)


import_tables()
build_level()
log("terminé : appuyez sur Play (Alt+P)")
