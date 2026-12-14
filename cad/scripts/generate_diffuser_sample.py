#!/usr/bin/env python3
"""
Générateur paramétrique d'échantillon STL (diffuseur PLA blanc double diffusion)
pour le pilier LED vertical 4×17 WS2812 (vumeterV2).

Topologie par défaut (basée sur cache_cable_tenon_bas-Body.stl & cover_tenon_haut-Body.stl) :
  - Support pilier : 43.0 mm de large × 14.0 mm d'épaisseur (+ jeu 0.3 mm par côté)
  - 4 bandes WS2812 collées sur la face avant (y = 0)
  - Baffle interne de pré-diffusion : 0.8 mm d'épaisseur à ~12 mm devant les LEDs
  - Dôme externe bombé en PLA blanc : 1.2 mm d'épaisseur à 30 mm devant les LEDs
  - Clips arrière intégrés (lèvres de maintien sur la face arrière du support)
  - Impression 100 % SANS SUPPORT debout en Z (section 2D extrudée sur 80 mm)
"""

import math
import struct
from collections import Counter

# --- Paramètres modifiables (en mm) ---
SAMPLE_HEIGHT = 80.0      # Hauteur de l'échantillon test (mm)
SUPPORT_WIDTH = 40.0      # Largeur des 4 bandeaux / planche bois (mm)
SUPPORT_THICK = 10.0      # Épaisseur de la planche bois (mm)
CLEARANCE = 0.25          # Jeu d'emboîtement par côté (mm) -> 40.5 mm interne

DOME_DEPTH_IN = 30.0      # Distance interne LED -> sommet du dôme externe (mm)
OUTER_WALL = 1.20         # Épaisseur du dôme PLA blanc (3 parois en buse 0.4 mm)
SIDE_WALL = 1.80          # Épaisseur des rebords latéraux (mm)
CLIP_LIP = 0.0            # 0 = pas de rabat arrière, flancs droits sur les chants de la planche

ENABLE_INNER_BAFFLE = True
BAFFLE_Y = 12.0           # Distance LED -> baffle interne de pré-diffusion (mm)
BAFFLE_THICK = 0.80       # Épaisseur du baffle interne (2 parois en buse 0.4 mm)
BAFFLE_ARCH = 2.0         # Légère courbure du baffle interne (mm)

ARC_STEPS = 40            # Résolution de la courbe du dôme (pair)


def cross2(a, b, c):
    return (b[0] - a[0]) * (c[1] - a[1]) - (b[1] - a[1]) * (c[0] - a[0])


def build_extruded_strip(outer_pts, inner_pts, z0, z1, tris):
    """
    Extrude un ruban 2D fermé entre outer_pts[0..N] et inner_pts[0..N]
    (les extrémités 0 et N sont fermées par des faces de bout).
    Garantit une orientation sortante cohérente.
    """
    assert len(outer_pts) == len(inner_pts)
    n = len(outer_pts)

    # Vérifier l'orientation du premier quad pour que +Z soit la normale de la face supérieure
    a, b, c = outer_pts[0], outer_pts[1], inner_pts[1]
    if cross2(a, b, c) < 0:
        outer_pts = list(reversed(outer_pts))
        inner_pts = list(reversed(inner_pts))

    def quad(p0, p1, p2, p3):
        tris.append((p0, p1, p2))
        tris.append((p0, p2, p3))

    # Faces supérieure (z1) et inférieure (z0)
    for i in range(n - 1):
        o0, o1 = outer_pts[i], outer_pts[i + 1]
        i0, i1 = inner_pts[i], inner_pts[i + 1]
        # Dessus (normale +Z)
        quad((o0[0], o0[1], z1), (o1[0], o1[1], z1), (i1[0], i1[1], z1), (i0[0], i0[1], z1))
        # Dessous (normale -Z)
        quad((o0[0], o0[1], z0), (i0[0], i0[1], z0), (i1[0], i1[1], z0), (o1[0], o1[1], z0))

        # Paroi externe
        quad((o0[0], o0[1], z0), (o1[0], o1[1], z0), (o1[0], o1[1], z1), (o0[0], o0[1], z1))
        # Paroi interne
        quad((i1[0], i1[1], z0), (i0[0], i0[1], z0), (i0[0], i0[1], z1), (i1[0], i1[1], z1))

    # Fermetures aux 2 bouts (i = 0 et i = n-1)
    o0, i0 = outer_pts[0], inner_pts[0]
    quad((i0[0], i0[1], z0), (o0[0], o0[1], z0), (o0[0], o0[1], z1), (i0[0], i0[1], z1))
    on, in_ = outer_pts[-1], inner_pts[-1]
    quad((on[0], on[1], z0), (in_[0], in_[1], z0), (in_[0], in_[1], z1), (on[0], on[1], z1))


