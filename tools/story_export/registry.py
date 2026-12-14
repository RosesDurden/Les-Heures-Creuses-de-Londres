"""Parse les tableaux Markdown (décisions, indices, chapitres)."""
import re
from dataclasses import dataclass


@dataclass(frozen=True)
class DecisionRow:
    key: str
    location: str
    values: list


@dataclass(frozen=True)
class ClueRow:
    id: str
    title: str
    access: str
    conclusion: str
    limit: str


@dataclass(frozen=True)
class ChapterRow:
    id: str
    title: str
    day: str
    minutes: int
    decisions: str


def _table_after(text, heading):
    """Cellules des lignes du premier tableau suivant `heading` (en-tête exclu)."""
    lines = text.replace("\r\n", "\n").split("\n")
    start = next(i for i, l in enumerate(lines) if l.strip() == heading)
    rows = []
    for l in lines[start + 1:]:
        if l.startswith("|"):
            cells = [c.strip() for c in l.strip().strip("|").split("|")]
            if not set("".join(cells)) <= set("-: "):
                rows.append(cells)
        elif rows:
            break
    return rows[1:]  # première ligne = en-tête


def _plain(cell):
    return re.sub(r"\*\*|`|\[([^\]]*)\]\([^)]*\)", lambda m: m.group(1) or "", cell)


def parse_decisions(text):
    return [DecisionRow(c[0], c[1], re.findall(r"`([^`]+)`", c[2]))
            for c in _table_after(text, "## Registre en ordre de jeu")]


def parse_clues(text):
    out = []
    for c in _table_after(text, "## Registre"):
        cid, _, title = c[0].partition(" · ")
        out.append(ClueRow(cid.strip(), title.strip(), c[1], c[2], c[3]))
    return out


def parse_chapters(text):
    out = []
    for c in _table_after(text, "## Semaine jouable"):
        if "Partie principale" in c[0]:
            continue
        out.append(ChapterRow(f"CH{len(out)}", _plain(c[0]), _plain(c[1]),
                              int(re.search(r"\d+", c[2]).group()),
                              _plain(c[3])))
    return out


@dataclass(frozen=True)
class PlaceRow:
    id: str
    sector: str
    build: str
    action: str
    transformation: str


@dataclass(frozen=True)
class RelationRow:
    id: str
    moment: str
    initiative: str
    gabriel: str
    sofia: str


@dataclass(frozen=True)
class MissionRow:
    id: str
    title: str
    minutes: int
    when: str
    who: str
    trace: str


def parse_places(text):
    return [PlaceRow(f"P{i}", *(_plain(c) for c in cells[:4]))
            for i, cells in enumerate(_table_after(text, "## Huit espaces récurrents"), 1)]


def parse_relations(text):
    heading = "## Gabriel et Sofia · Le désir précède le premier délit"
    return [RelationRow(f"R{i}", *(_plain(c) for c in cells[:4]))
            for i, cells in enumerate(_table_after(text, heading), 1)]


def parse_missions(text):
    lines = text.replace("\r\n", "\n").split("\n")
    out = []
    for i, line in enumerate(lines):
        m = re.match(r"^## (M\d+) · (.+)$", line)
        if not m:
            continue
        meta = next(l for l in lines[i + 1:] if l.startswith("**"))
        parts = [p.strip() for p in meta.strip("*").split(" · ")]
        out.append(MissionRow(
            m.group(1), m.group(2).strip(),
            int(re.search(r"\d+", parts[0]).group()),
            parts[1], " · ".join(parts[2:-1]),
            parts[-1].removeprefix("Trace ").strip()))
    return out
