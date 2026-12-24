"""Generate the low-complexity flat-bottom drivable platforms (.mesh + _COL.xml).

Usage: python build/build_flat_deck_model.py [--check]
"""
from collections import Counter
from pathlib import Path
import math
import struct
import sys
import xml.etree.ElementTree as ET

import sky_gun_decks as guns

ROOT = Path(__file__).resolve().parents[1]
BUILDINGS_DIR = ROOT / "mod" / "FloatingBaseMovementLab" / "buildings"
FLAT_DIR = BUILDINGS_DIR / "FlatDeck"
FLAT_MESH_PATH = FLAT_DIR / "FlatDeck.mesh"
FLAT_COL_PATH = FLAT_DIR / "FlatDeck_COL.xml"
SKY_DIR = BUILDINGS_DIR / "SkyFortress"
SKY_MESH_PATH = SKY_DIR / "SkyFortress.mesh"
SKY_COL_PATH = SKY_DIR / "SkyFortress_1000x1200_COL.xml"

DECK_BOTTOM = 0.0
DECK_TOP = 12.0
SKY_BOTTOM = 0.0
SKY_TOP = 16.0
UV_SCALE = 1.0 / 40.0


def sub(a, b):
    return (a[0] - b[0], a[1] - b[1], a[2] - b[2])


def dot(a, b):
    return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]


def cross(a, b):
    return (
        a[1] * b[2] - a[2] * b[1],
        a[2] * b[0] - a[0] * b[2],
        a[0] * b[1] - a[1] * b[0],
    )


def normalize(v):
    length = math.sqrt(dot(v, v))
    assert length > 1e-9, f"Degenerate vector {v}"
    return (v[0] / length, v[1] / length, v[2] / length)


def orient_tri(a, b, c, outward_hint):
    """Return (a, b, c, normal) with (b-a)x(c-a) pointing along outward_hint."""
    n = cross(sub(b, a), sub(c, a))
    if dot(n, outward_hint) < 0.0:
        b, c = c, b
        n = cross(sub(b, a), sub(c, a))
    area2 = math.sqrt(dot(n, n))
    assert area2 > 1.0, f"Degenerate triangle {a}, {b}, {c}"
    return (a, b, c, (n[0] / area2, n[1] / area2, n[2] / area2))


def emit_quad(tris, p0, p1, p2, p3, outward_hint):
    """Emit quad (p0->p1->p2->p3) split cleanly across (p0, p2)."""
    tris.append(orient_tri(p0, p1, p2, outward_hint))
    tris.append(orient_tri(p0, p2, p3, outward_hint))


def project_uv(p, normal, uv_scale=UV_SCALE):
    """Planar world-scale UV mapping based on dominant normal axis."""
    ax, ay, az = abs(normal[0]), abs(normal[1]), abs(normal[2])
    if ay >= ax and ay >= az:
        return (p[0] * uv_scale, p[2] * uv_scale)
    if ax >= az:
        return (p[2] * uv_scale, p[1] * uv_scale)
    return (p[0] * uv_scale, p[1] * uv_scale)


def tangent_basis(normal):
    """Construct right-handed orthonormal (T, B) orthogonal to normal."""
    up = (0.0, 0.0, 1.0) if abs(normal[1]) > 0.9 else (0.0, 1.0, 0.0)
    t = normalize(cross(up, normal))
    b = normalize(cross(normal, t))
    return t, b


def qpt(p):
    return (round(p[0], 4), round(p[1], 4), round(p[2], 4))


def verify_closed_manifold(tris, max_edge_limit):
    """Verify closed 2-manifold: outward CCW normals, positive volume, matched half-edges, bounded edge lengths."""
    signed_vol6 = 0.0
    half_edges = Counter()
    max_edge = 0.0
    for a, b, c, n in tris:
        assert dot(cross(sub(b, a), sub(c, a)), n) > 0.0
        signed_vol6 += dot(a, cross(b, c))
        qa, qb, qc = qpt(a), qpt(b), qpt(c)
        for u, v in ((a, b), (b, c), (c, a)):
            d = sub(v, u)
            max_edge = max(max_edge, math.sqrt(dot(d, d)))
        for qu, qv in ((qa, qb), (qb, qc), (qc, qa)):
            assert qu != qv
            half_edges[(qu, qv)] += 1
    assert signed_vol6 > 1000.0, f"Invalid volume {signed_vol6}"
    assert max_edge <= max_edge_limit, f"Edge {max_edge:.2f} exceeds {max_edge_limit}"
    for (u, v), count in half_edges.items():
        assert count == 1, f"Non-manifold edge {u} -> {v} count={count}"
        assert half_edges[(v, u)] == 1, f"Open boundary edge {u} -> {v} without twin"


