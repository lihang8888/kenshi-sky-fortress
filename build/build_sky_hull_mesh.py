"""Original modular airship skin, protruding stern platform, rotors, and 3 shipboard facility compartments."""
from math import pi, sin, cos, sqrt
from collections import defaultdict
from build_flat_deck_model import (
    SKY_DIR,
    build_mesh_bytes,
    build_multimat_mesh_bytes,
    build_uv_mesh_bytes,
    build_col_xml,
    sub,
    dot,
    cross,
    normalize,
    emit_quad,
    verify_closed_manifold,
)
import sys
import sky_gun_decks as guns

tau = 2 * pi
parts = defaultdict(list)


def add(a, b):
    return tuple(x + y for x, y in zip(a, b))


def mul(a, n):
    return tuple(x * n for x in a)


def tri(m, a, b, c, out):
    n = cross(sub(b, a), sub(c, a))
    if dot(n, n) < 1e-10:
        return
    if dot(n, out) < 0:
        b, c = c, b
        n = mul(n, -1)
    parts[m].append((a, b, c, normalize(n)))


def angled_box(m, cx, cy, cz, w, h, l, rx=0.0, rz=0.0):
    crx, srx = cos(rx), sin(rx)
    crz, srz = cos(rz), sin(rz)

    def xf(lx, ly, lz):
        y1, z1 = ly * crx - lz * srx, ly * srx + lz * crx
        x2, y2 = lx * crz - y1 * srz, lx * srz + y1 * crz
        return (cx + x2, cy + y2, cz + z1)

    hw, hh, hl = w * 0.5, h * 0.5, l * 0.5
    pts = [xf(sx * hw, sy * hh, sz * hl) for sx in (-1, 1) for sy in (-1, 1) for sz in (-1, 1)]
    faces = [
        (0, 2, 3, 1, (-1, 0, 0)),
        (4, 5, 7, 6, (1, 0, 0)),
        (0, 1, 5, 4, (0, -1, 0)),
        (2, 6, 7, 3, (0, 1, 0)),
        (0, 4, 6, 2, (0, 0, -1)),
        (1, 3, 7, 5, (0, 0, 1)),
    ]
    for a, b, c, d, ln in faces:
        ny, nz = ln[1] * crx - ln[2] * srx, ln[1] * srx + ln[2] * crx
        nx, ny2 = ln[0] * crz - ny * srz, ln[0] * srz + ny * crz
        quad(m, pts[a], pts[b], pts[c], pts[d], (nx, ny2, nz))


def quad(m, a, b, c, d, out):
    tri(m, a, b, c, out)
    tri(m, c, d, a, out)


def loft(m, A, B, center, flip=1):
    for i, p in enumerate(A):
        j = (i + 1) % len(A)
        mid = mul(add(add(p, B[i]), add(A[j], B[j])), 0.25)
        quad(m, p, A[j], B[j], B[i], mul(sub(mid, center), flip))


def cap(m, A, normal):
    for i in range(1, len(A) - 1):
        tri(m, A[0], A[i], A[i + 1], normal)


def beam(m, a, b, w, h=None):
    h = h or w
    axis = normalize(sub(b, a))
    v = normalize(cross(axis, (0, 1, 0) if abs(axis[1]) < 0.99 else (0, 0, 1)))
    u = cross(v, axis)

    def ring(p):
        return [add(p, add(mul(v, i * w * 0.5), mul(u, j * h * 0.5))) for i, j in [(-1, -1), (-1, 1), (1, 1), (1, -1)]]

    A, B = ring(a), ring(b)
    loft(m, A, B, mul(add(a, b), 0.5))
    cap(m, A, mul(axis, -1))
    cap(m, B, axis)


def box(m, x, y, z, w, h, l):
    beam(m, (x, y, z - 0.5 * l), (x, y, z + 0.5 * l), w, h)


def cyl(m, a, b, r, sides=8, capped=True):
    axis = normalize(sub(b, a))
    v = normalize(cross(axis, (0, 1, 0) if abs(axis[1]) < 0.99 else (0, 0, 1)))
    u = cross(v, axis)

    def ring(p):
        return [add(p, add(mul(v, r * cos(tau * k / sides)), mul(u, r * sin(tau * k / sides)))) for k in range(sides)]

    A, B = ring(a), ring(b)
    loft(m, A, B, mul(add(a, b), 0.5))
    if capped:
        cap(m, A, mul(axis, -1))
        cap(m, B, axis)


H = "SkyFortressHull"
C = "Envelope"
I = "KeelIron"
R = "Oxide"
SC = "Scute"
SH = "Sheet"
PA = "Patch"


# Chamfered symmetrical armored hull belly (full closed solid slab z in [-642, +642]).
def plan(x, y, z, k=42):
    return [(a, y, b) for a, b in [(x - k, z), (-x + k, z), (-x, z - k), (-x, -z + k), (-x + k, -z), (x - k, -z), (x, -z + k), (x, z - k)]]


def hull():
    profiles = [(538, 12, 638), (542, 2, 642), (542, -38, 642), (510, -62, 610), (466, -82, 566)]
    A = plan(*profiles[0])
    # Leave the bow open at the two stairs, including the top skin
    # hidden just below SkyFortress.mesh and the sloping forward armor.
    inner, outer = guns.OFFSET - guns.STAIR_HALF, guns.OFFSET + guns.STAIR_HALF
    spans = [(-496, -outer), (-inner, inner), (outer, 496)]
    entry = guns.BOW_ENTRY
    cap(H, [(538,12,entry), (-538,12,entry)] + A[3:7], (0,1,0))
    for a,b in spans:
        quad(H,(a,12,entry),(b,12,entry),(b,12,638),(a,12,638),(0,1,0))
    for side in (-1,1):
        cap(H,[(side*x,12,z) for x,z in [(496,entry),(538,entry),(538,596),(496,638)]],(0,1,0))
    for j, p in enumerate(profiles[1:]):
        B = plan(*p)
        material = [I, H, R, H][j]
        center = (0, (p[1] + profiles[j][1]) / 2, 0)
        for k in range(len(A)):
            n = (k+1)%len(A)
            if k == 0 and j < 3:
                for a,b in spans:
                    def edge(x, ring):
                        return ((ring[0] if x>0 else ring[1]) if abs(x)==496 else (x,*ring[0][1:]))
                    quad(material,edge(a,A),edge(b,A),edge(b,B),edge(a,B),(0,0,1))
            else:
                quad(material,A[k],A[n],B[n],B[k],sub(A[k],center))
        A = B
    for side in (-1,1):
        x = side*guns.OFFSET
        for flank in (-1,1):
            rx = x+flank*guns.STAIR_HALF
            cap(I,[(rx,y,z) for y,z in [(12,entry),(12,638),(2,642),(-38,642),(-62,610),(-62,entry)]],
                (-flank,0,0))
        box(I,x,-58,574,80,8,72)
    cap(I, A, (0, -1, 0))
    for side in (-1, 1):
        for i in range(-6, 7):
            z = i * 88
            box(I, side * 543, -18, z, 8, 42, 8)
            box(I, side * 527, 13, z, 17, 3, 60)
            box(R, side * 539, -7, z + 19, 12, 6, 20)
        for i in range(-5, 6):
            x = i * 88
            if side>0 and abs(abs(x)-guns.OFFSET)<guns.STAIR_HALF+48:
                continue
            box(I, x, -18, side * 642, 9, 45, 7)
            # Keep twin stern stair portals at x=+-335 (z=-619, y=13) completely clear of curb plates
            if not (side == -1 and abs(abs(x) - 335) < 55) and not (
                    side == 1 and abs(abs(x) - guns.OFFSET) < guns.HALF_WIDTH + 30):
                box(I, x, 13, side * 619, 60, 3, 15)
            box(H if i % 3 else R, x + side * 16, -17, side * 644, 63 - 3 * (i % 4), 29 + (i % 4) * 2, 4)
            for q in (-1, 1):
                box(I, x + side * 16 + q * 20, -12, side * 647, 5, 6, 3)
            if i % 3 != 1:
                beam(I, (x - side * 9, -36, side * 648), (x + side * 37, 0, side * 648), 6)
        for z in (-466, -297, -114, 114, 297, 466):
            beam(I, (side * 508, -35, z), (side * 658, 5, z), 26)
            beam(H, (side * 510, 6, z), (side * 660, 25, z), 18)
        for z in (-471, -157, 157, 471):
            box(I, side * 435, -78, z, 60, 18, 62)
            box(R, side * 435, -84, z, 51, 9, 51)


