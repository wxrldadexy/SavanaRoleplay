"""Build the original Savana handset using only the standard library.

Usage: python scripts/build_phone.py server/models
The mesh is centred in metres, with Z up and the display facing +Y.
RenderWare 3.6.0.3 PC stream layouts: https://gtamods.com/wiki/RenderWare_binary_stream_file
"""
from math import cos, sin, pi, sqrt
from pathlib import Path
from struct import pack, unpack_from
import sys

RW = 0x1803FFFF
TEX = b"sv_handset"
SIZE = 128  # texture atlas: 64x128 display, 64x128 rear
HALF_W, HALF_H, HALF_D = 0.0385, 0.0785, 0.00475


def chunk(kind, *parts):
    data = b"".join(parts)
    return pack("<III", kind, len(data), RW) + data


def block(fmt, *values):
    return chunk(1, pack("<" + fmt, *values))


def paint(x, y):
    """A dark shell, dual rear cameras, and a copper sunrise display."""
    if x >= 64:
        x -= 64
        if (x-16)**2 + (y-16)**2 < 2.3**2 or (x-16)**2 + (y-30)**2 < 2.3**2:
            return 56, 106, 166
        r = (x-16)**2 + min((y-16)**2, (y-30)**2)
        if r < 20:
            return 6, 12, 23
        if r < 32:
            return 88, 96, 111
        if r < 45 or (9 < x < 23 and 16 < y < 30):
            return 10, 15, 26
        if (x-27)**2 + (y-16)**2 < 6:
            return 248, 226, 179
        if abs(abs(x-32) + abs(y-68) - 6) < 1.2:
            return 212, 168, 99
        return 26+y//13, 31+y//13, 40+y//13

    # Rounded screen inset and earpiece.
    if max(0, abs(x-32)-23)**2 + max(0, abs(y-64)-55)**2 > 36:
        return 9, 12, 18
    if max(0, abs(x-32)-6)**2 + (y-9)**2 < 4:
        return 5, 9, 17
    if 119 <= y < 120.5 and abs(x-32) < 9:
        return 234, 237, 245
    for i, colour in enumerate(((244, 166, 62), (61, 204, 178), (98, 162, 248), (198, 190, 225))):
        if (x-14-12*i)**2 + (y-105)**2 <= 17:
            return colour
    if y > 85 - .6*x + 9*sin(x/13):
        return 17, 33, 62
    if y > 65 + .35*x + 7*sin(x/11):
        return 55, 102, 136
    if (x-35)**2 + (y-55)**2 < 17**2:
        return 255, 213, 131
    return 28 + int(y*2.5), 47 + int(y*.85), 96 + int(y*.4)


def dictionary():
    # D3D9 A8R8G8B8 uses little-endian BGRA. All texels are opaque.
    pixels = bytearray()
    for y in range(SIZE):
        for x in range(SIZE):
            r, g, b = paint(x+.5, y+.5)
            pixels.extend((int(b), int(g), int(r), 255))
    # One uncompressed level, bilinear sampling and clamped UVs.
    header = pack("<II32s32sIIHH4B", 9, 0x3302, TEX, b"", 0x0500, 21,
                  SIZE, SIZE, 32, 1, 4, 1)
    native = chunk(0x15, chunk(1, header, pack("<I", len(pixels)), pixels), chunk(3))
    return chunk(0x16, block("HH", 1, 2), native, chunk(3))


def mesh():
    verts, normals, uvs, faces = [], [], [], []

    def vertex(pos, normal, uv):
        verts.append(pos)
        normals.append(normal)
        uvs.append(uv)
        return len(verts)-1

    def ring(y, bevel):
        points = []
        for corner, (sx, sz) in enumerate(((1, 1), (-1, 1), (-1, -1), (1, -1))):
            for step in range(5):
                a = (corner + step/4) * pi/2
                x = sx*(HALF_W-.010) + (.010-bevel)*cos(a)
                z = sz*(HALF_H-.010) + (.010-bevel)*sin(a)
                points.append(((x, y, z), (cos(a), 0, sin(a))))
        return points

    bevel = .0014
    for side in (-1, 1):
        def atlas(x, z):
            # Reverse the two faces locally so both hand poses turn the screen
            # towards the palm without changing the top edge or mirroring text.
            u = .25 if side == 1 else .75
            return u - side*x*.246/(HALF_W-bevel), .5-z*.496/(HALF_H-bevel)
        normal = (0, side, 0)
        center = vertex((0, side*HALF_D, 0), normal, atlas(0, 0))
        rim = [vertex(p, normal, atlas(p[0], p[2])) for p, _ in ring(side*HALF_D, bevel)]
        for i, idx in enumerate(rim):
            faces.append((center, idx, rim[(i-side) % len(rim)]))

    # Surface normals on the rounded rails follow the corner arcs.
    previous = []
    for y, inset, shade in ((-HALF_D, bevel, 4), (-HALF_D+bevel, 0, 10),
                            (HALF_D-bevel, 0, 10), (HALF_D, bevel, 4)):
        rail = [vertex(p, n, ((64+32+shade)/SIZE, 0.25))
                for p, n in ring(y, inset)]
        if previous:
            for i in range(len(rail)):
                j = (i+1) % len(rail)
                faces.extend(((previous[i], rail[i], rail[j]),
                              (previous[i], rail[j], previous[j])))
        previous = rail
    return verts, normals, uvs, faces


