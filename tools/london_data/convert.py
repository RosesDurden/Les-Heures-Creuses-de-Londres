"""Réponse Overpass (out geom) -> JSON compact pour le jeu (mètres, x nord / y est)."""
import re

from tools.london_data.sectors import SECTORS, project, sector_xy

ROAD_WIDTHS = {
    "motorway": 14, "trunk": 12, "primary": 10, "secondary": 9, "tertiary": 8,
    "residential": 6, "unclassified": 6, "living_street": 5, "service": 4,
    "pedestrian": 5, "footway": 2.5, "path": 2.5, "cycleway": 3, "steps": 2.5,
}
CLEAR_RADIUS_M = 30.0  # place dégagée autour du centre de chaque secteur


def _number(text):
    match = re.search(r"-?\d+(?:[.,]\d+)?", str(text))
    return float(match.group().replace(",", ".")) if match else None


def building_height(tags):
    height = _number(tags["height"]) if "height" in tags else None
    if height is None and "building:levels" in tags:
        levels = _number(tags["building:levels"])
        if levels is not None:
            height = levels * 3.2
    if height is None:
        height = 9.0
    return round(min(max(height, 3.0), 250.0), 1)


def _points(element):
    pts = []
    for node in element.get("geometry") or []:
        x, y = project(node["lat"], node["lon"])
        pts.append([round(x, 1), round(y, 1)])
    return pts


def _near_a_sector_center(points):
    centers = [sector_xy(sid) for sid in SECTORS]
    for x, y in points:
        for cx, cy in centers:
            if (x - cx) ** 2 + (y - cy) ** 2 < CLEAR_RADIUS_M ** 2:
                return True
    return False


def convert(overpass):
    """Retourne {"buildings": [...], "roads": [...], "rivers": [...]}."""
    out = {"buildings": [], "roads": [], "rivers": []}
    for el in overpass.get("elements", []):
        if el.get("type") != "way":
            continue
        tags = el.get("tags", {})
        pts = _points(el)
        if "building" in tags:
            if len(pts) > 1 and pts[0] == pts[-1]:
                pts = pts[:-1]
            if len(pts) >= 3 and not _near_a_sector_center(pts):
                out["buildings"].append({"h": building_height(tags), "p": pts})
        elif "highway" in tags and len(pts) >= 2:
            width = ROAD_WIDTHS.get(tags["highway"])
            if width is None or tags.get("tunnel") in ("yes", "culvert"):
                continue
            out["roads"].append({"w": width, "p": pts})
        elif tags.get("waterway") == "river" and len(pts) >= 2:
            width = 250 if "Thames" in tags.get("name", "") else 30
            out["rivers"].append({"w": width, "p": pts})
    return out