def generate_diffuser_stl(output_path):
    hw_in = SUPPORT_WIDTH / 2.0 + CLEARANCE       # demi-largeur interne (20.25 mm)
    hw_out = hw_in + SIDE_WALL                    # demi-largeur externe aux flancs (22.05 mm)
    y_back = -SUPPORT_THICK                       # aligné avec le dos de la planche (-10.0 mm)

    # 1. Profil principal en U bombé (flanc gauche -> dôme -> flanc droit, sans rabat arrière)
    outer_c = []
    inner_c = []

    if CLIP_LIP > 0.0:
        y_back_out = y_back - SIDE_WALL
        x_lip = hw_in - CLIP_LIP
        outer_c.append((-x_lip, y_back_out))
        inner_c.append((-x_lip, y_back))
        outer_c.append((-hw_out, y_back_out))
        inner_c.append((-hw_in, y_back))
    else:
        outer_c.append((-hw_out, y_back))
        inner_c.append((-hw_in, y_back))

    # Base avant gauche (y = 0)
    outer_c.append((-hw_out, 0.0))
    inner_c.append((-hw_in, 0.0))

    # Dôme semi-elliptique (angle pi -> 0)
    rx_in = hw_in
    ry_in = DOME_DEPTH_IN
    rx_out = hw_out
    ry_out = DOME_DEPTH_IN + OUTER_WALL

    for k in range(1, ARC_STEPS):
        theta = math.pi * (1.0 - k / ARC_STEPS)
        ct = math.cos(theta)
        st = math.sin(theta)
        outer_c.append((rx_out * ct, ry_out * st))
        inner_c.append((rx_in * ct, ry_in * st))

    # Base avant droite (y = 0)
    outer_c.append((hw_out, 0.0))
    inner_c.append((hw_in, 0.0))

    if CLIP_LIP > 0.0:
        y_back_out = y_back - SIDE_WALL
        x_lip = hw_in - CLIP_LIP
        outer_c.append((hw_out, y_back_out))
        inner_c.append((hw_in, y_back))
        outer_c.append((x_lip, y_back_out))
        inner_c.append((x_lip, y_back))
    else:
        outer_c.append((hw_out, y_back))
        inner_c.append((hw_in, y_back))

    tris = []
    build_extruded_strip(outer_c, inner_c, 0.0, SAMPLE_HEIGHT, tris)

    # 2. Baffle interne de pré-diffusion (légèrement ancré de 0.4 mm dans les flancs pour soudure trancheur)
    if ENABLE_INNER_BAFFLE:
        # Largeur de l'ellipse interne à y = BAFFLE_Y
        ratio = min(0.95, BAFFLE_Y / ry_in)
        bx_max = rx_in * math.sqrt(1.0 - ratio * ratio) + 0.45
        b_steps = 20
        b_top = []
        b_bot = []
        for k in range(b_steps + 1):
            u = -1.0 + 2.0 * (k / b_steps)  # -1 .. +1
            x = u * bx_max
            arch = BAFFLE_ARCH * (1.0 - u * u)
            y_mid = BAFFLE_Y + arch
            b_top.append((x, y_mid + BAFFLE_THICK / 2.0))
            b_bot.append((x, y_mid - BAFFLE_THICK / 2.0))
        build_extruded_strip(b_top, b_bot, 0.0, SAMPLE_HEIGHT, tris)

    # Vérification rapide d'étanchéité par composant (chaque arête dirigée a son inverse)
    def qpt(p):
        return (round(p[0], 4), round(p[1], 4), round(p[2], 4))

    edges = Counter()
    for a, b, c in tris:
        qa, qb, qc = qpt(a), qpt(b), qpt(c)
        edges[(qa, qb)] += 1
        edges[(qb, qc)] += 1
        edges[(qc, qa)] += 1

    unmatched = sum(1 for (u, v), cnt in edges.items() if edges[(v, u)] != cnt)

    # Écriture STL binaire
    with open(output_path, "wb") as f:
        header = f"vumeterV2 double-diffuser {SUPPORT_WIDTH}x{SUPPORT_THICK} H={SAMPLE_HEIGHT}".encode("ascii")
        f.write(header[:80].ljust(80, b"\0"))
        f.write(struct.pack("<I", len(tris)))
        for a, b, c in tris:
            ux, uy, uz = b[0] - a[0], b[1] - a[1], b[2] - a[2]
            vx, vy, vz = c[0] - a[0], c[1] - a[1], c[2] - a[2]
            nx = uy * vz - uz * vy
            ny = uz * vx - ux * vz
            nz = ux * vy - uy * vx
            ln = math.sqrt(nx * nx + ny * ny + nz * nz) or 1.0
            f.write(struct.pack(
                "<12fH",
                nx / ln, ny / ln, nz / ln,
                a[0], a[1], a[2],
                b[0], b[1], b[2],
                c[0], c[1], c[2],
                0
            ))

    y_min = y_back - (SIDE_WALL if CLIP_LIP > 0.0 else 0.0)
    print(f"STL généré : {output_path}")
    print(f"  Triangles : {len(tris)} | Arêtes non appariées : {unmatched}")
    print(f"  Encombrement : {hw_out*2:.1f} mm (L) × {ry_out - y_min:.1f} mm (P) × {SAMPLE_HEIGHT:.1f} mm (H)")
    print(f"  Logement planche : {hw_in*2:.2f} mm × {SUPPORT_THICK:.1f} mm (jeu {CLEARANCE} mm/côté, sans rabat arrière)")
    print(f"  Chambre 1 (LED->baffle) : {BAFFLE_Y:.1f} mm | Chambre 2 (LED->dôme) : {DOME_DEPTH_IN:.1f} mm")


if __name__ == "__main__":
    generate_diffuser_stl("diffuseur_echantillon_80mm.stl")