def perimeter_ring(xs, zs, skip_stern_wall=None):
    """Build ordered CCW perimeter vertices (looking down from +Y)."""
    nx = len(xs) - 1
    nz = len(zs) - 1
    ring = []
    # Stern z=zs[0], left->right
    for ix in range(nx):
        ring.append((xs[ix], zs[0], skip_stern_wall and skip_stern_wall(ix)))
    # Starboard x=xs[-1], stern->bow-chamfer
    for iz in range(nz - 1):
        ring.append((xs[-1], zs[iz], False))
    # Starboard chamfer
    ring.append((xs[-1], zs[-2], False))
    # Bow z=zs[-1], right->left
    for ix in range(nx - 1, 1, -1):
        ring.append((xs[ix], zs[-1], False))
    # Port chamfer
    ring.append((xs[1], zs[-1], False))
    # Port x=xs[0], bow-chamfer->stern
    for iz in range(nz - 1, 0, -1):
        ring.append((xs[0], zs[iz], False))
    return ring


def emit_grid_cap(tris, xs, zs, y, outward_y):
    """Emit subdivided chamfered-bow horizontal cap at elevation y."""
    nx = len(xs) - 1
    nz = len(zs) - 1
    hint = (0.0, outward_y, 0.0)
    for ix in range(nx):
        for iz in range(nz):
            x0, x1 = xs[ix], xs[ix + 1]
            z0, z1 = zs[iz], zs[iz + 1]
            if ix == 0 and iz == nz - 1:
                tris.append(orient_tri((x0, y, z0), (x1, y, z1), (x1, y, z0), hint))
            elif ix == nx - 1 and iz == nz - 1:
                tris.append(orient_tri((x0, y, z0), (x0, y, z1), (x1, y, z0), hint))
            else:
                emit_quad(tris, (x0, y, z0), (x0, y, z1), (x1, y, z1), (x1, y, z0), hint)


def emit_ring_walls(tris, ring, y_bot, y_top):
    """Emit vertical perimeter walls for a CCW XZ ring between y_bot and y_top."""
    n = len(ring)
    for i in range(n):
        x0, z0, skip = ring[i]
        x1, z1, _ = ring[(i + 1) % n]
        if skip:
            continue
        dx, dz = x1 - x0, z1 - z0
        # Walking CCW around XZ (+Z x +X = +Y): outward normal is (+dz, 0, -dx)
        outward = (dz, 0.0, -dx)
        emit_quad(
            tris,
            (x0, y_bot, z0),
            (x0, y_top, z0),
            (x1, y_top, z1),
            (x1, y_bot, z1),
            outward,
        )


def build_grid_deck_walls(xs, zs, y_bot, y_top, chamfer_rows=1, skip_stern_wall=None):
    """Build subdivided chamfered-bow prism with grid edge lengths safe for Havok stitching."""
    nx = len(xs) - 1
    nz = len(zs) - 1
    assert chamfer_rows == 1
    tris = []
    for ix in range(nx):
        for iz in range(nz):
            x0, x1 = xs[ix], xs[ix + 1]
            z0, z1 = zs[iz], zs[iz + 1]
            if ix == 0 and iz == nz - 1:
                tris.append(orient_tri((x0, y_top, z0), (x1, y_top, z1), (x1, y_top, z0), (0.0, 1.0, 0.0)))
                tris.append(orient_tri((x0, y_bot, z0), (x1, y_bot, z0), (x1, y_bot, z1), (0.0, -1.0, 0.0)))
            elif ix == nx - 1 and iz == nz - 1:
                tris.append(orient_tri((x0, y_top, z0), (x0, y_top, z1), (x1, y_top, z0), (0.0, 1.0, 0.0)))
                tris.append(orient_tri((x0, y_bot, z0), (x1, y_bot, z0), (x0, y_bot, z1), (0.0, -1.0, 0.0)))
            else:
                emit_quad(tris, (x0, y_top, z0), (x0, y_top, z1), (x1, y_top, z1), (x1, y_top, z0), (0.0, 1.0, 0.0))
                emit_quad(tris, (x0, y_bot, z0), (x1, y_bot, z0), (x1, y_bot, z1), (x0, y_bot, z1), (0.0, -1.0, 0.0))

    emit_ring_walls(tris, perimeter_ring(xs, zs, skip_stern_wall), y_bot, y_top)
    return tris


