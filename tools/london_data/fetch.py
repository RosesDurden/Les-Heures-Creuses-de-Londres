"""Téléchargement Overpass (OpenStreetMap, © contributeurs OpenStreetMap, licence ODbL)."""
import json
import time
import urllib.parse
import urllib.request

ENDPOINTS = (
    "https://overpass-api.de/api/interpreter",
    "https://overpass.kumi.systems/api/interpreter",
)


def sector_query(bbox):
    s, w, n, e = bbox
    box = "%.6f,%.6f,%.6f,%.6f" % (s, w, n, e)
    return ('[out:json][timeout:120];(way["building"](%s);way["highway"](%s););out geom;' % (box, box))


def river_query(bbox):
    s, w, n, e = bbox
    box = "%.6f,%.6f,%.6f,%.6f" % (s, w, n, e)
    return '[out:json][timeout:120];way["waterway"="river"]["name"~"Thames"](%s);out geom;' % box


def run_query(query, retries=2):
    data = urllib.parse.urlencode({"data": query}).encode("utf-8")
    last = None
    for attempt in range(retries + 1):
        for url in ENDPOINTS:
            try:
                request = urllib.request.Request(url, data=data, headers={"User-Agent": "game-dev-prototype"})
                with urllib.request.urlopen(request, timeout=180) as response:
                    return json.loads(response.read().decode("utf-8"))
            except Exception as exc:  # réseau, quota, serveur occupé
                last = exc
                time.sleep(5 * (attempt + 1))
    raise RuntimeError("Overpass indisponible : %s" % last)
