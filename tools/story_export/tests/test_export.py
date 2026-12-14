import csv
from pathlib import Path

from tools.story_export.export import export_all, write_csv

DOCS = Path(__file__).parents[3] / "docs" / "histoire"


def test_csv_roundtrip_with_comma_quote_and_newline(tmp_path):
    value = 'Il dit « oui, "peut-être" »\nsuite'
    path = tmp_path / "t.csv"
    write_csv(path, ["Name", "Text"], [{"Name": "x", "Text": value}])
    with path.open(encoding="utf-8", newline="") as f:
        assert list(csv.DictReader(f))[0]["Text"] == value
    assert not path.read_bytes().startswith(b"\xef\xbb\xbf")


def test_export_all_names_unique_and_counts(tmp_path):
    export_all(DOCS, tmp_path)
    for name in ("DT_Dialogues", "DT_Chapters", "DT_Decisions", "DT_Clues",
                 "DT_Places", "DT_Relations", "DT_Missions"):
        with (tmp_path / f"{name}.csv").open(encoding="utf-8", newline="") as f:
            rows = list(csv.DictReader(f))
        names = [r["Name"] for r in rows]
        assert len(names) == len(set(names)) and names, name
        if name == "DT_Decisions":
            assert len(rows) == 9
            assert {r["Name"]: r["Values"] for r in rows}["G"] == "refus|poste|argent"
        if name == "DT_Dialogues":
            assert len(rows) > 200


def test_export_annexes_counts(tmp_path):
    export_all(DOCS, tmp_path)
    counts = {}
    for name in ("DT_Places", "DT_Relations", "DT_Missions"):
        with (tmp_path / f"{name}.csv").open(encoding="utf-8", newline="") as f:
            counts[name] = len(list(csv.DictReader(f)))
    assert counts == {"DT_Places": 8, "DT_Relations": 7, "DT_Missions": 4}