def build_flat_deck_geometry():
    """200x300 subdivided deck + welded stern ramp (Y in [0, 12], no internal seam wall)."""
    xs = [-100.0, -50.0, 0.0, 50.0, 100.0]
    zs = [-150.0, -100.0, -50.0, 0.0, 50.0, 100.0, 150.0]
    # Middle two stern cells (ix=1: [-50,0], ix=2: [0,50]) join seamlessly into ramp
    tris = build_grid_deck_walls(xs, zs, DECK_BOTTOM, DECK_TOP, skip_stern_wall=lambda ix: ix in (1, 2))
    z_top, z_tip = -150.0, -200.0
    for x0, x1 in ((-50.0, 0.0), (0.0, 50.0)):
        emit_quad(
            tris,
            (x0, DECK_TOP, z_top),
            (x0, DECK_BOTTOM, z_tip),
            (x1, DECK_BOTTOM, z_tip),
            (x1, DECK_TOP, z_top),
            (0.0, z_top - z_tip, -DECK_TOP),
        )
        emit_quad(
            tris,
            (x0, DECK_BOTTOM, z_top),
            (x1, DECK_BOTTOM, z_top),
            (x1, DECK_BOTTOM, z_tip),
            (x0, DECK_BOTTOM, z_tip),
            (0.0, -1.0, 0.0),
        )
    # Left and right wedge cheeks at X=-50 and X=+50
    tris.append(orient_tri((-50.0, DECK_BOTTOM, z_top), (-50.0, DECK_BOTTOM, z_tip), (-50.0, DECK_TOP, z_top), (-1.0, 0.0, 0.0)))
    tris.append(orient_tri((50.0, DECK_BOTTOM, z_top), (50.0, DECK_TOP, z_top), (50.0, DECK_BOTTOM, z_tip), (1.0, 0.0, 0.0)))
    return tris


def sky_col_top_y(x, z):
    """Main deck Y=16.0 matching visual deck slab; gentle 4-deg bevel down to Y=13.0 on outer armored rim."""
    if abs(x) > 496.0 or z > 596.0 or (abs(x) > 400.0 and z > 480.0):
        return 13.0
    return SKY_TOP


def build_sky_fortress_visual_deck_geometry():
    """Original 1000x1200 visual top deck slab at Y in [0, 16] with 100x120 bow chamfers."""
    return sky_deck_slab(True)


def build_sky_fortress_col_geometry():
    return sky_deck_slab(False)


