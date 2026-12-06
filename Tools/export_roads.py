"""Export road meshes, editable settings, and UI icons with Blender 5.2."""

import json
import math
import random
import struct
import zlib
from pathlib import Path

import bpy


ROOT = Path(__file__).resolve().parents[1]
DEST = ROOT / "Art"
WIDTH = 32.0
HALF_WIDTH = WIDTH / 2
THICKNESS = 0.35
CURVE_RADIUS = 48.0
FOUNDATION = 8.0
ASPHALT, SHOULDER, PAINT = range(3)

PARTS = (
    ("Dritto16", "Rettilineo da 16 m", 16, 0, 0, "", 8),
    ("Dritto32", "Rettilineo da 32 m", 32, 0, 0, "", 16),
    ("Curva45S", "Curva a sinistra da 45°", 0, -45, 0, "", 20),
    ("Curva45D", "Curva a destra da 45°", 0, 45, 0, "", 20),
    ("Curva90S", "Curva a sinistra da 90°", 0, -90, 0, "", 36),
    ("Curva90D", "Curva a destra da 90°", 0, 90, 0, "", 36),
    ("RampaSu", "Rampa in salita da 4 m", 32, 0, 4, "", 20),
    ("RampaGiu", "Rampa in discesa da 4 m", 32, 0, -4, "", 20),
    ("IncrocioT", "Incrocio a T", 0, 0, 0, "T", 25),
    ("IncrocioX", "Incrocio a quattro vie", 0, 0, 0, "X", 30),
    ("Flessibile", "Strada flessibile", 16, 0, 0, "", 8),
)

COLORS = ((0.046, 0.052, 0.056, 1), (0.25, 0.26, 0.25, 1), (0.68, 0.66, 0.59, 1))


def cm(values):
    return [round(100 * value, 5) for value in values]


def port(position, yaw):
    return {"location": cm(position), "yaw": yaw}


def box(center, half_size, yaw=0):
    return {"center": cm(center), "half_size": cm(half_size), "yaw": yaw}


class Deck:
    def __init__(self, thickness=THICKNESS):
        self.thickness = thickness
        self.vertices = []
        self.faces = []
        self.slots = []
        self.hulls = []

    def face(self, points, slot):
        start = len(self.vertices)
        self.vertices.extend(points)
        self.faces.append(tuple(range(start, len(self.vertices))))
        self.slots.append(slot)

    def prism(self, face):
        self.hulls.append(
            list(face) + [(x, y, z - self.thickness) for x, y, z in face]
        )

    def close_slab(self, outline):
        bottom = [(x, y, z - self.thickness) for x, y, z in outline]
        for index, point in enumerate(outline):
            previous = index - 1
            self.face([outline[previous], bottom[previous], bottom[index], point], ASPHALT)


