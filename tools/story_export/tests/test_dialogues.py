from pathlib import Path

from tools.story_export.dialogues import DialogueRow, parse_dialogues

HERE = Path(__file__).parent
MINI = (HERE / "fixtures" / "mini_dialogues.md").read_text(encoding="utf-8")
REAL = HERE.parents[2] / "docs" / "histoire" / "05-dialogues.md"


def scene(rows, scene_id):
    return [r for r in rows if r.scene_id == scene_id]


def test_parse_linear_scene():
    rows = scene(parse_dialogues(MINI), "D01")
    assert len(rows) == 4
    assert rows[0].kind == "heading_note"
    assert rows[1] == DialogueRow(
        "D01", "Une heure de gagnée", 2, "line", "Collègue", "",
        "Il est cinq heures et demie.",
    )
    assert rows[3].kind == "stage"


def test_branch_condition_applies_until_reprise():
    rows = scene(parse_dialogues(MINI), "D02")
    cond = "Si le joueur lui reproche le procédé"
    branch = [r for r in rows if r.kind == "branch"]
    assert [r.text for r in branch] == [cond]
    lines = [r for r in rows if r.kind == "line"]
    assert [r.condition for r in lines] == ["", cond, cond, ""]


def test_memories_and_trips_get_their_own_scene_ids():
    rows = parse_dialogues(MINI)
    souv = scene(rows, "SOUV1")
    assert souv[-1].speaker == "Léa"
    trip = [r for r in scene(rows, "TRAJ1") if r.kind == "line"]
    assert [r.text for r in trip] == [
        "C’est ton pull ou le mien ?",
        "Il est trop petit pour moi.",
    ]


def test_crlf_equals_lf():
    assert parse_dialogues(MINI.replace("\n", "\r\n")) == parse_dialogues(MINI)


def test_real_file_scenes_and_no_empty_line():
    rows = parse_dialogues(REAL.read_text(encoding="utf-8"))
    ids = {r.scene_id for r in rows}
    assert {f"D{n:02d}" for n in range(1, 19)} <= ids
    assert {"SOUV1", "SOUV2"} <= ids
    assert all(r.text.strip() for r in rows)
    assert len({(r.scene_id, r.order) for r in rows}) == len(rows)