def sky_deck_slab(visual):
    # Open stairwells through both caps. Keep the original chamfers and
    # the collision actor's overall bounds for flight and deck recognition.
    if visual:
        xs = list(range(-500, 501, 100))
        zs = list(range(-600, 361, 120)) + [420, guns.BOW_ENTRY, 600]
    else:
        xs = [-538, -496, *range(-400, 401, 100), 496, 538]
        zs = list(range(-600, 481, 120)) + [guns.BOW_ENTRY, 596, 638]
    inner, outer = guns.OFFSET - guns.STAIR_HALF, guns.OFFSET + guns.STAIR_HALF
    xs = sorted(set(xs + [-outer, -inner, inner, outer]))
    def top(x, z):
        return SKY_TOP if visual else sky_col_top_y(x, z)
    nx = len(xs) - 1
    nz = len(zs) - 1
    tris = []
    for ix in range(nx):
        for iz in range(nz):
            x0, x1 = xs[ix], xs[ix + 1]
            z0, z1 = zs[iz], zs[iz + 1]
            if z0 >= guns.BOW_ENTRY and inner < abs((x0+x1)/2) < outer:
                continue
            y00 = top(x0, z0)
            y01 = top(x0, z1)
            y11 = top(x1, z1)
            y10 = top(x1, z0)
            if ix == 0 and iz == nz - 1:
                tris.append(orient_tri((x0, y00, z0), (x1, y11, z1), (x1, y10, z0), (0.0, 1.0, 0.0)))
                tris.append(orient_tri((x0, SKY_BOTTOM, z0), (x1, SKY_BOTTOM, z0), (x1, SKY_BOTTOM, z1), (0.0, -1.0, 0.0)))
            elif ix == nx - 1 and iz == nz - 1:
                tris.append(orient_tri((x0, y00, z0), (x0, y01, z1), (x1, y10, z0), (0.0, 1.0, 0.0)))
                tris.append(orient_tri((x0, SKY_BOTTOM, z0), (x1, SKY_BOTTOM, z0), (x0, SKY_BOTTOM, z1), (0.0, -1.0, 0.0)))
            else:
                emit_quad(tris, (x0, y00, z0), (x0, y01, z1), (x1, y11, z1), (x1, y10, z0), (0.0, 1.0, 0.0))
                emit_quad(tris, (x0, SKY_BOTTOM, z0), (x1, SKY_BOTTOM, z0), (x1, SKY_BOTTOM, z1), (x0, SKY_BOTTOM, z1), (0.0, -1.0, 0.0))
    def wall(x0, z0, x1, z1):
        emit_quad(tris, (x0, SKY_BOTTOM, z0), (x0, top(x0,z0), z0),
                  (x1, top(x1,z1), z1), (x1, SKY_BOTTOM, z1),
                  (z1-z0, 0.0, x0-x1))
    ring = perimeter_ring(xs, zs, None)
    for (x0,z0,_), (x1,z1,_) in zip(ring, ring[1:]+ring[:1]):
        if z0 == z1 == zs[-1] and inner < abs((x0+x1)/2) < outer:
            # Traverse the notch from right to left.
            cut = zs[zs.index(guns.BOW_ENTRY):]
            for a, b in zip(cut, cut[1:]):
                wall(x0,b,x0,a)
                wall(x1,a,x1,b)
            wall(x0,cut[0],x1,cut[0])
        else:
            wall(x0,z0,x1,z1)
    if visual:
        # The original chamfer starts at z=480, independent of the new row.
        def adjust(p):
            x, y, z = p
            return (x, y, 480) if abs(x)==500 and z==guns.BOW_ENTRY else p
        tris = [orient_tri(adjust(a), adjust(b), adjust(c), n) for a,b,c,n in tris]
    return tris


def build_sky_fortress_visual_geometry():
    """1000x1200 top deck and rim [0, 16] plus forward 3-tier armored belly (z >= -240), leaving aft hold open."""
    base_xs = [-500.0 + i * 100.0 for i in range(11)]
    base_zs = [-600.0 + i * 120.0 for i in range(11)]
    fwd_zs = [-240.0 + i * 120.0 for i in range(8)]
    tiers = [
        (0.94, -20.0, 0.0),
        (0.84, -42.0, -20.0),
        (0.70, -64.0, -42.0),
    ]
    tris = build_grid_deck_walls(base_xs, base_zs, SKY_BOTTOM, SKY_TOP)
    fwd_outer = perimeter_ring([x * 0.94 for x in base_xs], fwd_zs)
    for idx, (scale, y_bot, y_top) in enumerate(tiers):
        xs = [x * scale for x in base_xs]
        zs = [z if z == -240.0 else z * scale for z in fwd_zs]
        ring = perimeter_ring(xs, zs)
        emit_ring_walls(tris, ring, y_bot, y_top)
        if idx == 0:
            pass
        if idx + 1 < len(tiers):
            ns, _, _ = tiers[idx + 1]
            nxs = [x * ns for x in base_xs]
            nzs = [z if z == -240.0 else z * ns for z in fwd_zs]
            inner_ring = perimeter_ring(nxs, nzs)
            n = len(ring)
            for i in range(n):
                ox0, oz0, _ = ring[i]
                ox1, oz1, _ = ring[(i + 1) % n]
                ix0, iz0, _ = inner_ring[i]
                ix1, iz1, _ = inner_ring[(i + 1) % n]
                emit_quad(tris, (ox0, y_bot, oz0), (ox1, y_bot, oz1), (ix1, y_bot, iz1), (ix0, y_bot, iz0), (0.0, -1.0, 0.0))
    bottom_scale, bottom_y, _ = tiers[-1]
    bxs = [x * bottom_scale for x in base_xs]
    bzs = [z if z == -240.0 else z * bottom_scale for z in fwd_zs]
    emit_grid_cap(tris, bxs, bzs, bottom_y, -1.0)
    return tris