def sack(side):
    rows = [
        (-712, 0.095), (-690, 0.30), (-650, 0.48), (-588, 0.654), (-510, 0.80),
        (-414, 0.898), (-306, 0.957), (-186, 0.989), (-64, 1), (64, 1), (186, 0.996),
        (306, 0.978), (414, 0.94), (510, 0.868), (588, 0.761), (650, 0.616), (690, 0.432), (714, 0.20), (720, 0.105),
    ]
    import random

    rng = random.Random(9421 + side)

    def skin(z, j, dr=0):
        for (za, ra), (zb, rb) in zip(rows, rows[1:]):
            if z <= zb + 0.001:
                r = ra + (rb - ra) * (z - za) / (zb - za)
                break
        a = tau * j / 40
        return (side * (677 + (117 * r + dr) * cos(a)), -24 + (106 * r + dr) * sin(a), z)

    def pt(i, j, dr=0):
        return skin(rows[i][0], j, dr)

    def ring(i):
        return [pt(i, j) for j in range(40)]

    for i in range(len(rows) - 1):
        for j in range(40):
            a = tau * (j + 0.5) / 40
            quad(I if i < 2 or i >= 16 else C, pt(i, j), pt(i, j + 1), pt(i + 1, j + 1), pt(i + 1, j), (side * cos(a), sin(a), 0))
        for j in range(0, 40, 4):
            beam(I, pt(i, j, 5), pt(i + 1, j, 5), 5.6, 5)
            if i in (2, 6, 11, 16):
                box(H, *pt(i, j, 7), 8, 6, 13)
        if i in (2, 6, 11, 16):
            for j in range(40):
                beam(I, pt(i, j, 3), pt(i, j + 1, 3), 3, 3)
    cap(H, ring(0), (0, 0, -1))
    cap(H, ring(-1), (0, 0, 1))

    def patch(z, l, ja, jb, mat, dr):
        shear = rng.uniform(-16, 16)
        taper = rng.uniform(-0.32, 0.32)
        kinks = [rng.uniform(-3, 3) for _ in range(7)]

        def pos(t, u):
            q = (ja + (jb - ja) * u) + taper * t
            cut = 9 * max(0, 1 - 6 * u) * max(0, 1 - 5 * t)
            return skin(z + t * l + shear * (u - 0.5) + kinks[round(u * 6)] + cut, q, dr)

        slices = max(2, round(l / 30))
        for a in range(slices):
            for j in range(6):
                u = j / 6
                v = (j + 1) / 6
                t = a / slices
                w = (a + 1) / slices
                P, Q, U, V = pos(t, u), pos(t, v), pos(w, v), pos(w, u)
                quad(mat, P, Q, U, V, sub(P, (side * 677, -24, P[2])))
                if a == 0:
                    beam(H, P, Q, 1.6)
        for a in (0.09, 0.91):
            for u in (0.1, 0.9):
                v = pos(a, u)
                box(H, *v, 3.4, 3.4, 3.8)

    for band in (-1, 0, 1, 2, 3, 4, 5, 8):
        z = rng.uniform(-627, -546)
        while z < 514:
            length = min(rng.uniform(60, 214), 630 - z)
            if rng.random() < (0.73 if band in (0, 2, 4, 5) else 0.39):
                ja = band * 4 + rng.uniform(0, 0.8)
                jb = band * 4 + rng.uniform(2.2, 4.1)
                patch(z, length, ja, jb, rng.choice([H, H, "Sheet", "Scute", "Sheet", R]), 3.2)
                if length > 124 and rng.random() < 0.38:
                    patch(z + 22, length * 0.35, ja + 0.34, jb - 0.33, rng.choice([H, "Scute", R]), 5.1)
            else:
                if rng.random() < 0.65:
                    patch(z + 13, length * 0.53, band * 4 + 0.6, band * 4 + 2.5, "Patch", 2)
            z += length + rng.uniform(5, 27)
    for end in (-1, 1):
        box(I, side * 677, -24, end * 715, 29, 20, 20)
    for z in (-297, 297):
        for j in (-1, 1):
            beam(I, (side * 693, 17, z + j * 89), (side * 864, 52, z + j * 33), 15)
            beam(H, (side * 845, 51, z + j * 33), (side * 962, 50, z), 10)
            beam(I, (side * 736, -19, z + j * 77), (side * 874, 50, z + j * 31), 9)
            beam(I, (side * 745, 9, z + j * 148), (side * 902, 54, z + j * 20), 3)
        beam(H, (side * 779, 42, z), (side * 966, 55, z), 23, 16)
        box(I, side * 966, 48, z, 28, 18, 28)
        box(R, side * 966, 56, z, 32, 6, 32)
        box(R, side * 857, 50, z, 19, 26, 75)
        for k in range(4):
            box(I, side * (879 + k * 17), 52, z, 6, 22, 30)
    for i in range(4, 14):
        beam(I, pt(i, -2, 4), pt(i + 1, -2, 4), 5)


def wasteland_details():
    # Route the bumper clear of the two bow firing cones. Anchor each
    # cut end on a vertical plate outside the width of the walkway.
    inner = guns.OFFSET - guns.HALF_WIDTH - 10
    outer = guns.OFFSET + guns.HALF_WIDTH + 10
    for y_bar in (-24, -6):
        cyl(I, (-inner, y_bar, 666), (inner, y_bar, 666), 4.2, 8)
        for side in (-1, 1):
            cyl(I, (side * outer, y_bar, 666), (side * 455, y_bar, 666), 4.2, 8)
            cyl(I, (side * 455, y_bar, 666), (side * 536, y_bar, 602), 4.2, 8)
    for x in (-360, -outer, -inner, -120, 0, 120, inner, outer, 360):
        box(SH if abs(x) in (inner, outer, 0) else R, x, -16, 668, 14, 42, 8)
        beam(I, (x, -28, 642), (x, -28, 668), 6, 6)
        beam(I, (x, -4, 642), (x, -4, 668), 6, 6)
    for side in (-1, 1):
        box(R, side * 190, -34, 658, 18, 10, 16)
        cyl(I, (side * 190, -38, 664), (side * 190, -48, 664), 4.0, 6)

    for side in (-1, 1):
        for seg_a, seg_b in ((-510, -335), (-260, -15), (15, 260), (335, 510)):
            box(I, side * 528, 15.5, 0.5 * (seg_a + seg_b), 7, 5, seg_b - seg_a)
            for zb in (seg_a + 18, 0.5 * (seg_a + seg_b), seg_b - 18):
                box(SH, side * 528, 20, zb, 5, 4, 6)
        for zb in (-390, -195, 0, 195, 390):
            box(I, side * 516, 14, zb, 18, 4, 22)
            cyl(SH, (side * 516, 15, zb - 5), (side * 516, 25, zb - 5), 3.2, 8)
            cyl(SH, (side * 516, 15, zb + 5), (side * 516, 25, zb + 5), 3.2, 8)
            box(R, side * 516, 24, zb, 5, 3, 18)

    for side in (-1, 1):
        cyl(SH, (side * 546, -46, -415), (side * 546, -46, 415), 4.2, 8)
        for z in (-385, 385):
            box(SH, side * 552, -20, z, 20, 28, 44)
            box(I, side * 550, -8, z, 24, 6, 48)
            for dz in (-12, 12):
                cyl(I, (side * 556, -8, z + dz), (side * 572, 44, z + dz), 5.0, 8)
                cyl(R, (side * 562, 12, z + dz), (side * 568, 30, z + dz), 6.6, 8)
                box(I, side * 573, 46, z + dz, 12, 3, 12)

    for side in (-1, 1):
        for idx, z in enumerate((-315, -10, 315)):
            mat = (R, SH, PA)[idx % 3]
            cyl(mat, (side * 480, -64, z - 38), (side * 480, -64, z + 38), 13.5, 8)
            for dz in (-22, 22):
                box(I, side * 480, -64, z + dz, 29, 29, 4)
            beam(I, (side * 466, -64, z - 22), (side * 496, -48, z - 22), 4, 4)
            beam(I, (side * 466, -64, z + 22), (side * 496, -48, z + 22), 4, 4)

    for side in (-1, 1):
        ax, ay = side * 764, 40
        bx, by = side * 842, 108
        A = (ax, ay, -545)
        B = (ax + side * 12, ay + 8, -675)
        C = (bx, by, -665)
        D = (bx - side * 18, by - 14, -560)
        beam(I, A, B, 6, 4)
        beam(I, B, C, 6, 4)
        beam(I, C, D, 5, 4)
        beam(I, D, A, 5, 4)
        beam(I, A, C, 4, 4)
        quad(SH, A, B, C, D, (side, 0.7, 0))
        off = (-side * 1.6, -1.1, 0)
        p4 = lambda P: (P[0] + off[0], P[1] + off[1], P[2] + off[2])
        quad(R, p4(A), p4(D), p4(C), p4(B), (-side, -0.7, 0))
        box(R, side * 677, -24, 724, 22, 22, 12)
        cyl(I, (side * 677, -34, 732), (side * 677, -14, 732), 4.5, 8)
        for z in (-414, -186, 64, 306, 510):
            beam(I, (side * 542, -16, z), (side * 614, -74, z), 3.5, 3.5)

    mx, mz = -518, -562
    for sx in (-10, 10):
        for sz in (-10, 10):
            beam(I, (mx + sx, 12, mz + sz), (mx + sx * 0.35, 96, mz + sz * 0.35), 3.2, 3.2)
    for y in (36, 64, 92):
        s = 1.0 - 0.65 * ((y - 12) / 84.0)
        box(R, mx, y, mz, 22 * s, 3.2, 22 * s)
    cyl(I, (mx, 94, mz), (mx, 124, mz), 2.4, 6)
    box(R, mx, 112, mz, 34, 3, 3)
    box(I, mx, 120, mz, 3, 3, 24)