def make_run(length, turn, rise, dense=False, thickness=THICKNESS):
    deck = Deck(thickness)
    angle = math.radians(turn)
    if angle:
        length = abs(angle) * CURVE_RADIUS

    def heading(distance):
        return angle * distance / length

    def frame(distance, lateral=0, dz=0):
        yaw = heading(distance)
        if angle:
            radius = math.copysign(CURVE_RADIUS, angle)
            x = radius * math.sin(yaw)
            y = radius * (1 - math.cos(yaw))
        else:
            x, y = distance, 0
        # A cubic ramp enters and exits horizontal and never exceeds 10.7°.
        t = distance / length
        z = rise * t * t * (3 - 2 * t)
        return x - lateral * math.sin(yaw), y + lateral * math.cos(yaw), z + dz

    def strip(first, last, low, high, dz=0):
        return [
            frame(first, low, dz), frame(last, low, dz),
            frame(last, high, dz), frame(first, high, dz),
        ]

    count = math.ceil(length / (1.0 if turn or rise or dense else 8.0))
    stops = [length * i / count for i in range(count + 1)]
    for first, last in zip(stops, stops[1:]):
        deck.face(strip(first, last, -16, -15), SHOULDER)
        deck.face(strip(first, last, -15, 15), ASPHALT)
        deck.face(strip(first, last, 15, 16), SHOULDER)
        span = strip(first, last, -16, 16)
        deck.prism(span)
        deck.face([(x, y, z - thickness) for x, y, z in reversed(span)], ASPHALT)
    deck.close_slab(
        [frame(distance, -16) for distance in stops] +
        [frame(distance, 16) for distance in reversed(stops)]
    )

    dashes = round(length / FOUNDATION)
    pitch = length / dashes
    for index in range(dashes):
        center = pitch * (index + 0.5)
        start, end = center - 1.65, center + 1.65
        # Split paint at precisely the surface's triangulation rows.
        cuts = [start] + [stop for stop in stops if start < stop < end] + [end]
        for first, last in zip(cuts, cuts[1:]):
            deck.face(strip(first, last, -0.15, 0.15, 0.009), PAINT)

    clearance = []
    clearance_count = math.ceil(length / 6.0)
    step = length / clearance_count
    width_at_inside = (CURVE_RADIUS - HALF_WIDTH) / CURVE_RADIUS if turn else 1.0
    for index in range(clearance_count):
        center = frame(step * (index + 0.5), 0, 0.18)
        clearance.append(box(center, (step * width_at_inside / 2 - 0.12, 15.85, 0.15),
                             math.degrees(heading(step * (index + 0.5)))))
    return deck, [port(frame(0), 180), port(frame(length), turn)], clearance


def make_junction(kind):
    deck = Deck()
    xs = [0, 8, 39, 40] + ([48] if kind == "X" else [])
    ys = [-24, -16, -15, 15, 16, 24]
    border = {}
    for x0, x1 in zip(xs, xs[1:]):
        for y0, y1 in zip(ys, ys[1:]):
            hub = 8 <= x0 and x1 <= 40
            main = -16 <= y0 and y1 <= 16
            if not (hub or main):
                continue
            points = [(x0, y0, 0), (x1, y0, 0), (x1, y1, 0), (x0, y1, 0)]
            outer_arm = y0 >= 16 or y1 <= -16
            shoulder = (
                (not hub and (y1 <= -15 or y0 >= 15))
                or (outer_arm and (x1 <= 9 or x0 >= 39))
                or (kind == "T" and x0 >= 39)
            )
            # The 1 m shoulder on the west side of each branch follows its exposed edge.
            if outer_arm and x0 == 8 and x1 == 39:
                deck.face([(8, y0, 0), (9, y0, 0), (9, y1, 0), (8, y1, 0)], SHOULDER)
                deck.face([(9, y0, 0), (39, y0, 0), (39, y1, 0), (9, y1, 0)], ASPHALT)
            else:
                deck.face(points, SHOULDER if shoulder else ASPHALT)
            deck.face([(x, y, -THICKNESS) for x, y, _ in reversed(points)], ASPHALT)
            deck.prism(points)
            for first, last in zip(points, points[1:] + points[:1]):
                if (last, first) in border:
                    del border[(last, first)]
                else:
                    border[(first, last)] = True
    for first, last in border:
        x1, y1, _ = first
        x2, y2, _ = last
        deck.face([first, (x1, y1, -THICKNESS), (x2, y2, -THICKNESS), last], ASPHALT)

    def dash(x0, x1, y0, y1):
        deck.face([(x0, y0, 0.009), (x1, y0, 0.009), (x1, y1, 0.009), (x0, y1, 0.009)], PAINT)

    dash(2.35, 5.65, -0.15, 0.15)
    dash(23.85, 24.15, 18.35, 21.65)
    dash(23.85, 24.15, -21.65, -18.35)
    ports = [port((0, 0, 0), 180), port((24, -24, 0), -90), port((24, 24, 0), 90)]
    clearance = [box((20, 0, 0.18), (19.9, 15.85, 0.15)),
                 box((24, -20, 0.18), (15.85, 3.9, 0.15)),
                 box((24, 20, 0.18), (15.85, 3.9, 0.15))]
    if kind == "X":
        dash(42.35, 45.65, -0.15, 0.15)
        ports.append(port((48, 0, 0), 0))
        clearance.append(box((44, 0, 0.18), (3.9, 15.85, 0.15)))
    return deck, ports, clearance


