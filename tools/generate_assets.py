"""Generates the demo assets used by the scene files (textures in assets/textures, models in assets/models).

Only the Python standard library is used (zlib + struct to write PNG files), so it runs anywhere:
    python -I tools/generate_assets.py
The generated files are committed, so this script only needs to be run again to change the assets.
"""
import math
import os
import struct
import sys
import zlib

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
TEXTURES = os.path.join(ROOT, "assets", "textures")
MODELS = os.path.join(ROOT, "assets", "models")


# ------------------------------------------------------------ PNG writing ------------------------------------------------------------

def write_png(path, width, height, pixel):
    """Writes an RGBA PNG. pixel(x, y) returns (r, g, b, a) floats in [0, 1]; y = 0 is the top row."""
    raw = bytearray()
    for y in range(height):
        raw.append(0)  # filter type 0 (none) for every row
        for x in range(width):
            r, g, b, a = pixel(x, y)
            raw += bytes(max(0, min(255, int(c * 255 + 0.5))) for c in (r, g, b, a))

    def chunk(kind, data):
        body = kind + data
        return struct.pack(">I", len(data)) + body + struct.pack(">I", zlib.crc32(body) & 0xFFFFFFFF)

    header = struct.pack(">IIBBBBB", width, height, 8, 6, 0, 0, 0)  # 8 bits per channel, color type 6 = RGBA
    with open(path, "wb") as f:
        f.write(b"\x89PNG\r\n\x1a\n")
        f.write(chunk(b"IHDR", header))
        f.write(chunk(b"IDAT", zlib.compress(bytes(raw), 9)))
        f.write(chunk(b"IEND", b""))
    print("wrote", os.path.relpath(path, ROOT))


# ------------------------------------------------------------ Noise helpers ------------------------------------------------------------

def hash2(ix, iy, seed):
    h = (ix * 374761393 + iy * 668265263 + seed * 2147483647) & 0xFFFFFFFF
    h = ((h ^ (h >> 13)) * 1274126177) & 0xFFFFFFFF
    return ((h ^ (h >> 16)) & 0xFFFF) / 65535.0


def value_noise(x, y, seed, period):
    """Smooth value noise that tiles every `period` cells."""
    ix, iy = math.floor(x), math.floor(y)
    fx, fy = x - ix, y - iy
    sx, sy = fx * fx * (3 - 2 * fx), fy * fy * (3 - 2 * fy)

    def h(a, b):
        return hash2(a % period, b % period, seed)

    top = h(ix, iy) * (1 - sx) + h(ix + 1, iy) * sx
    bottom = h(ix, iy + 1) * (1 - sx) + h(ix + 1, iy + 1) * sx
    return top * (1 - sy) + bottom * sy


def fbm(x, y, seed, period, octaves=4):
    total, amplitude, norm = 0.0, 1.0, 0.0
    for _ in range(octaves):
        total += value_noise(x, y, seed, period) * amplitude
        norm += amplitude
        x, y, period, amplitude = x * 2, y * 2, period * 2, amplitude * 0.5
    return total / norm


def mix(a, b, t):
    return tuple(a[i] * (1 - t) + b[i] * t for i in range(len(a)))


def smoothstep(e0, e1, x):
    t = max(0.0, min(1.0, (x - e0) / (e1 - e0)))
    return t * t * (3 - 2 * t)


# ------------------------------------------------------------ Textures ------------------------------------------------------------