def boom():
    m = "Boom"
    box(m, 0.5, 0, 0, 1.0, 12, 16)
    for sy in (-7, 7):
        for sz in (-9, 9):
            box(m, 0.5, sy, sz, 1.0, 2.4, 2.4)
    for px in (0.15, 0.55, 0.94):
        box(m, px, 0, 0, 0.06, 18, 22)


def mast():
    m = "Mast"
    H_len = 144.0
    cyl(m, (0, 0, -12), (0, 0, 12), 7.5, 8)
    for sx in (-1, 1):
        for sz in (-1, 1):
            beam(m, (sx * 10, 2.0, sz * 9), (sx * 6.2, H_len - 2.0, sz * 6.2), 2.8, 2.8)
    for i in range(4):
        ya = 10.0 + i * 32.0
        yb = ya + 32.0
        sa = 10.0 - 3.8 * (ya / H_len)
        sb = 10.0 - 3.8 * (yb / H_len)
        box(m, 0, ya, 0, 2.2 * sa, 5.0, 2.0 * sa)
        beam(m, (-sa, ya, -sa * 0.9), (sb, yb, -sb * 0.9), 2.0, 2.0)
        beam(m, (sa, ya, sa * 0.9), (-sb, yb, sb * 0.9), 2.0, 2.0)
        beam(m, (-sa, ya, sa * 0.9), (-sb, yb, -sb * 0.9), 2.0, 2.0)
        beam(m, (sa, ya, -sa * 0.9), (sb, yb, sb * 0.9), 2.0, 2.0)
    box(m, 0, H_len - 2.5, 0, 18, 5.0, 18)
    box(m, -9, H_len * 0.45, 0, 8, 9.0, 10)

    def sy(p):
        return (p[0], p[1] / H_len, p[2])

    parts[m] = [(sy(a), sy(b), sy(c), normalize((n[0], n[1] * H_len, n[2]))) for a, b, c, n in parts[m]]


def ram():
    m = "Ram"
    cyl(m, (0, 0, 0), (0, 0.54, 0), 4.2, 8)
    box(m, 0, 0.53, 0, 10, 0.04, 10)
    cyl(m, (0, 0.48, 0), (0, 1.0, 0), 2.4, 8)
    box(m, 0, 0.02, 0, 8, 0.04, 8)
    box(m, 0, 0.98, 0, 8, 0.04, 8)


def gangway():
    m = "Gangway"
    box(m, 0, -1.5, -0.5, 40, 3, 1)
    for x in (-19, 19):
        box(m, x, -3.5, -0.5, 3, 8, 1)
        box(m, x, 11, -0.5, 1.6, 1.6, 1)
        for k in range(9):
            box(m, x, 5.5, -k / 8, 1.7, 11, 0.004)
    for k in range(40):
        box(m, 0, 0.35, -(k + 0.5) / 40, 36, 0.7, 0.004)


def stair_meshes():
    sd = "StairDeck"
    box(sd, 0, -0.22, 0, 1.0, 0.56, 1.0)
    for sx in (-0.46, 0.46):
        box(sd, sx, 0.12, 0, 0.08, 0.76, 1.0)
    for sz in (-0.45, 0.45):
        box(sd, 0, 0.10, sz, 1.0, 0.80, 0.08)
    for k in range(6):
        z = -0.35 + k * 0.14
        box(sd, 0, 0.34, z, 0.84, 0.22, 0.06)
    for sx in (-0.34, 0.34):
        box(sd, sx, -0.1, 0.48, 0.12, 0.7, 0.12)
        box(sd, sx, -0.1, -0.48, 0.12, 0.7, 0.12)

    sf = "StairFlight"
    for sx in (-0.46, 0.46):
        box(sf, sx, 0.0, 0, 0.08, 1.0, 1.0)
        box(sf, sx, -0.65, 0, 0.06, 0.4, 0.96)
    box(sf, 0, -0.18, 0, 0.84, 0.36, 0.98)
    for k in range(16):
        z = -0.46 + k * (0.92 / 15.0)
        box(sf, 0, 0.34, z, 0.84, 0.44, 0.042)
    for sx in (-0.47, 0.47):
        box(sf, sx, 4.9, 0, 0.045, 0.52, 0.96)
        box(sf, sx, 2.8, 0, 0.035, 0.38, 0.94)
        for kz in (-0.44, -0.22, 0.0, 0.22, 0.44):
            box(sf, sx, 2.6, kz, 0.045, 4.8, 0.025)
    for sx in (-0.52, 0.52):
        box(sf, sx, 0.65, 0.18, 0.08, 0.85, 0.05)

    g = "Gantry"
    for sx in (-1, 1):
        beam(g, (sx * 21.0, -18.0, 2.0), (sx * 21.0, 74.0, 2.0), 4.2, 4.2)
        beam(g, (sx * 21.0, -2.0, -24.0), (sx * 21.0, 72.0, 2.0), 3.6, 3.6)
        beam(g, (sx * 21.0, 34.0, -11.0), (sx * 21.0, 34.0, 2.0), 2.8, 2.8)
        box(g, sx * 21.0, 1.5, -10.0, 8.0, 3.0, 34.0)
        cyl(g, (sx * 21.0 - 1.5, 75.0, 4.0), (sx * 21.0 + 1.5, 75.0, 4.0), 4.2, 8)
        cyl(g, (sx * 14.0 - 3.2, 67.0, -4.0), (sx * 14.0 + 3.2, 67.0, -4.0), 4.8, 8)
        beam(g, (sx * 21.0, 56.0, 2.0), (sx * 13.0, 72.0, 2.0), 3.2, 3.2)
    box(g, 0.0, 72.0, 2.0, 50.0, 5.5, 6.5)
    cyl(g, (-20.0, 67.0, -4.0), (20.0, 67.0, -4.0), 1.8, 8)

    cb = "Cable"
    cyl(cb, (0, 0, 0), (0, 1, 0), 1.25, 6)

    an = "Anchor"
    cyl(an, (0, -10.0, 0), (0, 16.0, 0), 2.6, 6)
    box(an, 0.0, 1.5, 0.0, 16.0, 3.5, 16.0)
    beam(an, (-11.0, -6.0, 0.0), (11.0, 4.0, 0.0), 3.0, 2.2)
    beam(an, (0.0, -6.0, -11.0), (0.0, 4.0, 11.0), 2.2, 3.0)
    box(an, 0.0, 14.5, 0.0, 6.5, 5.5, 4.5)

    wp_f = "WinchPad::FBSkyHatchFrame"
    wp_g = "WinchPad::FBSkyGrateIron"
    wp_l = "WinchPad::FBSkyHatchLid"
    box(wp_g, 0.0, -0.75, -4.0, 40.0, 2.5, 44.0)
    for kz in range(5):
        box(wp_f, 0.0, 0.62, -20.0 + kz * 7.0, 32.0, 0.3, 1.6)
    beam(wp_l, (-8.5, 0.75, 8.0), (0.0, 0.75, 16.0), 2.6, 0.55)
    beam(wp_l, (8.5, 0.75, 8.0), (0.0, 0.75, 16.0), 2.6, 0.55)
    for sx in (-1, 1):
        beam(wp_f, (sx * 21.0, -4.0, 2.0), (sx * 21.0, 74.0, 2.0), 4.2, 4.2)
        beam(wp_f, (sx * 21.0, -1.0, -24.0), (sx * 21.0, 72.0, 2.0), 3.6, 3.6)
        beam(wp_f, (sx * 21.0, 34.0, -11.0), (sx * 21.0, 34.0, 2.0), 2.8, 2.8)
        box(wp_f, sx * 21.0, 1.5, -10.0, 8.0, 3.0, 34.0)
        cyl(wp_l, (sx * 21.0 - 1.5, 75.0, 4.0), (sx * 21.0 + 1.5, 75.0, 4.0), 4.2, 8)
        cyl(wp_l, (sx * 14.0 - 3.2, 67.0, -4.0), (sx * 14.0 + 3.2, 67.0, -4.0), 4.8, 8)
        beam(wp_f, (sx * 21.0, 56.0, 2.0), (sx * 13.0, 72.0, 2.0), 3.2, 3.2)
    box(wp_f, 0.0, 72.0, 2.0, 50.0, 5.5, 6.5)
    cyl(wp_g, (-20.0, 67.0, -4.0), (20.0, 67.0, -4.0), 1.8, 8)