def raise_shoulders(deck):
    edges = {}
    for index, slot in enumerate(deck.slots.copy()):
        if slot != SHOULDER:
            continue
        old = [deck.vertices[i] for i in deck.faces[index]]
        top = [(x, y, z + 0.18) for x, y, z in old]
        for i, point in zip(deck.faces[index], top):
            deck.vertices[i] = point
        deck.hulls.append(top + old)
        for i, first in enumerate(old):
            j = (i + 1) % len(old)
            last = old[j]
            key = tuple(sorted((tuple(round(v, 6) for v in first), tuple(round(v, 6) for v in last))))
            if key in edges:
                del edges[key]
            else:
                edges[key] = [first, last, top[j], top[i]]
    for face in edges.values():
        deck.face(face, SHOULDER)


def add_markings(deck):
    def mark(points, x, y, z, direction=1):
        points = [(x + a * direction, y + b * direction, z) for a, b in points]
        deck.face(points, PAINT)

    def rectangle(x, y, dx, dy, z, direction=1):
        mark([(-dx, -dy), (dx, -dy), (dx, dy), (-dx, dy)], x, y, z, direction)

    for direction in (-1, 1):
        y = 7.5 * direction
        rectangle(5, y, 0.9, 0.16, 0.012, direction)
        mark([(0.65, -0.5), (1.45, 0), (0.65, 0.5)], 5, y, 0.012, direction)
        for x, dx, dy in [(9.7, 0.72, 0.40), (10.72, 0.27, 0.31), (11.02, 0.10, 0.25)]:
            rectangle(x, y, dx, dy, 0.012)
        for x in (9.3, 10.1, 10.9):
            rectangle(x, y - 0.44, 0.15, 0.095, 0.012)
            rectangle(x, y + 0.44, 0.15, 0.095, 0.012)
        y = 15.5 * direction
        mark([(-0.15, 0.06), (-0.08, 0.13), (0, 0.08), (0, -0.03), (-0.1, -0.07)], 7.9, y, 0.192, direction)
        mark([(0, 0.07), (0.24, 0.04), (0.43, 0.24), (0.51, 0.19), (0.34, -0.02),
              (0.49, -0.20), (0.40, -0.25), (0.17, -0.08), (0.07, -0.08), (0.27, -0.25),
              (0.19, -0.29), (-0.02, -0.13)], 8.0, y, 0.192, direction)


def png(path, width, height, rows, color_type):
    def chunk(name, data):
        return struct.pack(">I", len(data)) + name + data + struct.pack(">I", zlib.crc32(name + data))

    header = struct.pack(">2I5B", width, height, 8, color_type, 0, 0, 0)
    data = b"".join(b"\0" + bytes(row) for row in rows)
    path.write_bytes(b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", header) +
                     chunk(b"IDAT", zlib.compress(data, 9)) + chunk(b"IEND", b""))


def lerp(a, b, weight):
    return a + (b - a) * weight


def surface_textures():
    size = 256
    for name, base, spread, seed in (
        ("Asphalt", (59, 63, 66), 15, 32),
        ("Shoulder", (134, 137, 133), 8, 33),
    ):
        rng = random.Random(seed)
        coarse = [[rng.uniform(-1, 1) for _ in range(16)] for _ in range(16)]
        rows = []
        for y in range(size):
            row = []
            cell_y, dy = divmod(y, 16)
            for x in range(size):
                cell_x, dx = divmod(x, 16)
                a = lerp(coarse[cell_y][cell_x], coarse[cell_y][(cell_x + 1) % 16], dx / 16)
                b = lerp(coarse[(cell_y + 1) % 16][cell_x], coarse[(cell_y + 1) % 16][(cell_x + 1) % 16], dx / 16)
                variation = (lerp(a, b, dy / 16) * 0.5 + rng.uniform(-0.65, 0.65)) * spread
                row.extend(round(value + variation) for value in base)
            rows.append(row)
        png(DEST / f"T_Strada32_{name}.png", size, size, rows, 2)


