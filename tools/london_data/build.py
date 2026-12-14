"""Télécharge et convertit Londres : un fichier JSON par secteur + la Tamise.

python -m tools.london_data.build --out unreal/LesHeuresCreuses/Content/Londres [--only P3] [--force]
"""
import argparse
import json
import os
import sys
import time

from tools.london_data.convert import convert
from tools.london_data.fetch import river_query, run_query, sector_query
from tools.london_data.sectors import SECTORS, bbox_around

HALF_SIZE_M = 400.0  # chaque secteur : carré de 800 m de côté


def build(out_dir, only=None, force=False, log=print):
    os.makedirs(out_dir, exist_ok=True)
    jobs = [(sid, sector_query(bbox_around(lat, lon, HALF_SIZE_M)))
            for sid, (_, lat, lon, _) in SECTORS.items() if only in (None, sid)]
    if only in (None, "Thames"):
        lats = [v[1] for v in SECTORS.values()]
        lons = [v[2] for v in SECTORS.values()]
        jobs.append(("Thames", river_query((min(lats) - .02, min(lons) - .02, max(lats) + .02, max(lons) + .02))))
    for name, query in jobs:
        path = os.path.join(out_dir, name + ".json")
        if os.path.exists(path) and not force:
            log("%s : déjà présent" % name)
            continue
        log("%s : téléchargement…" % name)
        data = convert(run_query(query))
        with open(path, "w", encoding="utf-8") as handle:
            json.dump(data, handle, separators=(",", ":"))
        log("%s : %d bâtiments, %d rues, %d tronçons de fleuve" % (
            name, len(data["buildings"]), len(data["roads"]), len(data["rivers"])))
        time.sleep(2)


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("--out", required=True)
    parser.add_argument("--only")
    parser.add_argument("--force", action="store_true")
    args = parser.parse_args()
    try:
        build(args.out, args.only, args.force)
    except RuntimeError as exc:
        print(exc, file=sys.stderr)
        sys.exit(1)
