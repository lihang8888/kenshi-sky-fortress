"""Render an accurate 1024x1024 Steam Workshop cover directly from the latest SkyFortress geometry.

No game client is launched. Uses build/render_deps (Mitsuba 3.9.1 scalar_rgb + numpy).
"""
from __future__ import annotations

import math
from pathlib import Path
import struct
import sys

ROOT = Path(__file__).resolve().parents[1]
BUILD_DIR = ROOT / "build"
sys.path.insert(0, str(BUILD_DIR / "render_deps"))
sys.path.insert(0, str(BUILD_DIR))

import mitsuba as mi  # noqa: E402

mi.set_variant("scalar_rgb")

import build_flat_deck_model as bf  # noqa: E402
import build_sky_hull_mesh as bm  # noqa: E402

OUT_DIR = BUILD_DIR / "airship-preview-steam"
OUT_DIR.mkdir(parents=True, exist_ok=True)
CANVAS_TEX = BUILD_DIR / "airship-preview-36" / "canvas.png"
KENSHI_WINDMILL_DIR = Path(r"E:\steam\steamapps\common\Kenshi\data\buildings\windmill")


COLORS = {
    "SkyFortressHull": (0.075, 0.068, 0.062),
    "KeelIron": (0.060, 0.052, 0.048),
    "Envelope": (0.335, 0.239, 0.136),
    "Oxide": (0.240, 0.085, 0.045),
    "Patch": (0.220, 0.145, 0.088),
    "Scute": (0.175, 0.130, 0.085),
    "Sheet": (0.115, 0.110, 0.100),
    "LowerGallery": (0.165, 0.145, 0.125),
    "LowerAccent": (0.280, 0.090, 0.045),
    "LowerCopper": (0.230, 0.155, 0.095),
    "Deck": (0.215, 0.188, 0.158),
    "DeckSeam": (0.110, 0.095, 0.082),
    "Duct": (0.120, 0.108, 0.092),
    "Rotor": (0.160, 0.125, 0.088),
    "Ground": (0.340, 0.255, 0.172),
}


def load_kenshi_windmill_tris(mesh_name: str):
    """Parse Kenshi Ogre binary .mesh triangles directly, matching build/render_airship.py."""
    data = (KENSHI_WINDMILL_DIR / f"{mesh_name}.mesh").read_bytes()
    a = data.find(b"\n", data.find(b"\n") + 14) + 1
    n = struct.unpack_from("<BIB", data, a)[1]
    raw = struct.unpack_from(f"<{n}H", data, a + 6)
    p = a + 6 + n * 2
    assert struct.unpack_from("<H", data, p)[0] == 0x5000
    p += 10
    p += struct.unpack_from("<I", data, p + 2)[0]
    assert struct.unpack_from("<HH", data, p + 6) == (0, 56)
    tris = []
    for j in range(0, len(raw), 3):
        tri_pts = [struct.unpack_from("<3f", data, p + 16 + i * 56) for i in raw[j : j + 3]]
        if len(set(tri_pts)) == 3:
            tris.append((tri_pts[0], tri_pts[1], tri_pts[2], None))
    return tris


def add_box(tris, cx: float, cy: float, cz: float, sx: float, sy: float, sz: float) -> None:
    hx, hy, hz = sx * 0.5, sy * 0.5, sz * 0.5
    p000 = (cx - hx, cy - hy, cz - hz)
    p100 = (cx + hx, cy - hy, cz - hz)
    p110 = (cx + hx, cy + hy, cz - hz)
    p010 = (cx - hx, cy + hy, cz - hz)
    p001 = (cx - hx, cy - hy, cz + hz)
    p101 = (cx + hx, cy - hy, cz + hz)
    p111 = (cx + hx, cy + hy, cz + hz)
    p011 = (cx - hx, cy + hy, cz + hz)
    for a, b, c, d, n in (
        (p010, p011, p111, p110, (0.0, 1.0, 0.0)),
        (p000, p100, p101, p001, (0.0, -1.0, 0.0)),
        (p001, p101, p111, p011, (0.0, 0.0, 1.0)),
        (p100, p000, p010, p110, (0.0, 0.0, -1.0)),
        (p101, p100, p110, p111, (1.0, 0.0, 0.0)),
        (p000, p001, p011, p010, (-1.0, 0.0, 0.0)),
    ):
        tris.append((a, b, c, n))
        tris.append((a, c, d, n))