def ogre_chunk(cid, payload):
    return struct.pack("<HI", cid, 6 + len(payload)) + payload


def build_multimat_mesh_bytes(submeshes, default_uv_scale=UV_SCALE):
    """Serialize [MeshSerializer_v1.8] with multiple named submeshes/materials (64B stride)."""
    elems = b"".join(
        ogre_chunk(0x5110, struct.pack("<HHHHH", 0, typ, sem, off, 0))
        for typ, sem, off in (
            (2, 1, 0),    # POSITION float3
            (2, 4, 12),   # NORMAL float3
            (1, 7, 24),   # TEXCOORD float2
            (10, 5, 32),  # DIFFUSE ABGR
            (3, 9, 36),   # TANGENT float4
            (2, 8, 52),   # BINORMAL float3
        )
    )
    vdecl = ogre_chunk(0x5100, elems)
    op = ogre_chunk(0x4010, struct.pack("<H", 4))  # OT_TRIANGLE_LIST

    submesh_chunks = []
    name_elems = []
    xs, ys, zs = [], [], []
    submesh_idx = 0
    for entry in submeshes:
        if len(entry) == 3:
            submesh_name, mat_name, tris = entry
            uv_scale = default_uv_scale
        else:
            submesh_name, mat_name, tris, uv_scale = entry
        if not tris:
            continue
        vcnt = len(tris) * 3
        assert vcnt <= 65535, f"Submesh {submesh_name} vertex count {vcnt} exceeds uint16 limit"
        vbuf = bytearray()
        for a, b, c, n in tris:
            t, bvec = tangent_basis(n)
            for p in (a, b, c):
                u, v = project_uv(p, n, uv_scale)
                vbuf.extend(
                    struct.pack(
                        "<3f3f2fI4f3f",
                        p[0], p[1], p[2],
                        n[0], n[1], n[2],
                        u, v,
                        0xFFFFFFFF,
                        t[0], t[1], t[2], 1.0,
                        bvec[0], bvec[1], bvec[2],
                    )
                )
                xs.append(p[0]); ys.append(p[1]); zs.append(p[2])
        assert len(vbuf) == vcnt * 64
        idx_bytes = struct.pack(f"<{vcnt}H", *range(vcnt))
        vdata = ogre_chunk(0x5210, bytes(vbuf))
        vb = ogre_chunk(0x5200, struct.pack("<HH", 0, 64) + vdata)
        geom = ogre_chunk(0x5000, struct.pack("<I", vcnt) + vdecl + vb)
        submesh_payload = (
            mat_name
            + b"\n"
            + struct.pack("<BIB", 0, vcnt, 0)
            + idx_bytes
            + geom
            + op
        )
        submesh_chunks.append(ogre_chunk(0x4000, submesh_payload))
        name_elems.append(ogre_chunk(0xA100, struct.pack("<H", submesh_idx) + submesh_name + b"\n"))
        submesh_idx += 1

    assert submesh_chunks, "Mesh must have at least one non-empty submesh"
    min_pt = (min(xs), min(ys), min(zs))
    max_pt = (max(xs), max(ys), max(zs))
    radius = math.sqrt(max(x * x + y * y + z * z for x, y, z in zip(xs, ys, zs)))
    bounds = ogre_chunk(0x9000, struct.pack("<7f", *min_pt, *max_pt, radius))
    name_table = ogre_chunk(0xA000, b"".join(name_elems))
    mesh = ogre_chunk(0x3000, struct.pack("<B", 0) + b"".join(submesh_chunks) + bounds + name_table)
    return struct.pack("<H", 0x1000) + b"[MeshSerializer_v1.8]\n" + mesh