def checkers(x, y):
    on = ((x // 32) + (y // 32)) % 2 == 0
    return (0.95, 0.95, 0.95, 1.0) if on else (0.2, 0.25, 0.35, 1.0)


def ground(x, y):
    # Grass-like noise with a light tile grid every 64 pixels
    n = fbm(x / 32.0, y / 32.0, 7, 16)
    color = mix((0.18, 0.38, 0.12, 1.0), (0.35, 0.55, 0.2, 1.0), n)
    if x % 64 < 2 or y % 64 < 2:
        color = mix(color, (0.85, 0.85, 0.75, 1.0), 0.6)
    return color


SKY_W, SKY_H = 1024, 512


def sky(x, y):
    # Equirectangular map: x -> longitude, y -> latitude (top row = straight up)
    lon = x / SKY_W * 2 * math.pi
    lat = (0.5 - (y + 0.5) / SKY_H) * math.pi
    zenith, horizon, below = (0.12, 0.3, 0.7), (0.75, 0.85, 0.95), (0.3, 0.33, 0.36)
    if lat >= 0:
        color = mix(horizon, zenith, math.pow(lat / (math.pi / 2), 0.6))
        # Soft clouds that fade out near the horizon and at the zenith
        c = fbm(x / 64.0, y / 32.0, 3, 16)
        cloud = smoothstep(0.55, 0.75, c) * smoothstep(0.0, 0.25, lat) * (1 - smoothstep(1.0, 1.4, lat))
        color = mix(color, (1.0, 1.0, 1.0), cloud * 0.85)
    else:
        color = mix(horizon, below, min(1.0, -lat / 0.3))
    # The sun: a bright disk with a glow, at longitude 60 degrees and latitude 25 degrees
    sun = (math.cos(math.radians(25)) * math.cos(math.radians(60)), math.sin(math.radians(25)), math.cos(math.radians(25)) * math.sin(math.radians(60)))
    d = (math.cos(lat) * math.cos(lon), math.sin(lat), math.cos(lat) * math.sin(lon))
    cos_angle = sum(a * b for a, b in zip(sun, d))
    glow = math.pow(max(0.0, cos_angle), 64) * 0.6 + (1.0 if cos_angle > 0.9995 else 0.0)
    color = mix(color, (1.0, 0.95, 0.8), min(1.0, glow))
    return (*color, 1.0)


def glass(x, y):
    # A semi-transparent tinted pane with an opaque frame
    border = 12
    if x < border or y < border or x >= 256 - border or y >= 256 - border:
        return (0.15, 0.15, 0.18, 1.0)
    streak = 0.08 * smoothstep(0.0, 1.0, math.sin((x + y) * 0.05) * 0.5 + 0.5)
    return (1.0, 1.0, 1.0, 0.35 + streak)


def marble(x, y):
    n = fbm(x / 32.0, y / 32.0, 11, 8, 5)
    vein = abs(math.sin((x / 256.0) * 6 * math.pi + n * 10.0))
    vein = math.pow(vein, 0.3)
    return (*mix((0.3, 0.3, 0.34), (0.95, 0.94, 0.92), vein), 1.0)


def bricks(x, y):
    row = y // 32
    offset = 32 if row % 2 else 0
    mortar = (y % 32) < 3 or ((x + offset) % 64) < 3
    if mortar:
        return (0.8, 0.78, 0.72, 1.0)
    n = fbm(x / 16.0, y / 16.0, 5 + row, 16, 3)
    return (*mix((0.55, 0.18, 0.12), (0.75, 0.32, 0.2), n), 1.0)


# ------------------------------------------------------------ Models ------------------------------------------------------------

def write_obj(path, positions, normals, uvs, faces, comment):
    """faces: list of triangles, each a list of 3 (position, uv, normal) index tuples (0-based)."""
    with open(path, "w") as f:
        f.write(f"# {comment}\n# Generated by tools/generate_assets.py\n")
        for p in positions:
            f.write("v %.6f %.6f %.6f\n" % p)
        for t in uvs:
            f.write("vt %.6f %.6f\n" % t)
        for n in normals:
            f.write("vn %.6f %.6f %.6f\n" % n)
        for tri in faces:
            f.write("f " + " ".join(f"{p + 1}/{t + 1}/{n + 1}" for p, t, n in tri) + "\n")
    print("wrote", os.path.relpath(path, ROOT))


def cube_obj():
    # A 1x1x1 cube centered at the origin; every face has its own UVs (0..1) and normal. Triangles are counter-clockwise from outside.
    positions, normals, uvs, faces = [], [], [(0, 0), (1, 0), (1, 1), (0, 1)], []
    sides = [  # (normal, right, up)
        ((0, 0, 1), (1, 0, 0), (0, 1, 0)), ((0, 0, -1), (-1, 0, 0), (0, 1, 0)),
        ((1, 0, 0), (0, 0, -1), (0, 1, 0)), ((-1, 0, 0), (0, 0, 1), (0, 1, 0)),
        ((0, 1, 0), (1, 0, 0), (0, 0, -1)), ((0, -1, 0), (1, 0, 0), (0, 0, 1)),
    ]
    for n, r, u in sides:
        base = len(positions)
        for su, sv in ((-1, -1), (1, -1), (1, 1), (-1, 1)):
            positions.append(tuple(0.5 * (n[i] + su * r[i] + sv * u[i]) for i in range(3)))
        ni = len(normals)
        normals.append(n)
        faces.append([(base, 0, ni), (base + 1, 1, ni), (base + 2, 2, ni)])
        faces.append([(base + 2, 2, ni), (base + 3, 3, ni), (base, 0, ni)])
    return positions, normals, uvs, faces


def sphere_obj(rings=24, segments=48):
    # A UV sphere of radius 1; u follows the longitude and v the latitude (v = 0 at the bottom pole).
    positions, normals, uvs, faces = [], [], [], []
    for r in range(rings + 1):
        v = r / rings
        lat = (v - 0.5) * math.pi
        for s in range(segments + 1):
            u = s / segments
            lon = u * 2 * math.pi
            p = (math.cos(lat) * math.cos(lon), math.sin(lat), -math.cos(lat) * math.sin(lon))
            positions.append(p)
            normals.append(p)
            uvs.append((u, v))
    for r in range(rings):
        for s in range(segments):
            a = r * (segments + 1) + s
            b, c, d = a + 1, a + segments + 1, a + segments + 2
            faces.append([(a, a, a), (b, b, b), (d, d, d)])
            faces.append([(d, d, d), (c, c, c), (a, a, a)])
    return positions, normals, uvs, faces


def torus_obj(major=48, minor=24, R=0.7, r=0.3):
    positions, normals, uvs, faces = [], [], [], []
    for i in range(major + 1):
        u = i / major
        theta = u * 2 * math.pi
        for j in range(minor + 1):
            v = j / minor
            phi = v * 2 * math.pi
            n = (math.cos(phi) * math.cos(theta), math.sin(phi), -math.cos(phi) * math.sin(theta))
            center = (R * math.cos(theta), 0.0, -R * math.sin(theta))
            positions.append(tuple(center[k] + r * n[k] for k in range(3)))
            normals.append(n)
            uvs.append((u * 4, v))
    for i in range(major):
        for j in range(minor):
            a = i * (minor + 1) + j
            b, c, d = a + minor + 1, a + 1, a + minor + 2
            faces.append([(a, a, a), (b, b, b), (d, d, d)])
            faces.append([(d, d, d), (c, c, c), (a, a, a)])
    return positions, normals, uvs, faces


def plane_obj():
    # A 1x1 plane on the XZ plane facing +Y. The UVs go from 0 to 1, the sampler's wrap mode handles larger scales.
    positions = [(-0.5, 0, 0.5), (0.5, 0, 0.5), (0.5, 0, -0.5), (-0.5, 0, -0.5)]
    uvs = [(0, 0), (1, 0), (1, 1), (0, 1)]
    normals = [(0, 1, 0)]
    faces = [[(0, 0, 0), (1, 1, 0), (2, 2, 0)], [(2, 2, 0), (3, 3, 0), (0, 0, 0)]]
    return positions, normals, uvs, faces


def main():
    os.makedirs(TEXTURES, exist_ok=True)
    os.makedirs(MODELS, exist_ok=True)

    write_png(os.path.join(TEXTURES, "checkers.png"), 256, 256, checkers)
    write_png(os.path.join(TEXTURES, "ground.png"), 512, 512, ground)
    write_png(os.path.join(TEXTURES, "sky.png"), SKY_W, SKY_H, sky)
    write_png(os.path.join(TEXTURES, "glass.png"), 256, 256, glass)
    write_png(os.path.join(TEXTURES, "marble.png"), 256, 256, marble)
    write_png(os.path.join(TEXTURES, "bricks.png"), 256, 256, bricks)

    write_obj(os.path.join(MODELS, "cube.obj"), *cube_obj(), "Unit cube centered at the origin")
    write_obj(os.path.join(MODELS, "sphere.obj"), *sphere_obj(), "UV sphere of radius 1")
    write_obj(os.path.join(MODELS, "torus.obj"), *torus_obj(), "Torus around the Y axis")
    write_obj(os.path.join(MODELS, "plane.obj"), *plane_obj(), "1x1 plane on the XZ plane facing +Y")
    return 0


if __name__ == "__main__":
    sys.exit(main())