def winch_pad_col_bytes():
    m = "__WinchCol__"
    parts[m].clear()
    box(m, 0.0, -0.9, -4.0, 40.0, 2.2, 44.0)
    tris = list(parts[m])
    del parts[m]
    return build_col_xml("FBSkyWinchPad_COL.xml", [("FBSkyWinchPad_Hull", tris)])


def emit_open_grate(mesh, x0, x1, z0, z1, y_top, bar_x=1.1, bar_z=1.1, nx=7, nz=6):
    w = x1 - x0
    l = z1 - z0
    cx = 0.5 * (x0 + x1)
    cz = 0.5 * (z0 + z1)
    for ix in range(nx):
        px = x0 + (ix + 0.5) * (w / nx)
        box(mesh, px, y_top - 0.3, cz, bar_x, 0.6, l)
    for iz in range(nz):
        pz = z0 + (iz + 0.5) * (l / nz)
        box(mesh, cx, y_top - 0.3, pz, w, 0.6, bar_z)


def emit_bay_rim(base, pit, accent, hx, hz, rim_h, wall_t, floor_z0, floor_z1):
    # Low armored perimeter coaming & dark recessed pit interior lining
    for sx in (-1, 1):
        box(base, sx * (hx - wall_t * 0.5), rim_h * 0.5, 0.0, wall_t, rim_h, hz * 2.0)
        box(accent, sx * (hx - wall_t * 0.5), rim_h + 0.25, 0.0, wall_t + 0.8, 0.5, hz * 1.96)
    for sz in (-1, 1):
        box(base, 0.0, rim_h * 0.5, sz * (hz - wall_t * 0.5), (hx - wall_t) * 2.0, rim_h, wall_t)
        box(accent, 0.0, rim_h + 0.25, sz * (hz - wall_t * 0.5), (hx - wall_t) * 2.0, 0.5, wall_t + 0.8)
    for sx in (-1, 1):
        for sz in (-1, 1):
            box(accent, sx * (hx - 1.2), rim_h * 0.55, sz * (hz - 1.2), 4.6, rim_h * 1.1, 4.6)

    # Dark recessed pit tray & inner walls below grating
    ix = hx - wall_t
    iz0, iz1 = floor_z0, floor_z1
    zc = 0.5 * (iz0 + iz1)
    zl = iz1 - iz0
    box(pit, 0.0, 0.35, zc, ix * 2.0, 0.7, zl)
    for sx in (-1, 1):
        box(pit, sx * (ix - 0.35), rim_h * 0.5, zc, 0.7, rim_h - 0.4, zl)
    for zp in (iz0 + 0.35, iz1 - 0.35):
        box(pit, 0.0, rim_h * 0.5, zp, ix * 2.0, rim_h - 0.4, 0.7)