def build_mesh_bytes(tris, submesh_name=b"FlatDeck"):
    """Serialize [MeshSerializer_v1.8] with 64B vertex stride matching Kenshi buildings."""
    return build_multimat_mesh_bytes([(submesh_name, b"StaticObject", tris, UV_SCALE)])


def build_uv_mesh_bytes(uv_tris, submesh_name=b"SteamPuff", mat_name=b"StaticObject"):
    """Serialize [MeshSerializer_v1.8] with explicit (u, v) per vertex: (pa, uva, pb, uvb, pc, uvc, n)."""
    elems = b"".join(
        ogre_chunk(0x5110, struct.pack("<HHHHH", 0, typ, sem, off, 0))
        for typ, sem, off in (
            (2, 1, 0),
            (2, 4, 12),
            (1, 7, 24),
            (10, 5, 32),
            (3, 9, 36),
            (2, 8, 52),
        )
    )
    vdecl = ogre_chunk(0x5100, elems)
    op = ogre_chunk(0x4010, struct.pack("<H", 4))
    vcnt = len(uv_tris) * 3
    assert 0 < vcnt <= 65535
    vbuf = bytearray()
    xs, ys, zs = [], [], []
    for pa, uva, pb, uvb, pc, uvc, n in uv_tris:
        t, bvec = tangent_basis(n)
        for p, (u, v) in ((pa, uva), (pb, uvb), (pc, uvc)):
            vbuf.extend(
                struct.pack(
                    "<3f3f2fI4f3f",
                    p[0], p[1], p[2],
                    n[0], n[1], n[2],
                    u, v,
                    0xFFFFFFFF,
                    t[0], t[1], t[2], 1.0,
                    bvec[0], bvec[1], bvec[2],
                )
            )
            xs.append(p[0]); ys.append(p[1]); zs.append(p[2])
    idx_bytes = struct.pack(f"<{vcnt}H", *range(vcnt))
    vdata = ogre_chunk(0x5210, bytes(vbuf))
    vb = ogre_chunk(0x5200, struct.pack("<HH", 0, 64) + vdata)
    geom = ogre_chunk(0x5000, struct.pack("<I", vcnt) + vdecl + vb)
    submesh_payload = mat_name + b"\n" + struct.pack("<BIB", 0, vcnt, 0) + idx_bytes + geom + op
    submesh_chunk = ogre_chunk(0x4000, submesh_payload)
    min_pt = (min(xs), min(ys), min(zs))
    max_pt = (max(xs), max(ys), max(zs))
    radius = math.sqrt(max(x * x + y * y + z * z for x, y, z in zip(xs, ys, zs)))
    bounds = ogre_chunk(0x9000, struct.pack("<7f", *min_pt, *max_pt, radius))
    name_table = ogre_chunk(0xA000, ogre_chunk(0xA100, struct.pack("<H", 0) + submesh_name + b"\n"))
    mesh = ogre_chunk(0x3000, struct.pack("<B", 0) + submesh_chunk + bounds + name_table)
    return struct.pack("<H", 0x1000) + b"[MeshSerializer_v1.8]\n" + mesh


def to_physx_point(p):
    """OGRE Y-up -> Kenshi PhysX Z-up: (x_col, y_col, z_col) = (x, -z, y), det = +1."""
    return (p[0], -p[2], p[1])


def format_float(v):
    return f"{0.0 if abs(v) < 1e-12 else v:.6f}".rstrip("0").rstrip(".") or "0"


