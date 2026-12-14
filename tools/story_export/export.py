"""CLI : python -m tools.story_export.export --src docs/histoire --out <dossier>"""
import argparse
import csv
from dataclasses import asdict
from pathlib import Path

from tools.story_export.dialogues import parse_dialogues
from tools.story_export.registry import (
    parse_chapters, parse_clues, parse_decisions, parse_missions, parse_places,
    parse_relations)


def write_csv(path, fieldnames, rows):
    path = Path(path)
    path.parent.mkdir(parents=True, exist_ok=True)
    with path.open("w", encoding="utf-8", newline="") as f:
        w = csv.DictWriter(f, fieldnames=fieldnames, quoting=csv.QUOTE_ALL,
                           lineterminator="\n")
        w.writeheader()
        w.writerows(rows)


def _read(src, name):
    return (Path(src) / name).read_text(encoding="utf-8")


def export_all(src, out):
    out = Path(out)
    dialogues = [
        {"Name": f"{r.scene_id}_{r.order:03d}", "SceneId": r.scene_id,
         "SceneTitle": r.scene_title, "Order": r.order, "Kind": r.kind,
         "Speaker": r.speaker, "Condition": r.condition, "Text": r.text}
        for r in parse_dialogues(_read(src, "05-dialogues.md"))]
    write_csv(out / "DT_Dialogues.csv",
              ["Name", "SceneId", "SceneTitle", "Order", "Kind", "Speaker",
               "Condition", "Text"], dialogues)
    write_csv(out / "DT_Decisions.csv", ["Name", "Location", "Values"],
              [{"Name": d.key, "Location": d.location,
                "Values": "|".join(d.values)}
               for d in parse_decisions(_read(src, "14-choix-consequences.md"))])
    write_csv(out / "DT_Clues.csv",
              ["Name", "Title", "Access", "Conclusion", "Limit"],
              [{"Name": c.id, "Title": c.title, "Access": c.access,
                "Conclusion": c.conclusion, "Limit": c.limit}
               for c in parse_clues(_read(src, "17-indices.md"))])
    write_csv(out / "DT_Chapters.csv",
              ["Name", "Title", "Day", "Minutes", "Decisions"],
              [{"Name": c.id, "Title": c.title, "Day": c.day,
                "Minutes": c.minutes, "Decisions": c.decisions}
               for c in parse_chapters(_read(src, "06-chronologie.md"))])

    write_csv(out / "DT_Places.csv",
              ["Name", "Sector", "Build", "Action", "Transformation"],
              [{"Name": r.id, "Sector": r.sector, "Build": r.build,
                "Action": r.action, "Transformation": r.transformation}
               for r in parse_places(_read(src, "15-londres.md"))])
    write_csv(out / "DT_Relations.csv",
              ["Name", "Moment", "Initiative", "Gabriel", "Sofia"],
              [{"Name": r.id, "Moment": r.moment, "Initiative": r.initiative,
                "Gabriel": r.gabriel, "Sofia": r.sofia}
               for r in parse_relations(_read(src, "16-relations.md"))])
    write_csv(out / "DT_Missions.csv",
              ["Name", "Title", "Minutes", "When", "Who", "Trace"],
              [{"Name": r.id, "Title": r.title, "Minutes": r.minutes,
                "When": r.when, "Who": r.who, "Trace": r.trace}
               for r in parse_missions(_read(src, "18-missions-secondaires.md"))])


if __name__ == "__main__":
    p = argparse.ArgumentParser()
    p.add_argument("--src", default="docs/histoire")
    p.add_argument("--out", default="story-data")
    a = p.parse_args()
    export_all(a.src, a.out)