def variant_textures():
    size = 1024
    for name, base, grain, mottling, seed in (
        ("Fine", (45, 48, 51), 8, 4, 321),
        ("Granulare", (56, 58, 59), 18, 8, 322),
        ("Chiaro", (89, 90, 86), 11, 6, 323),
    ):
        rng = random.Random(seed)
        grid = [[rng.uniform(-1, 1) for _ in range(32)] for _ in range(32)]
        rows = []
        for y in range(size):
            iy, dy = divmod(y, 32)
            row = bytearray()
            for x in range(size):
                ix, dx = divmod(x, 32)
                a = lerp(grid[iy][ix], grid[iy][(ix + 1) % 32], dx / 32)
                b = lerp(grid[(iy + 1) % 32][ix], grid[(iy + 1) % 32][(ix + 1) % 32], dx / 32)
                variation = lerp(a, b, dy / 32) * mottling + rng.gauss(0, grain / 3)
                row.extend(max(0, min(255, round(value + variation))) for value in base)
            rows.append(row)
        png(DEST / f"T_Strada32_{name}.png", size, size, rows, 2)


def category_icon():
    size = 128
    rows = []
    for y in range(size):
        row = bytearray()
        for x in range(size):
            covered = 0
            for dx in (0.25, 0.75):
                for dy in (0.25, 0.75):
                    u, v = abs(x + dx - 64), y + dy
                    edge = 20 + (v - 18) * 0.32
                    dash = u < 2.8 and any(a <= v <= b for a, b in ((22, 33), (44, 61), (77, 104)))
                    covered += 18 <= v <= 110 and (abs(u - edge) <= 3.5 or dash)
            row.extend((255, 255, 255, round(255 * covered / 4)))
        rows.append(row)
    png(DEST / "I_Strada32_Categoria.png", size, size, rows, 6)


def icon(deck, name):
    size = 128
    min_x, max_x = min(v[0] for v in deck.vertices), max(v[0] for v in deck.vertices)
    min_y, max_y = min(v[1] for v in deck.vertices), max(v[1] for v in deck.vertices)
    scale = 106 / max(max_x - min_x, max_y - min_y)
    colors = ((67, 74, 81, 255), (161, 168, 170, 255), (239, 230, 206, 255))
    rows = [bytearray(size * 4) for _ in range(size)]
    for points, slot in zip(deck.faces, deck.slots):
        coords = [(deck.vertices[i][0], deck.vertices[i][1]) for i in points]
        signed = sum(ax * by - bx * ay for (ax, ay), (bx, by) in zip(coords, coords[1:] + coords[:1]))
        if signed <= 1e-8:
            continue
        pixels = [(64 + (y - (max_y + min_y) / 2) * scale,
                   64 - (x - (max_x + min_x) / 2) * scale) for x, y in coords]
        for y in range(max(0, math.floor(min(v[1] for v in pixels))), min(size, math.ceil(max(v[1] for v in pixels)))):
            for x in range(max(0, math.floor(min(v[0] for v in pixels))), min(size, math.ceil(max(v[0] for v in pixels)))):
                crosses = [(bx - ax) * (y + 0.5 - ay) - (by - ay) * (x + 0.5 - ax)
                           for (ax, ay), (bx, by) in zip(pixels, pixels[1:] + pixels[:1])]
                if all(value >= -1e-7 for value in crosses):
                    rows[y][4 * x:4 * x + 4] = bytes(colors[slot])
    png(DEST / f"I_Strada32_{name}.png", size, size, rows, 6)


def create_mesh(name, vertices, faces):
    mesh = bpy.data.meshes.new(name)
    # Unreal's local Y points right. Blender's local Y points left.
    mesh.from_pydata([(x, -y, z) for x, y, z in vertices], [], [tuple(reversed(f)) for f in faces])
    if mesh.validate():
        raise ValueError(f"{name}: invalid mesh topology")
    obj = bpy.data.objects.new(name, mesh)
    bpy.context.collection.objects.link(obj)
    obj.select_set(True)
    return obj


