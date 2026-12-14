"""Télécharge et convertit Londres : tuiles de 500 m (T_i_j.json), la Tamise et les monuments.

python -m tools.london_data.build --out unreal/LesHeuresCreuses/Content/Londres [--force]
Les blocs téléchargés sont mis en cache dans <out>/_cache : une relance reprend où elle s'était arrêtée.
"""
import argparse
import glob
import json
import os
import sys
import time

from tools.london_data.convert import convert
from tools.london_data.fetch import river_query, run_query, sector_query
from tools.london_data.landmarks import all_prims
from tools.london_data.sectors import SECTORS, bbox_around
from tools.london_data.tiles import assign, tile_name

# Zone continue : de Westminster à Rotherhithe (sud, ouest, nord, est)
CENTRAL = (51.488, -0.138, 51.522, -0.040)
STEP_LAT, STEP_LON = 0.011, 0.0175  # blocs d'environ 1,2 km
EXTRA_PATCHES = {"P6": 600.0, "P1": 600.0}  # Deptford et Eltham, hors de la zone continue


def central_chunks():
    s0, w0, n0, e0 = CENTRAL
    chunks, i, lat = [], 0, s0
    while lat < n0:
        lon = w0
        while lon < e0:
            chunks.append(("c_%d" % i, (lat, lon, min(lat + STEP_LAT, n0), min(lon + STEP_LON, e0))))
            i += 1
            lon += STEP_LON
        lat += STEP_LAT
    return chunks


def all_chunks():
    chunks = central_chunks()
    for sid, half in EXTRA_PATCHES.items():
        _, lat, lon, _ = SECTORS[sid]
        chunks.append(("p_" + sid, bbox_around(lat, lon, half)))
    return chunks


def build(out_dir, force=False, log=print):
    cache = os.path.join(out_dir, "_cache")
    os.makedirs(cache, exist_ok=True)
    chunks = all_chunks()
    for n, (name, bbox) in enumerate(chunks, 1):
        path = os.path.join(cache, name + ".json")
        if os.path.exists(path) and not force:
            continue
        log("bloc %d/%d (%s) : téléchargement…" % (n, len(chunks), name))
        data = convert(run_query(sector_query(bbox)))
        with open(path, "w", encoding="utf-8") as handle:
            json.dump(data, handle, separators=(",", ":"))
        log("  %d bâtiments, %d rues" % (len(data["buildings"]), len(data["roads"])))
        time.sleep(2)

    tiles, seen = {}, set()
    for path in sorted(glob.glob(os.path.join(cache, "*.json"))):
        with open(path, encoding="utf-8") as handle:
            assign(json.load(handle), tiles, seen)
    for old in glob.glob(os.path.join(out_dir, "T_*.json")) + glob.glob(os.path.join(out_dir, "P[0-9].json")):
        os.remove(old)
    for tile, content in tiles.items():
        with open(os.path.join(out_dir, tile_name(tile)), "w", encoding="utf-8") as handle:
            json.dump(content, handle, separators=(",", ":"))
    log("%d tuiles écrites" % len(tiles))

    river_path = os.path.join(out_dir, "Thames.json")
    if force or not os.path.exists(river_path):
        lats = [v[1] for v in SECTORS.values()]
        lons = [v[2] for v in SECTORS.values()]
        log("Tamise : téléchargement…")
        rivers = convert(run_query(river_query((min(lats) - .02, min(lons) - .02, max(lats) + .02, max(lons) + .02))))
        with open(river_path, "w", encoding="utf-8") as handle:
            json.dump({"rivers": rivers["rivers"]}, handle, separators=(",", ":"))
    with open(os.path.join(out_dir, "Landmarks.json"), "w", encoding="utf-8") as handle:
        json.dump({"prims": all_prims()}, handle, separators=(",", ":"))
    log("monuments écrits")


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("--out", required=True)
    parser.add_argument("--force", action="store_true")
    args = parser.parse_args()
    try:
        build(args.out, args.force)
    except RuntimeError as exc:
        print(exc, file=sys.stderr)
        sys.exit(1)
