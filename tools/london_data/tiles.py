"""Découpe en tuiles de 500 m (repère local) pour le chargement progressif dans le jeu."""
import math

TILE_M = 500.0


def tile_of(x, y):
    return (math.floor(x / TILE_M), math.floor(y / TILE_M))


def tile_name(tile):
    return "T_%d_%d.json" % tile


def split_polyline(points):
    """Découpe une polyligne par tuile : [(tuile, points)] ; chaque tronçon va dans la tuile de son milieu."""
    runs = []
    for a, b in zip(points, points[1:]):
        tile = tile_of((a[0] + b[0]) / 2, (a[1] + b[1]) / 2)
        if runs and runs[-1][0] == tile and runs[-1][1][-1] == a:
            runs[-1][1].append(b)
        else:
            runs.append((tile, [a, b]))
    return runs


def _centroid(points):
    return (sum(p[0] for p in points) / len(points), sum(p[1] for p in points) / len(points))


def assign(converted, tiles, seen):
    """Verse buildings/roads d'une conversion dans `tiles` ({tuile: {"buildings", "roads"}}).
    `seen` : ensemble d'identifiants OSM déjà vus (chevauchement des blocs téléchargés)."""
    for b in converted["buildings"]:
        key = ("b", b.get("id"))
        if b.get("id") is not None and key in seen:
            continue
        seen.add(key)
        tile = tile_of(*_centroid(b["p"]))
        tiles.setdefault(tile, {"buildings": [], "roads": []})["buildings"].append({"h": b["h"], "p": b["p"]})
    for r in converted["roads"]:
        key = ("r", r.get("id"))
        if r.get("id") is not None and key in seen:
            continue
        seen.add(key)
        for tile, pts in split_polyline(r["p"]):
            tiles.setdefault(tile, {"buildings": [], "roads": []})["roads"].append({"w": r["w"], "p": pts})
