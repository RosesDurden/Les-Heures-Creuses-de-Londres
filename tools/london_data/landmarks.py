"""Monuments modélisés à la main (volumes simples) à leur position réelle.

Primitives (mètres, x nord / y est / z haut) :
  {"k": "frustum", "b": [[x,y]..], "t": [[x,y]..], "z0": f, "z1": f}  contour bas -> contour haut (même nombre de points)
  {"k": "box8", "v": [[x,y,z] * 8]}  indices bit a*4+b*2+c (a : extrémité, b/c : côtés de la section)
"""
import math

from tools.london_data.sectors import project

# (lat, lon) des monuments
BIG_BEN = (51.50072, -0.12443)
VICTORIA_TOWER = (51.49795, -0.12525)
LONDON_EYE = (51.50326, -0.11957)
TOWER_BRIDGE = (51.50552, -0.07540)
SHARD = (51.50450, -0.08650)
GHERKIN = (51.51449, -0.08034)
ST_PAULS = (51.51380, -0.09840)

# zones où l'on retire les bâtiments OpenStreetMap (x, y, rayon) pour ne pas les superposer
CLEAR_LATLON = [(BIG_BEN, 18), (VICTORIA_TOWER, 22), (SHARD, 35), (GHERKIN, 25), (ST_PAULS, 90)]


def clear_zones():
    return [(*project(*p), r) for p, r in CLEAR_LATLON]


def rect(cx, cy, size_x, size_y, rot_deg=0.0):
    pts = []
    a = math.radians(rot_deg)
    for dx, dy in ((-1, -1), (-1, 1), (1, 1), (1, -1)):
        px, py = dx * size_x / 2, dy * size_y / 2
        pts.append([round(cx + px * math.cos(a) - py * math.sin(a), 2),
                    round(cy + px * math.sin(a) + py * math.cos(a), 2)])
    return pts


def circle(cx, cy, r, n=16):
    return [[round(cx + r * math.cos(2 * math.pi * i / n), 2), round(cy + r * math.sin(2 * math.pi * i / n), 2)]
            for i in range(n)]


def frustum(bottom, top, z0, z1):
    assert len(bottom) == len(top) and len(bottom) >= 3
    return {"k": "frustum", "b": bottom, "t": top, "z0": z0, "z1": z1}


def beam(p0, p1, width):
    """Poutre de section carrée entre deux points 3D."""
    d = [p1[i] - p0[i] for i in range(3)]
    length = math.sqrt(sum(c * c for c in d)) or 1.0
    d = [c / length for c in d]
    ref = (0.0, 0.0, 1.0) if abs(d[2]) < 0.9 else (1.0, 0.0, 0.0)
    u = [d[1] * ref[2] - d[2] * ref[1], d[2] * ref[0] - d[0] * ref[2], d[0] * ref[1] - d[1] * ref[0]]
    un = math.sqrt(sum(c * c for c in u)) or 1.0
    u = [c / un for c in u]
    v = [d[1] * u[2] - d[2] * u[1], d[2] * u[0] - d[0] * u[2], d[0] * u[1] - d[1] * u[0]]
    verts = []
    for a in (p0, p1):
        for b in (-1, 1):
            for c in (-1, 1):
                verts.append([round(a[i] + u[i] * b * width / 2 + v[i] * c * width / 2, 2) for i in range(3)])
    return {"k": "box8", "v": verts}


def tower(cx, cy, stages):
    """stages : (taille_bas, taille_haut, z0, z1) pour des sections carrées empilées."""
    return [frustum(rect(cx, cy, b, b), rect(cx, cy, t, t), z0, z1) for b, t, z0, z1 in stages]


def big_ben():
    x, y = project(*BIG_BEN)
    return tower(x, y, [(15, 15, 0, 52), (17, 17, 52, 66), (14, 14, 66, 74), (14, 1.5, 74, 96)])


def victoria_tower():
    x, y = project(*VICTORIA_TOWER)
    return tower(x, y, [(24, 24, 0, 75), (24, 3, 75, 98.5)])


def london_eye():
    cx, cy = project(*LONDON_EYE)
    hub_z, radius, n = 67.0, 60.0, 32
    ring = [(cx + radius * math.cos(2 * math.pi * i / n), cy, hub_z + radius * math.sin(2 * math.pi * i / n)) for i in range(n)]
    prims = [beam(ring[i], ring[(i + 1) % n], 2.5) for i in range(n)]
    prims += [beam((cx, cy, hub_z), ring[i], 0.5) for i in range(0, n, 2)]
    for side in (-1, 1):  # jambes en A
        prims.append(beam((cx + side * 35, cy - 6, 0), (cx, cy - 1, hub_z), 3))
        prims.append(beam((cx + side * 35, cy + 6, 0), (cx, cy + 1, hub_z), 3))
    return prims


def tower_bridge():
    cx, cy = project(*TOWER_BRIDGE)
    prims = []
    for side in (-1, 1):  # deux tours dans le fleuve, 61 m entre axes, pont orienté nord-sud
        prims += tower(cx + side * 30.5, cy, [(18, 18, -5, 45), (18, 12, 45, 65)])
    prims.append(frustum(rect(cx, cy, 43, 5), rect(cx, cy, 43, 5), 34, 37))  # passerelle haute
    return prims


def shard():
    x, y = project(*SHARD)
    sizes = [(0, 49), (100, 33), (200, 20), (280, 8), (310, 1.5)]
    return [frustum(rect(x, y, a, a), rect(x, y, b, b), za, zb)
            for (za, a), (zb, b) in zip(sizes, sizes[1:])]


def gherkin():
    x, y = project(*GHERKIN)
    profile = [(0, 10), (20, 15), (60, 25), (100, 23), (140, 14), (165, 6), (180, 1)]
    return [frustum(circle(x, y, a), circle(x, y, b), za, zb)
            for (za, a), (zb, b) in zip(profile, profile[1:])]


def st_pauls():
    x, y = project(*ST_PAULS)
    prims = [frustum(rect(x, y, 30, 110), rect(x, y, 30, 110), 0, 28)]
    drum = [(28, 17), (45, 17), (52, 15), (60, 10), (66, 4), (76, 3)]
    prims += [frustum(circle(x, y, a), circle(x, y, b), za, zb) for (za, a), (zb, b) in zip(drum, drum[1:])]
    for side in (-1, 1):
        prims += tower(x + side * 14, y - 48, [(9, 9, 0, 40), (9, 6, 40, 55)])
    return prims


def all_prims():
    return big_ben() + victoria_tower() + london_eye() + tower_bridge() + shard() + gherkin() + st_pauls()
