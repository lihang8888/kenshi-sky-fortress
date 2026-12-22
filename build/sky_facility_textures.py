"""Deterministic BGRA8 mipmapped DDS textures for 0.0.46.64 shipboard facilities.

Generates:
  - FBSkyBlueGlow.dds      (256x256, 9 mips): cyan-blue glowing capacitor core coils
  - FBSkyEmissiveFlat_n.dds (64x64,  7 mips): flat tangent normal with alpha=0 for Building_Emissive
  - FBSkyPitDark.dds       (64x64,   7 mips): recessed dark oiled iron pit texture
  - FBSkySteamPuff.dds     (128x128, 8 mips): soft multi-octave radial cloud puff for steam

Usage: python build/sky_facility_textures.py [--check]
"""
import math
import struct
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).parent / "render_deps"))
import numpy as np
from build_flat_deck_model import SKY_DIR


def encode_bgra8_dds(rgba: np.ndarray) -> bytes:
    """Encode an NxNx4 uint8 RGBA image with full mipmap chain into BGRA8 DDS bytes."""
    n = int(rgba.shape[0])
    assert rgba.shape == (n, n, 4) and (n & (n - 1)) == 0
    mips = int(round(math.log2(n))) + 1
    header = (
        [124, 0x2100F, n, n, n * 4, 0, mips]
        + [0] * 11
        + [32, 65, 0, 32, 0xFF0000, 0xFF00, 0xFF, 0xFF000000, 0x401008, 0, 0, 0, 0]
    )
    out = [b"DDS " + struct.pack("<31I", *header)]
    # RGBA -> BGRA
    im = np.dstack([rgba[:, :, 2], rgba[:, :, 1], rgba[:, :, 0], rgba[:, :, 3]]).astype("uint8")
    cur = n
    for i in range(mips):
        out.append(im.tobytes())
        if i + 1 < mips:
            cur //= 2
            im = im.reshape(cur, 2, cur, 2, 4).mean((1, 3)).astype("uint8")
    return b"".join(out)


def value_noise(n: int, freq: int, seed: int) -> np.ndarray:
    rng = np.random.default_rng(seed)
    t = rng.normal(size=(freq, freq))
    y, x = np.mgrid[:n, :n]
    u = x * freq / n
    v = y * freq / n
    i = u.astype(int)
    j = v.astype(int)
    u -= i
    v -= j
    u = u * u * (3.0 - 2.0 * u)
    v = v * v * (3.0 - 2.0 * v)
    return (
        (1.0 - v) * ((1.0 - u) * t[j, i] + u * t[j, (i + 1) % freq])
        + v * ((1.0 - u) * t[(j + 1) % freq, i] + u * t[(j + 1) % freq, (i + 1) % freq])
    )


def make_blue_glow() -> bytes:
    n = 256
    y, x = np.mgrid[:n, :n]
    u = x / float(n)
    v = y / float(n)
    # Periodic horizontal capacitor cooling coil bands + vertical bus ridges
    coil = 0.5 + 0.5 * np.sin(v * math.tau * 6.0)
    ridge = 0.5 + 0.5 * np.cos(u * math.tau * 8.0)
    noise = value_noise(n, 8, 46641) * 0.08 + value_noise(n, 32, 46642) * 0.04
    core = np.clip(0.32 + 0.52 * (coil ** 1.4) + 0.16 * (ridge ** 2.0) + noise, 0.08, 1.0)
    r = np.clip(18.0 + 135.0 * (core ** 2.1), 10, 220)
    g = np.clip(62.0 + 175.0 * (core ** 1.25), 35, 245)
    b = np.clip(105.0 + 150.0 * core, 65, 255)
    rgba = np.stack([r, g, b, np.full((n, n), 255.0)], axis=-1).astype("uint8")
    return encode_bgra8_dds(rgba)


def make_emissive_flat_normal() -> bytes:
    n = 64
    rgba = np.zeros((n, n, 4), dtype="uint8")
    rgba[:, :, 0] = 128
    rgba[:, :, 1] = 128
    rgba[:, :, 2] = 255
    rgba[:, :, 3] = 0  # A=0 => Object_Emissive_FP full emissive strength
    return encode_bgra8_dds(rgba)


def make_pit_dark() -> bytes:
    n = 64
    y, x = np.mgrid[:n, :n]
    grit = value_noise(n, 8, 46643) * 4.5 + value_noise(n, 16, 46644) * 3.0
    rib = 3.0 * np.sin(x * math.tau * 4.0 / n) + 2.0 * np.sin(y * math.tau * 4.0 / n)
    base = np.clip(21.0 + grit + rib, 10, 38)
    rgba = np.stack([base, base + 1.0, base + 3.0, np.full((n, n), 255.0)], axis=-1).astype("uint8")
    return encode_bgra8_dds(rgba)


def make_steam_puff() -> bytes:
    n = 128
    y, x = np.mgrid[:n, :n]
    cx = (x + 0.5) / float(n) - 0.5
    cy = (y + 0.5) / float(n) - 0.5
    rad = np.sqrt(cx * cx + cy * cy) * 2.0  # 0 at center, 1 at edge midpoints
    wisp = value_noise(n, 6, 46645) * 0.22 + value_noise(n, 16, 46646) * 0.14
    falloff = np.clip((0.88 - rad + wisp * np.clip(1.0 - rad, 0.0, 1.0)) / 0.88, 0.0, 1.0)
    # Zero cleanly well before border so additive quads never show box edges
    border = np.clip((0.92 - rad) / 0.20, 0.0, 1.0)
    alpha = (falloff ** 1.65) * border
    intensity = np.clip(alpha * 235.0, 0, 235).astype("uint8")
    rgba = np.stack([intensity, intensity, np.clip(intensity * 0.96, 0, 235).astype("uint8"), intensity], axis=-1)
    return encode_bgra8_dds(rgba)


def main():
    check = "--check" in sys.argv
    outputs = {
        SKY_DIR / "FBSkyBlueGlow.dds": make_blue_glow(),
        SKY_DIR / "FBSkyEmissiveFlat_n.dds": make_emissive_flat_normal(),
        SKY_DIR / "FBSkyPitDark.dds": make_pit_dark(),
        SKY_DIR / "FBSkySteamPuff.dds": make_steam_puff(),
    }
    for path, data in outputs.items():
        if check:
            assert path.read_bytes() == data, f"Outdated texture: {path}"
        else:
            path.write_bytes(data)
        print(path.name, len(data), "bytes")


if __name__ == "__main__":
    main()