def export(name, deck):
    bpy.ops.object.select_all(action="DESELECT")
    mesh_name = f"SM_Strada32_{name}"
    road = create_mesh(mesh_name, deck.vertices, deck.faces)
    bpy.context.view_layer.objects.active = road
    for material_name, color in zip(("Asphalt", "Shoulder", "Paint"), COLORS):
        material = bpy.data.materials.get(material_name) or bpy.data.materials.new(material_name)
        material.diffuse_color = color
        road.data.materials.append(material)
    uv = road.data.uv_layers.new(name="UVMap")
    for polygon, slot in zip(road.data.polygons, deck.slots):
        polygon.material_index = slot
        for loop_index in polygon.loop_indices:
            x, y, _ = road.data.vertices[road.data.loops[loop_index].vertex_index].co
            uv.uv[loop_index].vector = (x / 2, y / 2)
    for i, hull in enumerate(deck.hulls):
        create_mesh(f"UCX_{mesh_name}_{i:03d}", hull,
                    [(0, 1, 2, 3), (7, 6, 5, 4),
                     (0, 4, 5, 1), (1, 5, 6, 2), (2, 6, 7, 3), (3, 7, 4, 0)])
    bpy.ops.export_scene.fbx(
        filepath=str(DEST / f"{mesh_name}.fbx"), use_selection=True,
        object_types={"MESH"}, axis_forward="-Y", axis_up="Z",
        apply_unit_scale=True, mesh_smooth_type="FACE", add_leaf_bones=False,
        use_triangles=True, bake_anim=False,
    )
    for obj in list(bpy.context.selected_objects):
        bpy.data.objects.remove(obj, do_unlink=True)


def main():
    DEST.mkdir(exist_ok=True)
    category_icon()
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.context.scene.unit_settings.system = "METRIC"
    bpy.context.scene.unit_settings.scale_length = 1.0
    surface_textures()
    variant_textures()
    assets = []
    for name, label, length, turn, rise, junction, cost in PARTS:
        deck, ports, clearance = (
            make_junction(junction) if junction else make_run(length, turn, rise, dense=name == "Flessibile")
        )
        extents = list(zip(*deck.vertices))
        assert all(len(hull) == 8 for hull in deck.hulls)
        assert len(ports) == (2 if not junction else 3 if junction == "T" else 4)
        assert min(extents[0]) > -1e-8 and max(extents[0]) > 0
        if not turn and not junction:
            assert math.isclose(max(extents[1]) - min(extents[1]), WIDTH)
        export(name, deck)
        icon(deck, name)
        assets.append({
            "id": name, "label": label, "cost": cost, "ports": ports, "clearance": clearance,
            "collision_hulls": len(deck.hulls),
            "bounds": [cm([min(axis) for axis in extents]), cm([max(axis) for axis in extents])],
        })
    (DEST / "Roads.json").write_text(json.dumps(assets, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")

    variants = []
    for name, label, length, turn, rise, junction, cost in PARTS[:-1]:
        deck, ports, clearance = make_junction(junction) if junction else make_run(length, turn, rise)
        variants.append((f"{name}Rialzato", f"{label} con marciapiedi", cost, deck, ports, clearance))
    for marked in (False, True):
        for thickness in (1, 2, 4):
            name = f"Flessibile{'Segni' if marked else 'Rialzata'}{thickness}"
            deck, ports, clearance = make_run(16.0, 0, 0, dense=True, thickness=thickness)
            variants.append((name, "", 0, deck, ports, clearance))
    extra_assets = []
    for name, label, cost, deck, ports, clearance in variants:
        raise_shoulders(deck)
        if name.startswith("FlessibileSegni"):
            add_markings(deck)
        extents = list(zip(*deck.vertices))
        export(name, deck)
        icon(deck, name)
        extra_assets.append({
            "id": name, "label": label, "cost": cost, "ports": ports, "clearance": clearance,
            "collision_hulls": len(deck.hulls),
            "bounds": [cm([min(axis) for axis in extents]), cm([max(axis) for axis in extents])],
        })
    (DEST / "Varianti.json").write_text(json.dumps(extra_assets, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")


if __name__ == "__main__":
    main()
