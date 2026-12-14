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
