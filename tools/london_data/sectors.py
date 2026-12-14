"""Les huit secteurs placés sur la vraie géographie de Londres (lat, lon).

Positions choisies à la main (stations / places repères), à ajuster si besoin.
L'origine du plan est Blackfriars (P2). Repère local en mètres : x = nord, y = est.
"""
import math

ORIGIN = (51.5120, -0.1045)  # Blackfriars

# id: (nom, latitude, longitude, scène de cinématique)
SECTORS = {
    "P1": ("Eltham", 51.4528, 0.0520, "D08"),
    "P2": ("Blackfriars", 51.5120, -0.1045, "D01"),
    "P3": ("Southwark", 51.5045, -0.0865, "D02"),
    "P4": ("Bermondsey", 51.4979, -0.0637, "D03"),
    "P5": ("Rotherhithe", 51.5010, -0.0520, "D09"),
    "P6": ("Deptford", 51.4793, -0.0263, "D11"),
    "P7": ("Rive sud, vers Waterloo", 51.5031, -0.1132, "D07"),
    "P8": ("Centre, au nord du fleuve", 51.5110, -0.1200, "D14"),
}

M_PER_DEG_LAT = 111320.0


def project(lat, lon, origin=ORIGIN):
    """(lat, lon) -> (x nord, y est) en mètres autour de l'origine."""
    x = (lat - origin[0]) * M_PER_DEG_LAT
    y = (lon - origin[1]) * M_PER_DEG_LAT * math.cos(math.radians(origin[0]))
    return x, y


def sector_xy(sector_id):
    _, lat, lon, _ = SECTORS[sector_id]
    return project(lat, lon)


def bbox_around(lat, lon, half_m):
    """(sud, ouest, nord, est) d'un carré de côté 2*half_m centré sur le point."""
    dlat = half_m / M_PER_DEG_LAT
    dlon = half_m / (M_PER_DEG_LAT * math.cos(math.radians(lat)))
    return (lat - dlat, lon - dlon, lat + dlat, lon + dlon)
