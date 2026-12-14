from tools.london_data.convert import building_height, convert
from tools.london_data.sectors import ORIGIN, SECTORS, bbox_around, project, sector_xy


def way(tags, coords):
    return {"type": "way", "tags": tags, "geometry": [{"lat": a, "lon": b} for a, b in coords]}


def test_origin_projects_to_zero_and_north_is_positive_x():
    assert project(*ORIGIN) == (0.0, 0.0)
    x, y = project(ORIGIN[0] + 0.001, ORIGIN[1] + 0.001)
    assert x > 100 and y > 60


def test_sectors_ordered_geography():
    # Eltham est loin au sud-est de Blackfriars ; Southwark est au sud du fleuve (x plus petit)
    x1, y1 = sector_xy("P1")
    assert x1 < -6000 and y1 > 10000
    assert sector_xy("P3")[0] < sector_xy("P2")[0]


def test_building_heights():
    assert building_height({"height": "12.5 m"}) == 12.5
    assert building_height({"building:levels": "4"}) == 12.8
    assert building_height({}) == 9.0
    assert building_height({"height": "1000"}) == 250.0


def test_convert_buildings_roads_rivers():
    cx, cy = 51.5200, -0.0900  # loin de tout secteur
    sq = [(cx, cy), (cx, cy + .0002), (cx + .0002, cy + .0002), (cx + .0002, cy), (cx, cy)]
    data = {"elements": [
        way({"building": "yes", "height": "20"}, sq),
        way({"highway": "residential"}, [(cx, cy), (cx + .001, cy)]),
        way({"highway": "primary", "tunnel": "yes"}, [(cx, cy), (cx + .001, cy)]),
        way({"highway": "proposed"}, [(cx, cy), (cx + .001, cy)]),
        way({"waterway": "river", "name": "River Thames"}, [(cx, cy), (cx + .01, cy)]),
        {"type": "node", "id": 1},
    ]}
    out = convert(data)
    assert len(out["buildings"]) == 1 and out["buildings"][0]["h"] == 20.0
    assert len(out["buildings"][0]["p"]) == 4  # point de fermeture retiré
    assert [r["w"] for r in out["roads"]] == [6]
    assert out["rivers"][0]["w"] == 250


def test_buildings_near_a_sector_center_are_cleared():
    lat, lon = SECTORS["P4"][1], SECTORS["P4"][2]
    sq = [(lat, lon), (lat, lon + .0001), (lat + .0001, lon + .0001), (lat + .0001, lon)]
    assert convert({"elements": [way({"building": "yes"}, sq)]})["buildings"] == []


def test_bbox_is_centered_and_square_in_meters():
    s, w, n, e = bbox_around(51.5, -0.1, 400)
    assert abs((s + n) / 2 - 51.5) < 1e-9 and abs((w + e) / 2 + 0.1) < 1e-9
    assert abs((n - s) * 111320 - 800) < 1
