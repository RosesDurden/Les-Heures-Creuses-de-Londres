"""Parse docs/histoire/05-dialogues.md en lignes de dialogue."""
import re
from dataclasses import dataclass

SCENE_RE = re.compile(r"^## (D\d{2}) · (.+)$")
SPEAKER_RE = re.compile(r"^\*\*(.+?)\*\* — (.*)$")
BOLD_ONLY_RE = re.compile(r"^\*\*(.+?)\*\*$")
ITALIC_RE = re.compile(r"^\*([^*].*)\*$")
TRIP_RE = re.compile(r"^— (.*)$")
RESET_LABELS = ("Reprise", "Tronc commun")


@dataclass(frozen=True)
class DialogueRow:
    scene_id: str
    scene_title: str
    order: int
    kind: str  # heading_note | line | stage | branch
    speaker: str
    condition: str
    text: str


def parse_dialogues(text: str) -> list[DialogueRow]:
    rows: list[DialogueRow] = []
    scene_id = scene_title = ""
    mode = None  # "scene" | "souv" | "traj" | None
    counters = {"souv": 0, "traj": 0}
    order = 0
    condition = ""

    def add(kind, speaker, body):
        nonlocal order
        order += 1
        rows.append(DialogueRow(scene_id, scene_title, order, kind, speaker,
                                condition, body.strip()))

    for raw in text.replace("\r\n", "\n").split("\n"):
        line = raw.strip()
        if not line:
            continue
        m = SCENE_RE.match(line)
        if m:
            scene_id, scene_title = m.group(1), m.group(2)
            mode, order, condition = "scene", 0, ""
            continue
        if line.startswith("## "):
            mode = {"Deux souvenirs": "souv",
                    "Conversations de trajet": "traj"}.get(line[3:].strip())
            scene_id = scene_title = ""
            order, condition = 0, ""
            continue
        if mode is None:
            continue
        m = BOLD_ONLY_RE.match(line)
        if m:
            label = m.group(1)
            if mode in ("souv", "traj"):
                counters[mode] += 1
                prefix = "SOUV" if mode == "souv" else "TRAJ"
                scene_id, scene_title = f"{prefix}{counters[mode]}", label
                order, condition = 0, ""
            elif label.startswith(RESET_LABELS):
                condition = ""
            else:
                condition = label
                add("branch", "", label)
            continue
        if not scene_id:
            continue
        m = SPEAKER_RE.match(line)
        if m:
            add("line", m.group(1), m.group(2))
            continue
        m = TRIP_RE.match(line)
        if m:
            add("line", "", m.group(1))
            continue
        m = ITALIC_RE.match(line)
        if m:
            add("heading_note" if order == 0 else "stage", "", m.group(1))
            continue
        if rows and rows[-1].scene_id == scene_id and rows[-1].kind == "line":
            prev = rows[-1]
            rows[-1] = DialogueRow(prev.scene_id, prev.scene_title, prev.order,
                                   prev.kind, prev.speaker, prev.condition,
                                   f"{prev.text} {line}")
    return rows