def col_mesh_block(mesh_id, tris):
    points = []
    indices = []
    pt_map = {}
    for a, b, c, _ in tris:
        tri_idx = []
        for p in (a, b, c):
            qp = to_physx_point(p)
            key = tuple(round(val, 4) for val in qp)
            if key not in pt_map:
                pt_map[key] = len(points)
                points.append(qp)
            tri_idx.append(pt_map[key])
        indices.extend(tri_idx)
    pts_str = " ".join(format_float(c) for pt in points for c in pt)
    idx_str = " ".join(str(i) for i in indices)
    return (
        f'        <NxTriangleMeshDesc id="{mesh_id}">\n'
        f'            <NxSimpleTriangleMesh>\n'
        f'                <points>{pts_str}</points>\n'
        f'                <triangles>{idx_str}</triangles>\n'
        f'            </NxSimpleTriangleMesh>\n'
        f'        </NxTriangleMeshDesc>'
    )


def build_col_xml(collection_id, actors):
    actor_lines = "\n".join(
        f'            <NxActorDesc hasBody="false" id="Actor_{idx}" name="{actor_id}">\n'
        f'                <NxTriangleMeshShapeDesc meshData="{actor_id}"/>\n'
        f'            </NxActorDesc>'
        for idx, (actor_id, _) in enumerate(actors)
    )
    mesh_blocks = "\n".join(col_mesh_block(actor_id, tris) for actor_id, tris in actors)
    xml = (
        '<?xml version="1.0" ?>\n'
        '<NXUSTREAM2>\n'
        f'    <NxuPhysicsCollection id="{collection_id}" nxuVersion="103" sdkVersion="284">\n'
        '        <NxSceneDesc hasFilter="false" hasLimits="false" hasMaxBounds="false" id="collision">\n'
        f'{actor_lines}\n'
        '        </NxSceneDesc>\n'
        f'{mesh_blocks}\n'
        '    </NxuPhysicsCollection>\n'
        '</NXUSTREAM2>\n'
    )
    return xml.encode("utf-8")


def verify_outputs(mesh_bytes, col_bytes, expected_vcnt, expected_mesh_bounds, expected_col_bounds, expected_actors):
    cid, = struct.unpack_from("<H", mesh_bytes, 0)
    assert cid == 0x1000
    nl = mesh_bytes.find(b"\n", 2)
    assert mesh_bytes[2:nl] == b"[MeshSerializer_v1.8]"
    pos = nl + 1
    mcid, mlen = struct.unpack_from("<HI", mesh_bytes, pos)
    assert mcid == 0x3000 and pos + mlen == len(mesh_bytes)
    cur = pos + 7
    bounds = None
    while cur < len(mesh_bytes):
        scid, slen = struct.unpack_from("<HI", mesh_bytes, cur)
        assert cur + slen <= len(mesh_bytes)
        if scid == 0x4000:
            q = mesh_bytes.find(b"\n", cur + 6) + 1
            q += 1
            icnt, = struct.unpack_from("<I", mesh_bytes, q); q += 5 + icnt * 2
            gcid, glen = struct.unpack_from("<HI", mesh_bytes, q)
            assert gcid == 0x5000
            vcnt, = struct.unpack_from("<I", mesh_bytes, q + 6)
            assert icnt == vcnt == expected_vcnt, (icnt, vcnt, expected_vcnt)
            vdata_off = mesh_bytes.find(struct.pack("<H", 0x5210), q)
            dlen, = struct.unpack_from("<I", mesh_bytes, vdata_off + 2)
            assert dlen == 6 + vcnt * 64
            ys = [struct.unpack_from("<f", mesh_bytes, vdata_off + 6 + i * 64 + 4)[0] for i in range(vcnt)]
            assert min(ys) == expected_mesh_bounds[1] and max(ys) == expected_mesh_bounds[4]
        elif scid == 0x9000:
            bounds = struct.unpack_from("<7f", mesh_bytes, cur + 6)
        cur += slen
    assert cur == len(mesh_bytes)
    assert bounds[:6] == expected_mesh_bounds, bounds

    root = ET.fromstring(col_bytes.decode("utf-8"))
    actors = root.findall("./NxuPhysicsCollection/NxSceneDesc/NxActorDesc")
    assert [a.attrib["name"] for a in actors] == expected_actors
    tmeshes = root.findall("./NxuPhysicsCollection/NxTriangleMeshDesc")
    assert [m.attrib["id"] for m in tmeshes] == expected_actors
    zs, ys = [], []
    for tm in tmeshes:
        pts = [float(x) for x in tm.findtext("./NxSimpleTriangleMesh/points").split()]
        ys.extend(pts[1::3])
        zs.extend(pts[2::3])
    assert min(zs) == expected_col_bounds[1] and max(zs) == expected_col_bounds[4]
    assert min(ys) == -expected_col_bounds[5] and max(ys) == -expected_col_bounds[2]