def facility_meshes():
    # =========================================================================
    # 1. BATTERY BAY (100012): 72x56u (x in [-36,36], z in [-28,28])
    # Front operable breaker console + wide open iron grating + glowing cyan capacitor cells
    # =========================================================================
    bb, bpit, bdet, bcu, bglow = "BatteryBay", "BatteryPit", "BatteryDetail", "BatteryCopper", "BatteryGlow"
    emit_bay_rim(bb, bpit, bdet, hx=36.0, hz=28.0, rim_h=5.2, wall_t=3.6, floor_z0=-24.4, floor_z1=15.0)

    # Front operable breaker console & service hatch (x in [-16, 16], z in [15, 27])
    box(bb, 0.0, 5.2, 21.0, 32.0, 10.4, 12.0)
    box(bb, 0.0, 12.2, 19.5, 22.0, 4.2, 8.2)
    angled_box(bb, 0.0, 14.6, 22.8, 19.0, 2.2, 6.2, rx=0.45)
    # Console breaker door & status readout bar
    box(bdet, 0.0, 7.2, 27.1, 14.0, 8.0, 0.8)
    box(bdet, -11.5, 8.2, 27.1, 4.2, 4.8, 0.8)
    box(bdet, 11.5, 8.2, 27.1, 4.2, 4.8, 0.8)
    box(bglow, 0.0, 12.6, 25.6, 15.0, 1.3, 1.6)  # Front charge level glowing cyan readout bar

    # Flanking deck plates around console (z in [15, 24.4], |x| > 16)
    for sx in (-1, 1):
        box(bb, sx * 24.5, 2.6, 19.6, 17.0, 5.2, 9.2)
        cyl(bcu, (sx * 24.5, 5.2, 19.6), (sx * 24.5, 9.5, 19.6), 2.4, 8)
        box(bdet, sx * 24.5, 9.8, 19.6, 5.4, 1.4, 5.4)

    # Wide iron viewing grate over the large capacitor vault (x in [-32.4, 32.4], z in [-24.4, 15.0])
    emit_open_grate(bb, -32.4, 32.4, -24.4, 15.0, y_top=5.15, bar_x=1.25, bar_z=1.25, nx=7, nz=5)

    # 6x3 array of recessed high-voltage capacitor banks inside the dark pit
    cap_xs = [-24.5, -14.7, -4.9, 4.9, 14.7, 24.5]
    cap_zs = [-17.5, -5.0, 7.5]
    for gx in cap_xs:
        for gz in cap_zs:
            # Structural casing base + copper top cap + emissive cyan glowing coil column
            cyl(bb, (gx, 0.6, gz), (gx, 1.7, gz), 3.1, 10)
            cyl(bglow, (gx, 1.5, gz), (gx, 4.35, gz), 2.55, 12)
            cyl(bcu, (gx, 4.35, gz), (gx, 4.8, gz), 2.1, 10)
        # Longitudinal copper HV busbar linking each column to console
        box(bcu, gx, 4.65, -2.0, 1.3, 0.75, 34.0)
    for gz in cap_zs:
        box(bcu, 0.0, 4.85, gz, 54.0, 0.75, 1.4)
        # Soft glowing blue bus-link glow core under each row
        box(bglow, 0.0, 2.4, gz, 49.0, 1.2, 1.6)

    # =========================================================================
    # 2. POWER CORE (100009): 72x60u (x in [-36,36], z in [-30,30])
    # Front operable biofuel hopper & throttle console + wide grating over pit +
    # animated rotors, oscillating pistons, and rising steam puffs
    # =========================================================================
    pc, ppit, pdet, pcu = "PowerCore", "PowerPit", "PowerDetail", "PowerCopper"
    emit_bay_rim(pc, ppit, pdet, hx=36.0, hz=30.0, rim_h=6.2, wall_t=3.6, floor_z0=-26.4, floor_z1=15.0)

    # Front operable biofuel intake hopper & engine control desk (x in [-16, 16], z in [15, 29])
    box(pc, 0.0, 6.2, 22.0, 32.0, 12.4, 14.0)
    # Tapered fuel hopper chest + rim on top of console
    box(pc, -6.5, 14.6, 20.5, 14.0, 4.8, 10.0)
    box(pdet, -6.5, 17.3, 20.5, 15.2, 1.4, 11.2)
    # Throttle control console & pressure gauge housing
    angled_box(pc, 9.0, 14.2, 23.0, 11.0, 3.0, 7.0, rx=0.42)
    box(pdet, 0.0, 7.6, 29.1, 14.0, 8.5, 0.8)
    cyl(pcu, (9.0, 15.0, 18.0), (9.0, 20.0, 18.0), 1.6, 8)
    box(pdet, 9.0, 20.6, 18.0, 4.4, 2.4, 3.6)

    # Flanking exhaust louvre hoods beside console (z in [15, 26.4], |x| in [16, 32.4])
    for sx in (-1, 1):
        box(pc, sx * 24.5, 3.2, 20.8, 16.0, 6.4, 11.2)
        cyl(pcu, (sx * 24.5, 6.4, 20.8), (sx * 24.5, 13.5, 20.8), 2.8, 10)
        box(pdet, sx * 24.5, 13.8, 20.8, 7.2, 1.4, 7.2)

    # Wide industrial floor grating over engine turbine pit (x in [-32.4, 32.4], z in [-26.4, 15.0])
    emit_open_grate(pc, -32.4, 32.4, -26.4, 15.0, y_top=6.15, bar_x=1.25, bar_z=1.35, nx=7, nz=5)

    # Recessed static engine frame cradles + twin copper steam headers in pit
    box(pc, 0.0, 1.2, -5.5, 10.0, 1.6, 36.0)
    for sx in (-1, 1):
        box(pc, sx * 16.0, 1.1, -6.0, 10.0, 1.4, 32.0)
        box(pc, sx * 16.0, 3.3, -21.0, 9.5, 4.6, 3.2)
        box(pc, sx * 16.0, 3.3, 9.0, 9.5, 4.6, 3.2)
        # Outer copper steam manifolds feeding front exhaust stacks
        cyl(pcu, (sx * 26.5, 4.0, -23.0), (sx * 26.5, 4.0, 20.5), 2.1, 8)
        for jz in (-19.0, -6.0, 7.0):
            cyl(pcu, (sx * 26.5, 4.0, jz), (sx * 18.0, 4.0, jz), 1.4, 8)
            box(pdet, sx * 26.5, 4.2, jz, 5.2, 5.2, 2.2)

    # Separate animated turbine flywheel/rotor mesh (centered at origin along Z, radius <= 2.65u -> fits inside [0.55, 5.85])
    cr = "CoreRotor"
    cyl(cr, (0.0, 0.0, -13.5), (0.0, 0.0, 13.5), 1.15, 8)
    for rz in (-9.5, 0.0, 9.5):
        box(cr, 0.0, 0.0, rz, 5.3, 1.1, 2.4)
        box(cr, 0.0, 0.0, rz, 1.1, 5.3, 2.4)
    for angle_i in range(4):
        ang = angle_i * pi * 0.25
        # Asymmetric diagonal paddles so spinning motion reads dramatically
        angled_box(cr, 0.0, 0.0, -4.75, 4.8, 0.85, 4.2, rz=ang)
        angled_box(cr, 0.0, 0.0, 4.75, 4.8, 0.85, 4.2, rz=ang + 0.4)

    # Separate animated inline engine piston crown mesh (centered at origin)
    cp = "CorePiston"
    cyl(cp, (0.0, -1.3, 0.0), (0.0, 1.3, 0.0), 2.9, 10)
    box(cp, 0.0, 1.25, 0.0, 6.2, 0.7, 5.6)
    for sx in (-2.2, 2.2):
        cyl(cp, (sx, -1.6, 0.0), (sx, 1.6, 0.0), 0.65, 6)

    # Separate rising steam puff mesh: 3 intersecting quads (0, 60, 120 deg) with exact [0,1] UVs
    uv_tris = []
    for k in range(3):
        ang = k * pi / 3.0
        ca, sa = cos(ang) * 0.5, sin(ang) * 0.5
        nx, nz = -sin(ang), cos(ang)
        p00 = (-ca, -0.5, -sa)
        p10 = (ca, -0.5, sa)
        p11 = (ca, 0.5, sa)
        p01 = (-ca, 0.5, -sa)
        uv_tris.append((p00, (0.0, 1.0), p10, (1.0, 1.0), p11, (1.0, 0.0), (nx, 0.0, nz)))
        uv_tris.append((p00, (0.0, 1.0), p11, (1.0, 0.0), p01, (0.0, 0.0), (nx, 0.0, nz)))
    parts["__STEAM_UV_TRIS__"] = uv_tris

    # =========================================================================
    # 3. WATER PUMP / CISTERN (100014): 68x56u (x in [-34,34], z in [-28,28])
    # SOLID ARMORED TANK DECK (NO GRATING) + bolted circular & rectangular cover plates
    # =========================================================================
    wp, wpl, wdet, wcu = "WaterPump", "WaterPlate", "WaterDetail", "WaterCopper"
    # Solid watertight armored cistern hull (no open pit, no grating)
    box(wp, 0.0, 2.6, 0.0, 68.0, 5.2, 56.0)
    # Beveled perimeter lip & heavy welded tank deck plate seam ribs
    for sx in (-1, 1):
        box(wdet, sx * 33.4, 5.45, 0.0, 1.6, 0.9, 55.2)
    for sz in (-1, 1):
        box(wdet, 0.0, 5.45, sz * 27.4, 65.2, 0.9, 1.6)
    for sx in (-1, 1):
        for sz in (-1, 1):
            box(wdet, sx * 32.8, 3.0, sz * 26.8, 4.2, 6.0, 4.2)

    # Riveted deck cover plates on cistern top (WaterPlate -> DirtPLates / Plate contrast)
    for px, pz, pw, pl in [
        (-15.0, -9.5, 26.0, 24.0),
        (11.0, -9.5, 22.0, 24.0),
        (-15.0, 9.5, 26.0, 13.0),
        (10.0, 9.5, 20.0, 13.0),
    ]:
        box(wpl, px, 5.55, pz, pw, 0.7, pl)

    # Two large circular bolted pressure manhole cover plates (at (-15,-10) and (+11,-11))
    for mx, mz, mr in ((-15.0, -10.0, 8.6), (11.0, -11.0, 7.4)):
        cyl(wcu, (mx, 5.8, mz), (mx, 6.7, mz), mr + 0.9, 14)
        cyl(wpl, (mx, 6.2, mz), (mx, 7.3, mz), mr, 14)
        # Perimeter bolt lugs + crimson cross clamp & shutoff handwheel
        for b in range(8):
            ba = b * tau / 8.0
            box(wp, mx + cos(ba) * (mr - 0.5), 7.55, mz + sin(ba) * (mr - 0.5), 1.3, 0.7, 1.3)
        box(wdet, mx, 7.65, mz, mr * 1.45, 0.85, 1.8)
        cyl(wcu, (mx, 7.8, mz), (mx, 8.9, mz), 1.2, 8)
        cyl(wdet, (mx, 8.9, mz), (mx, 9.5, mz), 2.8, 10)

    # Two rectangular bolted inspection cover lids (at (-15,+9.5) and (+10,+9.5))
    for hx, hz, hw, hl in ((-15.0, 9.5, 15.0, 9.2), (10.0, 9.5, 13.5, 8.8)):
        box(wpl, hx, 6.25, hz, hw, 1.1, hl)
        box(wdet, hx, 7.0, hz, hw * 0.7, 0.55, 1.4)
        box(wdet, hx, 7.0, hz - hl * 0.36, hw * 0.82, 0.65, 1.1)

    # Front operable pump manifold & valve box (x in [-16, 12], z in [17.5, 27])
    box(wp, -2.0, 8.2, 22.2, 28.0, 9.6, 9.6)
    box(wdet, -2.0, 8.6, 27.1, 13.0, 7.2, 0.8)
    angled_box(wpl, 7.5, 13.8, 22.8, 8.2, 2.0, 6.4, rx=0.40)
    cyl(wcu, (-11.0, 7.2, 18.0), (-11.0, 15.2, 18.0), 2.2, 10)
    cyl(wdet, (-11.0, 15.2, 18.0), (-11.0, 15.9, 18.0), 3.6, 10)
    # Brass distribution pipes running from circular manholes into the pump box
    cyl(wcu, (-15.0, 6.6, -2.0), (-15.0, 6.6, 18.5), 1.3, 8)
    cyl(wcu, (11.0, 6.6, -4.0), (11.0, 6.6, 18.5), 1.3, 8)
    cyl(wcu, (-15.0, 6.6, 15.5), (26.5, 6.6, 15.5), 1.3, 8)

    # Starboard moored suction hose derrick & hose reel at (+28, +15, 0) (matches VehicleVisualsRuntime)
    beam(wp, (20.5, 5.2, 0.0), (28.0, 15.0, 0.0), 3.6, 3.6)
    beam(wp, (28.0, 5.2, -5.5), (28.0, 15.0, -2.0), 2.6, 2.6)
    beam(wp, (28.0, 5.2, 5.5), (28.0, 15.0, 2.0), 2.6, 2.6)
    cyl(wcu, (28.0, 15.0, -4.5), (28.0, 15.0, 4.5), 3.9, 10)
    box(wdet, 28.0, 15.0, 4.9, 4.4, 4.4, 1.2)
    box(wdet, 28.0, 15.0, -4.9, 4.4, 4.4, 1.2)


