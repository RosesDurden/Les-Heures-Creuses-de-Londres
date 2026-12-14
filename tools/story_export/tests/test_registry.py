from pathlib import Path

from tools.story_export.registry import parse_chapters, parse_clues, parse_decisions

DOCS = Path(__file__).parents[3] / "docs" / "histoire"


def read(name):
    return (DOCS / name).read_text(encoding="utf-8")


def test_decisions_nine_keys_in_play_order():
    rows = parse_decisions(read("14-choix-consequences.md"))
    assert [r.key for r in rows] == list("ABCD") + ["S", "E", "F", "G", "H"]
    by_key = {r.key: r for r in rows}
    assert by_key["G"].values == ["refus", "poste", "argent"]
    assert by_key["H"].values == ["tribune", "loge", "retrait"]
    assert by_key["A"].values == ["collectif", "trajet"]


def test_clues_start_with_papier_rose():
    rows = parse_clues(read("17-indices.md"))
    assert rows[0].id == "I01"
    assert rows[0].title == "Papier rose"
    assert len({r.id for r in rows}) == len(rows)


def test_chapters_main_part_455_minutes():
    rows = parse_chapters(read("06-chronologie.md"))
    assert [r.id for r in rows] == [f"CH{n}" for n in range(8)]
    assert rows[1].title == "La pause" and rows[1].minutes == 65
    assert sum(r.minutes for r in rows) == 455