def build_scene_parts():
    raw = bm.generate(wasteland=True)
    raw.pop("__STEAM_UV_TRIS__", None)

    keep = (
        "SkyFortressHull",
        "KeelIron",
        "Envelope",
        "Oxide",
        "Patch",
        "Scute",
        "Sheet",
        "LowerGallery",
        "LowerAccent",
        "LowerCopper",
    )
    scene_parts = {}
    for key in keep:
        assert key in raw and len(raw[key]) > 0, f"Missing expected SkyFortress part: {key}"
        scene_parts[key] = raw[key]

    scene_parts["Deck"] = bf.build_sky_fortress_visual_deck_geometry()

    seams = []
    for z in (-480.0, -360.0, -240.0, -120.0, 0.0, 120.0, 240.0, 360.0, 480.0):
        add_box(seams, 0.0, 16.15, z, 992.0, 0.30, 1.4)
    for x in (-400.0, -300.0, -200.0, -100.0, 0.0, 100.0, 200.0, 300.0, 400.0):
        if abs(x) == 400.0:
            # Clip at bow chamfer Z = 480
            z_min, z_max = -596.0, 480.0
        else:
            z_min, z_max = -596.0, 596.0
        add_box(seams, x, 16.15, 0.5 * (z_min + z_max), 1.4, 0.30, z_max - z_min)
    scene_parts["DeckSeam"] = seams

    base_duct = load_kenshi_windmill_tris("windmill03_head")
    base_rotor = load_kenshi_windmill_tris("windmill03_blades_5")
    duct_tris = []
    rotor_tris = []
    for side in (-1.0, 1.0):
        for zc in (-297.0, 297.0):
            for a, b, c, n in base_duct:
                pa = (side * 966.0 + a[0] * 1.12, a[1] * 1.12 + 56.0, a[2] * 1.12 + zc)
                pb = (side * 966.0 + b[0] * 1.12, b[1] * 1.12 + 56.0, b[2] * 1.12 + zc)
                pc = (side * 966.0 + c[0] * 1.12, c[1] * 1.12 + 56.0, c[2] * 1.12 + zc)
                duct_tris.append((pa, pb, pc, n))
            for a, b, c, n in base_rotor:
                pa = (side * 966.0 + a[0] * 1.12, a[1] * 1.12 + 56.0, (a[2] + 17.0) * 1.12 + zc)
                pb = (side * 966.0 + b[0] * 1.12, b[1] * 1.12 + 56.0, (b[2] + 17.0) * 1.12 + zc)
                pc = (side * 966.0 + c[0] * 1.12, c[1] * 1.12 + 56.0, (c[2] + 17.0) * 1.12 + zc)
                rotor_tris.append((pa, pb, pc, n))
    scene_parts["Duct"] = duct_tris
    scene_parts["Rotor"] = rotor_tris

    ground_tris = []
    step = 180.0
    def dune_pt(i: int, j: int):
        x = i * step
        z = j * step
        y = -440.0 + math.sin(0.45 * i + 0.31 * j) * 52.0 + math.cos(0.72 * j) * 26.0
        return (x, y, z)

    for i in range(-65, 65):
        for j in range(-65, 65):
            bf.emit_quad(
                ground_tris,
                dune_pt(i, j),
                dune_pt(i + 1, j),
                dune_pt(i + 1, j + 1),
                dune_pt(i, j + 1),
                (0.0, 1.0, 0.0),
            )
    scene_parts["Ground"] = ground_tris
    return scene_parts


def write_obj(path: Path, tris, with_canvas_uv: bool) -> None:
    with path.open("w", encoding="utf-8") as f:
        for a, b, c, _ in tris:
            f.write(f"v {a[0]:.6f} {a[1]:.6f} {a[2]:.6f}\n")
            f.write(f"v {b[0]:.6f} {b[1]:.6f} {b[2]:.6f}\n")
            f.write(f"v {c[0]:.6f} {c[1]:.6f} {c[2]:.6f}\n")
        if with_canvas_uv:
            for a, b, c, n in tris:
                for v in (a, b, c):
                    u, w = bf.project_uv(v, n)
                    f.write(f"vt {u * 0.115:.6f} {1.0 - w * 0.115:.6f}\n")
            for idx in range(1, len(tris) * 3 + 1, 3):
                f.write(f"f {idx}/{idx} {idx + 1}/{idx + 1} {idx + 2}/{idx + 2}\n")
        else:
            for idx in range(1, len(tris) * 3 + 1, 3):
                f.write(f"f {idx} {idx + 1} {idx + 2}\n")


def render_preview(width: int = 1024, height: int = 1024, spp: int = 48) -> Path:
    parts = build_scene_parts()
    transform = mi.ScalarTransform4f

    scene_dict = {
        "type": "scene",
        "integrator": {"type": "path", "max_depth": 4},
        "sky": {"type": "constant", "radiance": {"type": "rgb", "value": [0.76, 0.84, 0.96]}},
        "sun": {
            "type": "directional",
            "direction": [-0.55, -0.82, 0.38],
            "irradiance": {"type": "rgb", "value": [5.2, 4.35, 3.35]},
        },
        "sensor": {
            "type": "perspective",
            "fov": 42,
            "to_world": transform.look_at(
                origin=[1980, 940, -2280],
                target=[35, -30, -80],
                up=[0, 1, 0],
            ),
            "film": {
                "type": "hdrfilm",
                "width": width,
                "height": height,
                "filter": {"type": "gaussian"},
            },
            "sampler": {"type": "independent", "sample_count": spp},
        },
    }

    for name, tris in parts.items():
        obj_path = OUT_DIR / f"{name}.obj"
        write_obj(obj_path, tris, with_canvas_uv=(name == "Envelope"))
        reflectance = (
            {"type": "bitmap", "filename": str(CANVAS_TEX)}
            if name == "Envelope"
            else {"type": "rgb", "value": COLORS[name]}
        )
        scene_dict[f"part_{name}"] = {
            "type": "obj",
            "filename": str(obj_path),
            "face_normals": True,
            "bsdf": {
                "type": "twosided",
                "bsdf": {
                    "type": "diffuse",
                    "reflectance": reflectance,
                },
            },
        }

    scene = mi.load_dict(scene_dict)
    image = mi.render(scene, spp=spp)
    out_png = OUT_DIR / "preview_1024.png"
    mi.util.write_bitmap(str(out_png), image)
    print(f"Rendered {out_png} ({width}x{height}, spp={spp})")
    return out_png


if __name__ == "__main__":
    render_preview()