def gun_deck_tris(cx, root, floor, d):
    # One closed actor per deck, flush with the adjacent floor. The lower
    # front edge retreats 6 units, including along the sloped notch sides.
    tris = []
    side = 1 if cx>0 else -1
    inner = [-guns.CUT_START] if d>0 else [-guns.SHOULDER, -guns.NOTCH]
    xs = sorted(side*u for u in [-guns.HALF_WIDTH, *inner, guns.NOTCH, guns.SHOULDER,
                                 guns.SPACING-guns.NOTCH, guns.SPACING+guns.NOTCH, guns.HALF_WIDTH])
    def section(x):
        y = floor - guns.THICKNESS
        end = root + d * guns.lip(x,cx,d)
        return ((cx+x, floor, root), (cx+x, floor, end),
                (cx+x, y, end-6*d), (cx+x, y, root))
    for a, b in zip(xs, xs[1:]):
        left, right = section(a), section(b)
        for i, normal in enumerate(((0, 1, 0), (0, 0, d), (0, -1, 0), (0, 0, -d))):
            j = (i+1) % 4
            emit_quad(tris, left[i], right[i], right[j], left[j], normal)
    for side in (-1, 1):
        emit_quad(tris, *section(side * guns.HALF_WIDTH), (side, 0, 0))
    verify_closed_manifold(tris, 95.0)
    return tris


def bow_stair_meshes(x, root, floor):
    lg, la, lc = "LowerGallery", "LowerAccent", "LowerCopper"
    side = 1 if x>0 else -1
    start, end = guns.BOW_ENTRY, guns.BOW_LANDING
    rise, run = guns.ENTRY_Y - floor, end - start
    box(lg,x,floor-5,(root+end)/2,80,10,root-end)
    # Shallow risers with copper nosings. Navigation uses a continuous slab.
    for n in range(15):
        z = start+run*(n+.5)/15
        y = guns.ENTRY_Y-rise*(n+.5)/15
        box(lg,x,y-5,z,80,10,run/15)
        box(lc,x,y+.12,z+2,72,.28,1.1)
    for u in (-37,37):
        beam(lg,(x+u,10,start),(x+u,floor-6,end),5,8)
        for height,material,w in [(14,la,2.6),(7,lc,1.7)]:
            beam(material,(x+u,guns.ENTRY_Y+height,start),(x+u,floor+height,end),w,w)
        for t in (0,.25,.5,.75,1):
            box(lg,x+u,guns.ENTRY_Y+6-rise*t,start+run*t,2.2,17,2.2)
        # Guard the high deck edge, without crossing the entry.
        rx = x+u*43/37
        box(la,rx,28,584,3,2.6,96)
        for z in (537,584,631):
            box(lg,rx,20,z,3,16,3)
    beam(lg,(x+side*32,floor-4,root-10),(x+side*34,floor-4,root+44),5,5)
    box(la,x+side*35,floor+.3,root+26+guns.BOW_STAGGER/2,4,.65,51+guns.BOW_STAGGER)
    box(la,x-side*35,floor+.3,root+13,4,.65,26)
    for t in (5,15,25,35,45):
        box(lc,x+side*35,floor+.65,root+t,4.15,.3,2)
        if t<25:
            box(lc,x-side*35,floor+.65,root+t,4.15,.3,2)
    beam(lc,(x-side*9,floor+.3,root+50),(x-side*35,floor+.3,root+30),1.8,.65)
    def guide(u):
        return (x+side*u, floor+.3, root+guns.lip(side*u,x,1)-1.6)
    beam(lc,guide(guns.SHOULDER-3.5),guide(guns.SHOULDER+3.5),1.8,.5)
    bow_gun_rails(x, root, floor)


def bow_gun_rails(x, root, floor):
    """Visual continuation of the stair rails. Both firing lanes stay open."""
    side = 1 if x>0 else -1
    for path in ([(37, guns.BOW_LANDING-root), (36.5,0), (36.5,27), (36.5,48+guns.BOW_STAGGER)],
                 [(-37, guns.BOW_LANDING-root), (-36,0), (-36,27), (-24,37), (-12,46)]):
        for (u,z), (v,w) in zip(path, path[1:]):
            for height, material, width in ((14,"LowerAccent",1.8),(7,"LowerCopper",1.2)):
                beam(material,(x+side*u,floor+height,root+z),
                     (x+side*v,floor+height,root+w),width)
            box("LowerGallery",x+side*v,floor+7,root+w,2,14,2)
            box("LowerCopper",x+side*v,floor+14,root+w,2.2,2,2.2)


def gun_mount_brackets(cx, root, floor, d):
    """Visual-only fork. Keep the centre and underside of the socket open."""
    lg, la, lc = "LowerGallery", "LowerAccent", "LowerCopper"
    socket = root + d * guns.MOUNT
    # Distances run back from the socket towards the deck. A shallow
    # tapered web joins each side of the pedestal to the bevel of the lip.
    def point(offset, back, height):
        return (cx+offset, floor+height, socket-d*back)

    def cheek(side, material, offset, width, profile):
        a = [point(side*offset, z, h) for z,h in profile]
        b = [point(side*(offset+width), z, h) for z,h in profile]
        center = tuple(sum(axis)/len(axis) for axis in zip(*(a+b)))
        loft(material, a, b, center)
        cap(material, a, (-side,0,0))
        cap(material, b, (side,0,0))

    for side in (-1,1):
        cheek(side, lg, 1.52, 1.45, [(8,-.04),(3.35,-.04),(1.35,-1.06),
                                    (1.35,-2.04),(2.12,-2.55),(8,-3.06)])
        cheek(side, la, 2.94, .24, [(7.7,-.43),(4,-.43),(1.65,-1.24),
                                    (1.65,-1.86),(2.32,-2.28),(7.7,-2.72)])
        cyl(lc, point(side*3.13,2.6,-1.54), point(side*3.39,2.6,-1.54), .39, 8)
        # Short flush strap and a pair of fasteners on the deck.
        box(lg, *point(side*2.25,5.55,.025), 1.50,.19,4.46)
        for back in (4.12,6.96):
            cyl(lc, point(side*2.25,back,.09), point(side*2.25,back,.2), .29, 6)


