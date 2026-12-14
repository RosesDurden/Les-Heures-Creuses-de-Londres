from tools.london_data.landmarks import all_prims, big_ben, clear_zones, london_eye, shard, st_pauls, tower_bridge
from tools.london_data.sectors import project
from tools.london_data.tiles import assign, split_polyline, tile_name, tile_of


def test_tile_of_handles_negatives():
    assert tile_of(10, 10) == (0, 0)
    assert tile_of(-1, 499) == (-1, 0)
    assert tile_of(500, -500.1) == (1, -2)
    assert tile_name((-1, 2)) == "T_-1_2.json"


def test_split_polyline_cuts_at_tile_borders_and_keeps_continuity():
    runs = split_polyline([[100, 100], [400, 100], [700, 100], [900, 100]])
    assert [t for t, _ in runs] == [(0, 0), (1, 0)]
    assert runs[0][1] == [[100, 100], [400, 100]] and runs[1][1] == [[400, 100], [700, 100], [900, 100]]


def test_assign_dedups_by_osm_id():
    conv = {"buildings": [{"id": 1, "h": 9, "p": [[10, 10], [20, 10], [20, 20]]}],
            "roads": [{"id": 5, "w": 6, "p": [[0, 0], [10, 0]]}]}
    tiles, seen = {}, set()
    assign(conv, tiles, seen)
    assign(conv, tiles, seen)
    assert len(tiles[(0, 0)]["buildings"]) == 1 and len(tiles[(0, 0)]["roads"]) == 1


def test_landmark_primitives_are_well_formed():
    prims = all_prims()
    assert len(prims) > 80
    for p in prims:
        if p["k"] == "frustum":
            assert len(p["b"]) == len(p["t"]) >= 3 and p["z1"] > p["z0"]
        else:
            assert p["k"] == "box8" and len(p["v"]) == 8 and all(len(v) == 3 for v in p["v"])


def test_heights_and_positions():
    assert max(p["z1"] for p in big_ben()) == 96
    assert max(p["z1"] for p in shard()) == 310
    assert max(p["z1"] for p in tower_bridge()) == 65
    assert max(p["z1"] for p in st_pauls()) >= 76
    eye_z = [v[2] for p in london_eye() if p["k"] == "box8" for v in p["v"]]
    assert 120 < max(eye_z) < 135 and min(eye_z) < 8
    # Big Ben se trouve à l'ouest et au sud de Tower Bridge
    bx, by = project(51.50072, -0.12443)
    tx, ty = project(51.50552, -0.07540)
    assert by < ty and bx < tx


def test_clear_zones_cover_landmarks():
    assert len(clear_zones()) == 5
