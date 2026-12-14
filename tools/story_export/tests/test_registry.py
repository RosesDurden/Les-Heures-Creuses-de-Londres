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


def test_places_eight_recurring_spaces():
    from tools.story_export.registry import parse_places

    rows = parse_places(read("15-londres.md"))
    assert len(rows) == 8
    assert rows[0].id == "P1" and rows[0].sector == "Eltham"
    assert [r.sector for r in rows][3] == "Bermondsey"
    assert all(r.build and r.action and r.transformation for r in rows)


def test_relations_seven_moments_between_gabriel_and_sofia():
    from tools.story_export.registry import parse_relations

    rows = parse_relations(read("16-relations.md"))
    assert len(rows) == 7
    assert rows[0].id == "R1" and rows[0].moment == "Le marchepied"
    assert rows[-1].moment == "Le cinéma"


def test_missions_four_with_trace_flags_and_95_minutes():
    from tools.story_export.registry import parse_missions

    rows = parse_missions(read("18-missions-secondaires.md"))
    assert [r.id for r in rows] == ["M1", "M2", "M3", "M4"]
    assert [r.trace for r in rows] == ["FACADE", "LACETS", "ATELIER", "CADRE"]
    assert rows[0].title == "Le fromage de Fulham"
    assert rows[0].minutes == 20
    assert rows[0].when.startswith("Mercredi à midi")
    assert sum(r.minutes for r in rows) == 95