def lower_gallery_meshes():
    # Protruding Stern Engineering Platform cleanly aft of solid hull transom (z in [-810, -646], y = -48).
    # NO under-deck cutout: twin stern stairs bridge cleanly over y=+12 lip at z=-600..-648 then descend to y=-48.
    lg, la, lc = "LowerGallery", "LowerAccent", "LowerCopper"

    # Main protruding stern platform deck slab (x in [-420,+420], z in [-810,-646], y in [-58,-48])
    box(lg, 0.0, -53.0, -728.0, 840.0, 10.0, 164.0)
    for ix in range(-380, 400, 76):
        box(lg, ix + 0.0, -47.4, -728.0, 4.2, 1.2, 156.0)
    for iz in (-792.0, -730.0, -664.0):
        box(lg, 0.0, -47.4, iz, 826.0, 1.2, 4.2)

    # Heavy cantilever keel trusses anchoring stern platform solidly into closed z=-642 transom & y=-82 belly
    for bx in (-380.0, -200.0, 0.0, 200.0, 380.0):
        beam(lg, (bx, -56.0, -792.0), (bx, -68.0, -565.0), 12.0, 10.0)
        beam(lg, (bx, -54.0, -670.0), (bx, -26.0, -636.0), 9.0, 9.0)
        box(lc, bx, -56.0, -648.0, 18.0, 14.0, 12.0)

    # Stern engineering manifold conduits & outer keel diagonal struts
    cyl(lc, (-410.0, -51.0, -804.0), (410.0, -51.0, -804.0), 3.8, 8)
    for sx in (-1, 1):
        cyl(lc, (sx * 412.0, -51.0, -804.0), (sx * 412.0, -51.0, -644.0), 3.8, 8)
        beam(lg, (sx * 412.0, -54.0, -790.0), (sx * 498.0, 4.0, -610.0), 10.0, 10.0)

    # Perimeter safety railings on protruding stern platform
    for sx in (-1, 1):
        box(la, sx * 416.0, -35.5, -728.0, 3.0, 2.6, 160.0)
        box(lc, sx * 416.0, -41.5, -728.0, 2.2, 2.0, 160.0)
        for kz in (-802.0, -748.0, -694.0, -650.0):
            box(lg, sx * 416.0, -41.5, kz, 3.2, 13.5, 3.2)
    # Break the aft railing at both walkways. All trim stays out of the notch.
    inner = guns.OFFSET - guns.HALF_WIDTH - 2
    outer = guns.OFFSET + guns.HALF_WIDTH + 2
    for a, b in ((-417, -outer), (-inner, inner), (outer, 417)):
        box(la, (a+b)/2, -35.5, -806.0, b-a, 2.8, 3.0)
        box(lc, (a+b)/2, -41.5, -806.0, b-a, 2.0, 2.2)
        count = int((b-a)/68) + 1
        for i in range(count+1):
            box(lg, a + (b-a)*i/count, -41.5, -806.0, 3.2, 13.5, 3.2)

    for _, cx, root, floor, d in guns.SOCKETS:
        gun_mount_brackets(cx, root, floor, d)
    for _, cx, root, floor, d in guns.DECKS:
        parts[lg].extend(gun_deck_tris(cx, root, floor, d))
        if d>0:
            bow_stair_meshes(cx, root, floor)
            continue
        for side in (-1, 1):
            x = cx + side * (guns.HALF_WIDTH - 3)
            if d < 0:
                # The gallery slab is only 10 units thick. Tie the lower
                # end of the diagonal brace back into its underside.
                box(lg, x, floor-14, root-4*d, 5.0, 13.0, 7.0)
            beam(lg, (x, floor-19, root-3*d), (x, floor-5, root+36*d), 4.0, 5.0)
            box(la, x, floor+0.2, root+26*d, 4.0, 0.6, 51.0)
            for t in (5, 15, 25, 35, 45):
                box(lc, x, floor+0.6, root+t*d, 4.1, 0.35, 2.0)
            # Paired brass guides indicate the suspended socket.
            guide = guns.SPACING/2 if cx*side>0 else 18
            box(lc, cx+side*guide, floor+0.1, root+51*d, 7.0, 0.4, 2.0)

    # Central main-deck stern safety rail (z = -602, x in [-292, +292]) leaving x=+-335 portals open
    box(la, 0.0, 28.5, -602.0, 580.0, 2.8, 2.8)
    box(lc, 0.0, 22.5, -602.0, 580.0, 2.0, 2.0)
    for kx in range(-280, 300, 56):
        box(lg, kx + 0.0, 22.5, -602.0, 3.0, 13.5, 3.0)

    # Twin companionway stairs: flat top bridge z=-596..-648 at y=+16 (clear of y=+12 lip),
    # then sloped companionway flight z=-648..-738 descending y=+16..-48 onto stern platform!
    for sx in (-1, 1):
        cx = sx * 335.0
        for side_x in (cx - 36.0, cx + 36.0):
            # Portal arch pillars on main deck at z=-600
            box(lg, side_x, 30.0, -600.0, 5.5, 28.0, 5.5)
            # Horizontal bridge stringer + rail (z=-596..-648)
            box(lg, side_x, 14.5, -622.0, 4.5, 7.0, 54.0)
            box(la, side_x, 26.5, -622.0, 2.4, 2.4, 54.0)
            box(lg, side_x, 21.0, -648.0, 2.6, 12.0, 2.6)
            # Sloped stair stringer + crimson handrail (z=-648..-738, y=+16..-48)
            beam(lg, (side_x, 12.0, -648.0), (side_x, -52.0, -738.0), 4.5, 10.0)
            beam(la, (side_x, 25.5, -648.0), (side_x, -38.5, -738.0), 2.4, 2.4)
            for st in range(1, 6):
                u = st / 5.0
                z = -648.0 - u * 90.0
                y = 16.0 - u * 64.0
                box(lg, side_x, y + 5.0, z, 2.4, 12.0, 2.4)

        # Crimson arch lintel & deck threshold strip
        box(la, cx, 43.0, -600.0, 78.0, 5.0, 6.5)
        box(la, cx, 16.4, -597.0, 68.0, 1.2, 5.0)
        # Upper bridge deck apron (z=-596..-648)
        box(lg, cx, 15.2, -622.0, 66.0, 2.2, 52.0)
        # 16 sloped companionway treads (z=-648..-738)
        for t in range(16):
            u = (t + 0.5) / 16.0
            z = -648.0 - u * 90.0
            y = 16.0 - u * 64.0
            box(lg, cx, y - 0.8, z, 64.0, 2.4, 6.4)


def rect_prism_grid_tris(xs, zs, y_bot, y_top):
    tris = []
    nx = len(xs) - 1
    nz = len(zs) - 1
    for ix in range(nx):
        for iz in range(nz):
            x0, x1 = xs[ix], xs[ix + 1]
            z0, z1 = zs[iz], zs[iz + 1]
            emit_quad(tris, (x0, y_top, z0), (x0, y_top, z1), (x1, y_top, z1), (x1, y_top, z0), (0.0, 1.0, 0.0))
            emit_quad(tris, (x0, y_bot, z0), (x1, y_bot, z0), (x1, y_bot, z1), (x0, y_bot, z1), (0.0, -1.0, 0.0))
    for ix in range(nx):
        x0, x1 = xs[ix], xs[ix + 1]
        emit_quad(tris, (x0, y_bot, zs[0]), (x0, y_top, zs[0]), (x1, y_top, zs[0]), (x1, y_bot, zs[0]), (0.0, 0.0, -1.0))
        emit_quad(tris, (x1, y_bot, zs[-1]), (x1, y_top, zs[-1]), (x0, y_top, zs[-1]), (x0, y_bot, zs[-1]), (0.0, 0.0, 1.0))
    for iz in range(nz):
        z0, z1 = zs[iz], zs[iz + 1]
        emit_quad(tris, (xs[0], y_bot, z1), (xs[0], y_top, z1), (xs[0], y_top, z0), (xs[0], y_bot, z0), (-1.0, 0.0, 0.0))
        emit_quad(tris, (xs[-1], y_bot, z0), (xs[-1], y_top, z0), (xs[-1], y_top, z1), (xs[-1], y_bot, z1), (1.0, 0.0, 0.0))
    return tris


def stair_ramp_tris(x0, x1):
    # Closed 2-manifold multi-segment stair slab: upper bridge z=-596..-648 (y=16), sloped flight z=-648..-738 (y=16..-48)
    stations = [
        (-740.0, -48.0, -58.0),
        (-738.0, -48.0, -58.0),
        (-693.0, -16.0, -26.0),
        (-648.0, 16.0, 6.0),
        (-596.0, 16.0, 6.0),
    ]
    return ramp_tris(x0,x1,stations)


def bow_stair_tris(cx, root, floor):
    start, end = guns.BOW_ENTRY, guns.BOW_LANDING
    steps = [(start+(end-start)*t, guns.ENTRY_Y+(floor-guns.ENTRY_Y)*t) for t in (0,.25,.5,.75,1)]
    steps.append((root,floor))
    tris = ramp_tris(cx-guns.STAIR_HALF,cx+guns.STAIR_HALF,[(z,y,y-10) for z,y in steps])
    verify_closed_manifold(tris,95)
    return tris


def ramp_tris(x0,x1,stations):
    tris = []
    for i in range(len(stations) - 1):
        za, yta, yba = stations[i]
        zb, ytb, ybb = stations[i + 1]
        dz = zb - za
        dyt = ytb - yta
        emit_quad(tris, (x0, yta, za), (x0, ytb, zb), (x1, ytb, zb), (x1, yta, za), (0.0, dz, -dyt))
        emit_quad(tris, (x0, yba, za), (x1, yba, za), (x1, ybb, zb), (x0, ybb, zb), (0.0, -dz, dyt))
        emit_quad(tris, (x0, yba, za), (x0, ybb, zb), (x0, ytb, zb), (x0, yta, za), (-1.0, 0.0, 0.0))
        emit_quad(tris, (x1, yba, za), (x1, yta, za), (x1, ytb, zb), (x1, ybb, zb), (1.0, 0.0, 0.0))
    z0, yt0, yb0 = stations[0]
    emit_quad(tris, (x0, yb0, z0), (x0, yt0, z0), (x1, yt0, z0), (x1, yb0, z0), (0.0, 0.0, -1.0))
    z1, yt1, yb1 = stations[-1]
    emit_quad(tris, (x0, yb1, z1), (x1, yb1, z1), (x1, yt1, z1), (x0, yt1, z1), (0.0, 0.0, 1.0))
    return tris