def main():
    flat_tris = build_flat_deck_geometry()
    verify_closed_manifold(flat_tris, 80.0)
    flat_mesh = build_mesh_bytes(flat_tris, b"FlatDeck")
    flat_col = build_col_xml("FlatDeck_COL.xml", [("FlatDeck_Hull", flat_tris)])
    flat_bounds = (-100.0, 0.0, -200.0, 100.0, 12.0, 150.0)
    verify_outputs(flat_mesh, flat_col, len(flat_tris) * 3, flat_bounds, flat_bounds, ["FlatDeck_Hull"])

    sky_mesh_tris = build_sky_fortress_visual_deck_geometry()
    verify_closed_manifold(sky_mesh_tris, 165.0)
    sky_mesh = build_mesh_bytes(sky_mesh_tris, b"SkyFortress")
    sky_col_tris = build_sky_fortress_col_geometry()
    verify_closed_manifold(sky_col_tris, 165.0)
    sky_col = build_col_xml("SkyFortress_1000x1200_COL.xml", [("SkyFortress_Hull", sky_col_tris)])
    sky_col_alias = build_col_xml("SkyFortress_COL.xml", [("SkyFortress_Hull", sky_col_tris)])
    sky_mesh_bounds = (-500.0, 0.0, -600.0, 500.0, 16.0, 600.0)
    sky_col_bounds = (-538.0, 0.0, -600.0, 538.0, 16.0, 638.0)
    verify_outputs(
        sky_mesh,
        sky_col,
        len(sky_mesh_tris) * 3,
        sky_mesh_bounds,
        sky_col_bounds,
        ["SkyFortress_Hull"],
    )

    targets = [
        (FLAT_MESH_PATH, FLAT_COL_PATH, flat_mesh, flat_col, f"{len(flat_tris)} tris, 1 watertight actor"),
        (SKY_MESH_PATH, SKY_COL_PATH, sky_mesh, sky_col, f"{len(sky_mesh_tris)} visual / {len(sky_col_tris)} col tris (Plan A beveled rim), 1 watertight actor"),
    ]

    if "--sky-only" in sys.argv:
        targets = [targets[1]]
    if "--check" in sys.argv:
        for mesh_p, col_p, mesh_b, col_b, _ in targets:
            assert mesh_p.read_bytes() == mesh_b, f"Outdated mesh: {mesh_p}"
            assert col_p.read_bytes() == col_b, f"Outdated col: {col_p}"
            print(f"CHECK PASS: {mesh_p.name} ({len(mesh_b)}B) and {col_p.name} ({len(col_b)}B) match.")
        if "--sky-only" in sys.argv: return
        col_alias_p = SKY_DIR / "SkyFortress_COL.xml"
        assert col_alias_p.read_bytes() == sky_col_alias, f"Outdated col: {col_alias_p}"
        print(f"CHECK PASS: {col_alias_p.name} ({len(sky_col_alias)}B) matches.")
        return

    for mesh_p, col_p, mesh_b, col_b, note in targets:
        mesh_p.parent.mkdir(parents=True, exist_ok=True)
        mesh_p.write_bytes(mesh_b)
        col_p.write_bytes(col_b)
        print(f"GENERATED: {mesh_p} ({len(mesh_b)}B, {note})")
        print(f"GENERATED: {col_p} ({len(col_b)}B)")
    if "--sky-only" in sys.argv: return
    col_alias_p = SKY_DIR / "SkyFortress_COL.xml"
    col_alias_p.write_bytes(sky_col_alias)
    print(f"GENERATED: {col_alias_p} ({len(sky_col_alias)}B)")


if __name__ == "__main__":
    main()