# The live preview used coordinates (DFF X, DFF Z, DFF Y).
# Its rotation order is Rz * Rx * Ry. Bake the approved offsets into each
# pose mesh so the existing bone attachment cannot reorder these rotations.
POSE_READ = (-11, 11, 0)
POSE_CALL = (3, 2, 10)


def preview_rotation(v, angles):
    x, y, z = v[0], v[2], v[1]
    a, b, c = (angle*pi/180 for angle in angles)
    # Convert DFF -> preview, rotate, then convert preview -> DFF.
    x, z = cos(b)*x + sin(b)*z, -sin(b)*x + cos(b)*z
    y, z = cos(a)*y - sin(a)*z, sin(a)*y + cos(a)*z
    x, y = cos(c)*x - sin(c)*y, sin(c)*x + cos(c)*y
    return x, z, y


def clump(angles, name):
    vertices, normals, uvs, faces = mesh()
    vertices = [preview_rotation(v, angles) for v in vertices]
    normals = [preview_rotation(v, angles) for v in normals]
    count = len(vertices)
    radius = sqrt(HALF_W**2 + HALF_H**2 + HALF_D**2)
    # One UV set, positions, colour, normals, lighting and material modulation.
    geometry = chunk(1, pack("<4I", 0x1007E, len(faces), count, 1),
                     bytes((152, 152, 152, 255))*count,
                     b"".join(pack("<2f", *uv) for uv in uvs),
                     b"".join(pack("<4H", b, a, 0, c) for a, b, c in faces),
                     pack("<4fII", 0, 0, 0, radius, 1, 1),
                     b"".join(pack("<3f", *v) for v in vertices+normals))
    texture = chunk(6, block("I", 0x3302), chunk(2, TEX.ljust(12, b"\0")),
                    chunk(2, bytes(4)), chunk(3))
    mat = chunk(7, block("4I3f", 0, 0xFFFFFFFF, 1, 1, .5, 0., .5), texture, chunk(3))
    materials = chunk(8, block("Ii", 1, -1), mat)
    indices = 3*len(faces)
    bins = chunk(0x50E, pack("<5I", 0, 1, indices, indices, 0),
                 b"".join(pack("<3I", *f) for f in faces))
    geometries = chunk(0x1A, block("I", 1), chunk(15, geometry, materials, chunk(3, bins)))
    transform = block("I12fiI", 1, 1, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0, -1, 0)
    frames = chunk(14, transform, chunk(3, chunk(0x0253F2FE, name.encode("ascii"))))
    atomic = chunk(20, block("4I", 0, 0, 5, 0), chunk(3))
    return chunk(16, block("3I", 1, 0, 0), frames, geometries, atomic, chunk(3))


def check_stream(data, root):
    """Validate chunk boundaries, including the clump, mesh and texture plugins."""
    containers = {3, 6, 7, 8, 14, 15, 16, 20, 21, 22, 26}

    def walk(start, end):
        while start < end:
            kind, length, version = unpack_from("<III", data, start)
            start += 12
            if version != RW or start+length > end:
                raise ValueError("Invalid RenderWare chunk")
            if kind in containers:
                walk(start, start+length)
            start += length

    if unpack_from("<II", data) != (root, len(data)-12) or TEX not in data:
        raise ValueError("Bad root or texture name")
    walk(0, len(data))


def build(folder):
    dff, call, txd = clump(POSE_READ, "mobilephone4"), clump(POSE_CALL, "mobilephone4_call"), dictionary()
    check_stream(dff, 16)
    check_stream(call, 16)
    check_stream(txd, 22)
    folder.mkdir(parents=True, exist_ok=True)
    (folder / "mobilephone4.dff").write_bytes(dff)
    (folder / "mobilephone4_call.dff").write_bytes(call)
    (folder / "mobilephone4.txd").write_bytes(txd)
    print(f"Savana handset: {len(dff)} bytes reading DFF, {len(call)} bytes call DFF, {len(txd)} bytes shared TXD")


if __name__ == "__main__":
    if len(sys.argv) != 2:
        raise SystemExit("Usage: python scripts/build_phone.py outputDir")
    build(Path(sys.argv[1]))