def facility_col_files():
    specs = [
        ("FBSkyPowerCore_COL.xml", "FBSkyPowerCore_Hull", [-36.0, 0.0, 36.0], (-0.5, 16.0), [-30.0, 0.0, 30.0]),
        ("FBSkyBatteryBay_COL.xml", "FBSkyBatteryBay_Hull", [-36.0, 0.0, 36.0], (-0.5, 14.0), [-28.0, 0.0, 28.0]),
        ("FBSkyWaterPump_COL.xml", "FBSkyWaterPump_Hull", [-34.0, 0.0, 34.0], (-0.5, 15.0), [-28.0, 0.0, 28.0]),
    ]
    out = {}
    for fname, hull_name, xs, (y0, y1), zs in specs:
        tris = rect_prism_grid_tris(xs, zs, y0, y1)
        verify_closed_manifold(tris, 95.0)
        out[fname] = build_col_xml(fname, [(hull_name, tris)])

    deck_xs = [-420.0, -370.0, -300.0, -240.0, -180.0, -120.0, -60.0, 0.0, 60.0, 120.0, 180.0, 240.0, 300.0, 370.0, 420.0]
    deck_zs = [-810.0, -755.0, -700.0, -646.0]
    deck_tris = rect_prism_grid_tris(deck_xs, deck_zs, -58.0, -48.0)
    verify_closed_manifold(deck_tris, 95.0)
    port_tris = stair_ramp_tris(-370.0, -300.0)
    verify_closed_manifold(port_tris, 95.0)
    stbd_tris = stair_ramp_tris(300.0, 370.0)
    verify_closed_manifold(stbd_tris, 95.0)
    out["FBSkyLowerGallery_COL.xml"] = build_col_xml(
        "FBSkyLowerGallery_COL.xml",
        [
            ("LowerGallery_Deck", deck_tris),
            ("LowerGallery_StairPort", port_tris),
            ("LowerGallery_StairStarboard", stbd_tris),
            *((name, gun_deck_tris(*pose)) for name, *pose in guns.DECKS),
            *((name+"_stair", bow_stair_tris(x,z,y)) for name,x,z,y,d in guns.DECKS if d>0),
        ],
    )
    return out


def waypoint_meshes():
    # 1. WaypointArrow (FBSkyWaypointArrow.mesh): sleek faceted downward 3D arrow, tip at (0,0,0), height=18.
    wa = "WaypointArrow"
    tip = (0.0, 0.0, 0.0)
    hw = 3.8
    head_y = 8.5
    h_corners = [(-hw, head_y, -hw), (hw, head_y, -hw), (hw, head_y, hw), (-hw, head_y, hw)]
    for i in range(4):
        p1 = h_corners[i]
        p2 = h_corners[(i + 1) % 4]
        mid = mul(add(add(tip, p1), p2), 1.0 / 3.0)
        tri(wa, tip, p1, p2, (mid[0], -0.45, mid[2]))
    cap(wa, h_corners, (0.0, 1.0, 0.0))

    # Solid 4-sided slim shaft + tapered top bevel cap (y in [8.5, 18.0])
    sw, tw = 1.35, 0.95
    y_mid, y_top = 16.8, 18.0
    s_bot = [(-sw, head_y, -sw), (sw, head_y, -sw), (sw, head_y, sw), (-sw, head_y, sw)]
    s_mid = [(-sw, y_mid, -sw), (sw, y_mid, -sw), (sw, y_mid, sw), (-sw, y_mid, sw)]
    s_top = [(-tw, y_top, -tw), (tw, y_top, -tw), (tw, y_top, tw), (-tw, y_top, tw)]
    loft(wa, s_bot, s_mid, (0.0, 0.5 * (head_y + y_mid), 0.0))
    loft(wa, s_mid, s_top, (0.0, 0.5 * (y_mid + y_top), 0.0))
    cap(wa, s_top, (0.0, 1.0, 0.0))

    # 2. WaypointRing (FBSkyWaypointRing.mesh): sleek thin 24-segment target ring (r=8.05..9.00, y=0..0.55) + 4 hairline exterior ticks.
    wr = "WaypointRing"
    segs = 24
    r_in, r_out = 8.05, 9.0
    ry0, ry1 = 0.0, 0.55
    for k in range(segs):
        a0 = tau * k / segs
        a1 = tau * (k + 1) / segs
        am = 0.5 * (a0 + a1)
        ca, sa = cos(am), sin(am)
        i0b = (r_in * cos(a0), ry0, r_in * sin(a0))
        i1b = (r_in * cos(a1), ry0, r_in * sin(a1))
        o0b = (r_out * cos(a0), ry0, r_out * sin(a0))
        o1b = (r_out * cos(a1), ry0, r_out * sin(a1))
        i0t = (r_in * cos(a0), ry1, r_in * sin(a0))
        i1t = (r_in * cos(a1), ry1, r_in * sin(a1))
        o0t = (r_out * cos(a0), ry1, r_out * sin(a0))
        o1t = (r_out * cos(a1), ry1, r_out * sin(a1))
        quad(wr, i0t, o0t, o1t, i1t, (0.0, 1.0, 0.0))
        quad(wr, i0b, i1b, o1b, o0b, (0.0, -1.0, 0.0))
        quad(wr, o0b, o1b, o1t, o0t, (ca, 0.0, sa))
        quad(wr, i0b, i0t, i1t, i1b, (-ca, 0.0, -sa))
    # 4 delicate exterior cardinal ticks (r=9.0..10.6, width 0.70, y in [0.0, 0.65]) leaving inner circle completely open
    for sx in (-1, 1):
        box(wr, sx * 9.8, 0.325, 0.0, 1.6, 0.65, 0.70)
    for sz in (-1, 1):
        box(wr, 0.0, 0.325, sz * 9.8, 0.70, 0.65, 1.6)


def generate(wasteland=True):
    parts.clear()
    hull()
    sack(-1)
    sack(1)
    if wasteland:
        wasteland_details()
    boom()
    mast()
    ram()
    stair_meshes()
    facility_meshes()
    lower_gallery_meshes()
    waypoint_meshes()
    return parts


if __name__ == "__main__":
    wasteland = "--original-hull" not in sys.argv
    generated = generate(wasteland=wasteland)
    steam_uv_tris = generated.pop("__STEAM_UV_TRIS__")
    single_parts = {}
    grouped_parts = defaultdict(list)
    for key, ts in generated.items():
        if "::" in key:
            prefix, mat = key.split("::", 1)
            grouped_parts[prefix].append((mat.encode(), mat.encode(), ts, 1.0 / 16.0))
        else:
            single_parts[key] = ts
    for key, ts in single_parts.items():
        assert 0 < len(ts) < 21845, (key, len(ts))
        uv_scale = 1.0 / 16.0 if key.startswith(("Battery", "Power", "Water", "Core", "Lower")) else 1.0 / 40.0
        data = build_multimat_mesh_bytes([(key.encode(), b"StaticObject", ts, uv_scale)])
        path = SKY_DIR / ((key if key == H else "FBSky" + key) + ".mesh")
        if "--check" in sys.argv:
            assert path.read_bytes() == data, key
        else:
            path.write_bytes(data)
        print(key, len(ts), "tris", len(data), "bytes")

    steam_data = build_uv_mesh_bytes(steam_uv_tris, b"SteamPuff", b"FBSkySteam")
    steam_path = SKY_DIR / "FBSkySteamPuff.mesh"
    if "--check" in sys.argv:
        assert steam_path.read_bytes() == steam_data, "SteamPuff"
    else:
        steam_path.write_bytes(steam_data)
    print("SteamPuff", len(steam_uv_tris), "tris", len(steam_data), "bytes")

    for prefix, submeshes in grouped_parts.items():
        tot = sum(len(s[2]) for s in submeshes)
        data = build_multimat_mesh_bytes(submeshes)
        path = SKY_DIR / ("FBSky" + prefix + ".mesh")
        if "--check" in sys.argv:
            assert path.read_bytes() == data, prefix
        else:
            path.write_bytes(data)
        print(prefix, len(submeshes), "submeshes", tot, "tris", len(data), "bytes")

    cols = {"FBSkyWinchPad_COL.xml": winch_pad_col_bytes()}
    cols.update(facility_col_files())
    for col_name, col_data in cols.items():
        col_path = SKY_DIR / col_name
        if "--check" in sys.argv:
            assert col_path.read_bytes() == col_data, col_name
        else:
            col_path.write_bytes(col_data)
        print(col_name, len(col_data), "bytes")
