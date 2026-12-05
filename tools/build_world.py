#!/usr/bin/env python3
"""Build the gameplay world (32x32 cells of 16x16 px) from the Overworld sheet.

Usage: python tools/build_world.py

Terrain is generated from shapes below, rendered to a 512x512 image with art cut
from assets/tileset/NEW Overworld (Default)(v2).png (same sheet as the intro), then
sliced into 8x8 tiles, quantised to <= 6 CGB palettes and deduplicated.

Outputs (committed):
  res/maps/world_data.inc   tiles, palettes, quads, map, flags, water frames (included by gameplay.c)
  res/maps/world_map.h      counts and points of interest in pixels
  assets/world/world_preview.png   full-map render for visual checks
"""
import math
import re
import sys
from pathlib import Path

from PIL import Image

ROOT = Path(__file__).resolve().parent.parent
SHEET = ROOT / "assets" / "tileset" / "NEW Overworld (Default)(v2).png"

W = H = 32            # map size in cells
CELL = 16
BG_FIRST_PALETTE = 2  # BG slots 0-1 belong to text and menu highlight
MAX_PALETTES = 6
MAX_TILES = 82        # VRAM 168-249: 250-255 are the splash particle tiles (vram_layout.h)
WATER_TILES = 8       # slots 0-3 deep, 4-7 shallow (animated, never deduplicated)
WATER_FRAMES = 4

# Cell flags (emitted to world_map.h).
F_SOLID, F_SLOW = 1, 2

# --- terrain generation -------------------------------------------------------


def ell(cx, cy, rx, ry):
    return lambda x, y: ((x - cx) / rx) ** 2 + ((y - cy) / ry) ** 2 <= 1.0


LAND = [ell(14, 17, 10, 8), ell(21, 8.5, 4, 3.3), ell(7, 23, 4, 3.2),
        ell(16, 26, 2.6, 3), ell(6, 11, 3.2, 2.8), ell(27.6, 5, 2.5, 2.3)]
POND = [ell(10.5, 18, 3.2, 2.2)]
REEF = [ell(4, 28, 3, 2), ell(28, 26, 2.5, 2)]
# E-W deck over the channel between the north-east lobe and the islet
BRIDGE = [(24, 6), (25, 6)]
CHANNEL = BRIDGE + [(24, 5), (25, 5), (24, 7), (25, 7)]


def build_terrain():
    land = [[any(f(x, y) for f in LAND) and not any(f(x, y) for f in POND)
             for x in range(W)] for y in range(H)]
    # Cut a channel between the main island and the islet, crossed by the bridge.
    for cx, cy in CHANNEL:
        land[cy][cx] = False

    def n8(x, y):
        for dy in (-1, 0, 1):
            for dx in (-1, 0, 1):
                if dx or dy:
                    yield x + dx, y + dy

    def is_land(x, y):
        return 0 <= x < W and 0 <= y < H and land[y][x]

    grass = [[land[y][x] and all(is_land(a, b) for a, b in n8(x, y)) for x in range(W)] for y in range(H)]
    changed = True
    while changed:  # drop grass that is one cell thin (no tile exists for it)
        changed = False
        for y in range(H):
            for x in range(W):
                if not grass[y][x]:
                    continue
                g = lambda a, b: 0 <= a < W and 0 <= b < H and grass[b][a]
                if (not g(x, y - 1) and not g(x, y + 1)) or (not g(x - 1, y) and not g(x + 1, y)):
                    grass[y][x] = False
                    changed = True

    dist = [[99] * W for _ in range(H)]
    for y in range(H):
        for x in range(W):
            if land[y][x]:
                dist[y][x] = 0
    for _ in range(3):  # shallow water: up to 2 cells off the shore
        nxt = [row[:] for row in dist]
        for y in range(H):
            for x in range(W):
                for a, b in n8(x, y):
                    if 0 <= a < W and 0 <= b < H:
                        nxt[y][x] = min(nxt[y][x], dist[b][a] + 1)
        dist = nxt

    t = [["~"] * W for _ in range(H)]
    for y in range(H):
        for x in range(W):
            if land[y][x]:
                t[y][x] = "g" if grass[y][x] else "."
            elif dist[y][x] <= 2 or any(f(x, y) for f in REEF):
                t[y][x] = ","
    for i in range(W):
        for y, x in ((0, i), (H - 1, i), (i, 0), (i, W - 1)):
            t[y][x] = "~"
    for x, y in BRIDGE:
        t[y][x] = "h"
    return t


# Objects: (kind, cell_x, cell_y). Big trees cover 2x2 cells, rocks and flowers 1x1.
OBJECTS = [
    ("treeA", 12, 12), ("treeA", 15, 11), ("treeA", 17, 14), ("treeA", 9, 13),
    ("treeA", 20, 16), ("treeA", 17, 21),
    ("rock", 5, 20), ("rock", 18, 24), ("rock", 16, 27), ("rock", 26, 4),
    ("flowerR", 14, 14), ("flowerG", 18, 12), ("flowerR", 17, 18), ("flowerG", 11, 22),
]
# Points of interest in cells (px = cell * 16).
POI = {"spawn": (15, 23), "treasure": (28, 5), "hazard": (19, 19), "npc": (13, 20), "cat": (9, 25)}

DECOR = {  # kind -> (sheet x, y, w, h, solid, sand bg is transparent)
    "treeA": (240, 256, 32, 32, True, True),
    "rock": (0, 208, 16, 16, True, False),
    "flowerG": (0, 176, 16, 16, False, False), "flowerR": (16, 176, 16, 16, False, False),
}

def validate(terrain, flags):
    """Objects sit on the ground their palette expects; every POI is reachable on foot."""
    for kind, cx, cy in OBJECTS:
        _, _, w, h, _, _ = DECOR[kind]
        want = "." if kind == "rock" else "g"
        for yy in range(cy, cy + h // CELL):
            for xx in range(cx, cx + w // CELL):
                if terrain[yy][xx] != want:
                    sys.exit(f"{kind} at ({cx},{cy}) needs '{want}' ground, found '{terrain[yy][xx]}' at ({xx},{yy})")
    seen = {POI["spawn"]}
    todo = [POI["spawn"]]
    while todo:
        x, y = todo.pop()
        for a, b in ((x + 1, y), (x - 1, y), (x, y + 1), (x, y - 1)):
            if 0 <= a < W and 0 <= b < H and (a, b) not in seen and not flags[b][a] & F_SOLID:
                seen.add((a, b))
                todo.append((a, b))
    for name, cell in POI.items():
        if cell not in seen:
            sys.exit(f"POI {name} at {cell} is not reachable from spawn")


# --- art ----------------------------------------------------------------------

sheet = Image.open(SHEET).convert("RGBA")


def crop(x, y, w=CELL, h=CELL):
    return sheet.crop((x, y, x + w, y + h))


def px(im, x, y):
    return im.getpixel((x, y))[:3]


SAND = px(crop(112, 80), 0, 0)               # blob background
GRASS = px(crop(128, 96), 8, 8)
GRASS_EDGE = px(crop(128, 80), 3, 2)         # dark green blob outline
TEAL = px(crop(560, 64), 0, 0)
FOAM = (232, 240, 236)
DEEP = px(crop(560, 80), 0, 0)
BLACK = (0, 0, 0)
TREE1, TREE2 = (115, 160, 96), (57, 88, 55)
BROWN, BROWN2 = (176, 135, 108), (120, 80, 80)
GREY1, GREY2 = (160, 165, 176), (95, 102, 111)
RED = (166, 71, 93)
WATER_DASH = (200, 208, 208)
# Fixed palettes (CGB BG slots 2-7), each ordered light to dark so DMG greys stay sensible.
PALETTES = [
    [SAND, GRASS, GRASS_EDGE, BLACK],     # ground and grass edges
    [FOAM, SAND, TEAL, DEEP],             # sea: water, coast foam
    [GRASS, TREE1, TREE2, BLACK],         # canopy, clover
    [GRASS, BROWN, BROWN2, BLACK],        # trunks, bridge deck
    [SAND, GREY1, GREY2, BLACK],          # rocks (on sand only)
    [GRASS, RED, TREE1, BLACK],           # red flowers
]
BLOB = {"TL": (112, 80), "T": (128, 80), "TR": (144, 80), "L": (112, 96), "C": (128, 96),
        "R": (144, 96), "BL": (112, 112), "B": (128, 112), "BR": (144, 112)}
# Water variants: 4 frames each (sheet row y, cols x = 560, 576, 592, 608).
DEEP_Y, SHALLOW_Y = 16 + 4 * 16, 16 + 3 * 16


def water_frame(y, f):
    im = crop(560 + 16 * f, y).convert("RGB")
    px_ = im.load()
    for j in range(CELL):
        for i in range(CELL):
            if px_[i, j] == WATER_DASH:
                px_[i, j] = FOAM
    return im


def blob(name):
    return crop(*BLOB[name]).convert("RGB")


def plank(vertical):
    """Wooden deck cell from the sheet's bridge planks; rails drawn as 1 px outlines."""
    im = crop(696, 290).convert("RGB")
    if vertical:
        im = im.transpose(Image.TRANSPOSE)
    out = im.copy()
    for i in range(CELL):
        for j in (0, CELL - 1):
            xy = (j, i) if vertical else (i, j)
            out.putpixel(xy, (0, 0, 0))
    return out


def key_out_border(art):
    """Make the sand-coloured background connected to the crop border transparent."""
    art = art.copy()
    p_ = art.load()
    w, h = art.size
    todo = [(x, y) for x in range(w) for y in (0, h - 1)] + [(x, y) for y in range(h) for x in (0, w - 1)]
    while todo:
        x, y = todo.pop()
        if 0 <= x < w and 0 <= y < h and p_[x, y][3] and p_[x, y][:3] == SAND:
            p_[x, y] = (0, 0, 0, 0)
            todo += [(x + 1, y), (x - 1, y), (x, y + 1), (x, y - 1)]
    return art


def with_alpha_over(base, art):
    out = base.convert("RGBA")
    out.alpha_composite(art.convert("RGBA"))
    return out.convert("RGB")


def flood_hash(x, y):
    return (x * 7 + y * 13 + (x * y) % 5) % 11


def compose():
    """Return (terrain, rgb 512x512 image, per-cell flags, water cell kinds)."""
    t = build_terrain()
    img = Image.new("RGB", (W * CELL, H * CELL), SAND)
    flags = [[0] * W for _ in range(H)]
    water = {}  # (x, y) -> 'deep' | 'shallow'
    tuft8 = [crop(128, 48, 8, 8).convert("RGB"), crop(136, 56, 8, 8).convert("RGB")]

    def at(x, y):
        return t[y][x] if 0 <= x < W and 0 <= y < H else "~"

    def sand_like(c):
        return c in ".h"

    for y in range(H):
        for x in range(W):
            c = t[y][x]
            ox, oy = x * CELL, y * CELL
            if c in "~,":
                kind = "deep" if c == "~" else "shallow"
                water[(x, y)] = kind
                img.paste(water_frame(DEEP_Y if c == "~" else SHALLOW_Y, 0), (ox, oy))
                flags[y][x] = F_SOLID if c == "~" else F_SLOW
            elif c == "g":
                n, e, s, w = (not at(x, y - 1) == "g", not at(x + 1, y) == "g",
                              not at(x, y + 1) == "g", not at(x - 1, y) == "g")
                name = {(1, 0, 0, 1): "TL", (1, 0, 0, 0): "T", (1, 1, 0, 0): "TR", (0, 0, 0, 1): "L",
                        (0, 0, 0, 0): "C", (0, 1, 0, 0): "R", (0, 0, 1, 1): "BL", (0, 0, 1, 0): "B",
                        (0, 1, 1, 0): "BR"}.get((int(n), int(e), int(s), int(w)), "C")
                cell = blob(name)
                if name == "C" and flood_hash(x, y) < 3:  # one 8x8 tuft keeps the tile count low
                    cell.paste(tuft8[flood_hash(x, y) & 1], (8 * (flood_hash(x, y) & 1), 8 * (flood_hash(x, y) >> 1 & 1)))
                if name == "C":  # concave corners: sand notch with outline
                    for dx, dy, cx, cy in ((1, -1, 15.5, -0.5), (-1, -1, -0.5, -0.5),
                                           (1, 1, 15.5, 15.5), (-1, 1, -0.5, 15.5)):
                        if at(x + dx, y + dy) != "g":
                            for j in range(CELL):
                                for i in range(CELL):
                                    d = math.hypot(i + 0.5 - cx - 0.5, j + 0.5 - cy - 0.5)
                                    if d < 3.2:
                                        cell.putpixel((i, j), SAND)
                                    elif d < 4.4:
                                        cell.putpixel((i, j), GRASS_EDGE)
                img.paste(cell, (ox, oy))
            elif c == "h":
                img.paste(plank(False), (ox, oy))
            # sand ('.') keeps the SAND fill; coast pass below.

    # Coast: water bleeds 2 px into sand with a foam line. Distance field + 8 px periodic wobble.
    for y in range(H):
        for x in range(W):
            if t[y][x] != ".":
                continue
            near = [(a, b) for a in range(x - 1, x + 2) for b in range(y - 1, y + 2)
                    if (a, b) in water]
            if not near:
                continue
            for j in range(CELL):
                for i in range(CELL):
                    gx, gy = x * CELL + i + 0.5, y * CELL + j + 0.5
                    d = min(math.hypot(max(a * CELL - gx, 0, gx - (a + 1) * CELL),
                                       max(b * CELL - gy, 0, gy - (b + 1) * CELL)) for a, b in near)
                    d += 0.7 * math.sin(2 * math.pi * gx / 8 + 0.5) + 0.7 * math.sin(2 * math.pi * gy / 8 + 1.2)
                    if d < 2.4:
                        img.putpixel((x * CELL + i, y * CELL + j), TEAL)
                    elif d < 3.7:
                        img.putpixel((x * CELL + i, y * CELL + j), FOAM)

    # Decor.
    for kind, cx, cy in OBJECTS:
        sx, sy, w, h, solid, keyed = DECOR[kind]
        art = crop(sx, sy, w, h)
        if keyed:
            art = key_out_border(art)
        ox, oy = cx * CELL, cy * CELL
        region = img.crop((ox, oy, ox + w, oy + h))
        img.paste(with_alpha_over(region, art), (ox, oy))
        if solid:
            for yy in range(cy, cy + h // CELL):
                for xx in range(cx, cx + w // CELL):
                    flags[yy][xx] |= F_SOLID
    return t, img, flags, water


# --- tiles, palettes, quads -----------------------------------------------------


def dist(a, b):
    return sum((p - q) ** 2 for p, q in zip(a, b))


def tile_of(img, tx, ty):
    return img.crop((tx * 8, ty * 8, tx * 8 + 8, ty * 8 + 8))


def tile_key(tile):
    return tile.tobytes()


def build():
    terrain, img, flags, water = compose()
    validate(terrain, flags)
    # 8x8 tiles per cell, water cells use fixed slots.
    uniq = {}          # tile bytes -> index (non-water)
    tiles = []         # list of PIL tiles (non-water)
    quads = {}         # key -> index
    quad_list = []     # (tile ids, tile objects ref, flags)
    cell_quad = [[0] * W for _ in range(H)]

    # reserve water slots first: ids 0..7
    slot = {"deep": 0, "shallow": 4}
    for y in range(H):
        for x in range(W):
            kind = water.get((x, y))
            ids = []
            for k in range(4):
                if kind:
                    ids.append(("W", slot[kind] + k))
                else:
                    tile = tile_of(img, x * 2 + (k & 1), y * 2 + (k >> 1))
                    key = tile_key(tile)
                    if key not in uniq:
                        uniq[key] = len(tiles)
                        tiles.append(tile)
                    ids.append(("T", uniq[key]))
            key = (tuple(ids), flags[y][x])
            if key not in quads:
                quads[key] = len(quad_list)
                quad_list.append(key)
            cell_quad[y][x] = quads[key]

    # water frames: frame f of each type, 4 tiles each (TL, TR, BL, BR)
    frames = []
    for f in range(WATER_FRAMES):
        data = []
        for ytile in (DEEP_Y, SHALLOW_Y):
            cell = water_frame(ytile, f)
            data += [tile_of(cell, k & 1, k >> 1) for k in range(4)]
        frames.append(data)

    # colour sets per tile (quantised to 4)
    def tile_colors(tile):
        return {c: n for n, c in tile.getcolors()}

    items = []  # (name, tile list for the same palette)
    for i, t in enumerate(tiles):
        items.append(("T", i, [t]))
    for k in range(8):  # water slot k: all frames share the palette
        items.append(("W", k, [frames[f][k] for f in range(WATER_FRAMES)]))

    info = []
    for kind, idx, group in items:
        counts = {}
        for t in group:
            for c, n in tile_colors(t).items():
                counts[c] = counts.get(c, 0) + n
        info.append((kind, idx, group, counts))

    pal_list = [list(p) for p in PALETTES]

    def assign(group, counts):
        """Pick palette index covering the tile's colours best, plus colour->index map."""
        best = None
        for pi, p in enumerate(pal_list):
            err = sum(min(dist(c, q) for q in p) * n for c, n in counts.items())
            if best is None or err < best[0]:
                best = (err, pi)
        return best[1], best[0]

    def encode(tile, pal):
        data = []
        for ty in range(8):
            lo = hi = 0
            for tx in range(8):
                c = tile.getpixel((tx, ty))
                i = min(range(4), key=lambda k: dist(c, pal[k]))
                lo = (lo << 1) | (i & 1)
                hi = (hi << 1) | (i >> 1)
            data += [lo, hi]
        return data

    tile_pal = {}
    tile_data = {}
    err_total = 0
    for kind, idx, group, counts in info:
        pi, err = assign(group, counts)
        err_total += err
        tile_pal[(kind, idx)] = pi
        tile_data[(kind, idx)] = [encode(t, pal_list[pi]) for t in group]

    # final tile order: water slots first, then deduped tiles
    order = [("W", k) for k in range(8)] + [("T", i) for i in range(len(tiles))]
    final_index = {key: n for n, key in enumerate(order)}
    out_tiles = []
    for key in order:
        out_tiles.append(tile_data[key][0])
    water_frames = [[tile_data[("W", k)][f] for k in range(8)] for f in range(WATER_FRAMES)]

    out_quads = []
    for ids, fl in quad_list:
        tl = [final_index[i] for i in ids]
        at = [tile_pal[i] + BG_FIRST_PALETTE for i in ids]
        out_quads.append((tl, at, fl))

    return {
        "terrain": terrain, "img": img, "flags": flags, "cell_quad": cell_quad,
        "tiles": out_tiles, "water_frames": water_frames, "palettes": pal_list,
        "quads": out_quads, "err": err_total,
    }


def render_final(d):
    """Decode the generated quads back to RGB (water frame 0): what the hardware will show."""
    out = Image.new("RGB", (W * CELL, H * CELL))
    for y in range(H):
        for x in range(W):
            tl, at, _ = d["quads"][d["cell_quad"][y][x]]
            for k in range(4):
                data = d["tiles"][tl[k]]
                pal = d["palettes"][at[k] - BG_FIRST_PALETTE]
                for ty in range(8):
                    lo, hi = data[ty * 2], data[ty * 2 + 1]
                    for tx in range(8):
                        sh = 7 - tx
                        out.putpixel((x * CELL + (k & 1) * 8 + tx, y * CELL + (k >> 1) * 8 + ty),
                                     pal[((lo >> sh) & 1) | (((hi >> sh) & 1) << 1)])
    return out


# --- object sprites (treasure chest, sea urchin hazard): 16x16, 3 colours + transparent ---

GOLD = (232, 192, 72)
PURPLE, PINK = (149, 71, 166), (240, 160, 200)
CHEST = [
    "................", "................", "................",
    "...KKKKKKKKKK...", "..KBBBBBBBBBBK..", ".KBBGBBBBBBGBBK.", ".KBBGBBBBBBGBBK.",
    ".KKKKKKKKKKKKKK.", ".KGGGGGGGGGGGGK.", ".KBBGBBGGBBGBBK.", ".KBBGBBGGBBGBBK.",
    ".KBBGBBBBBBGBBK.", ".KBBGBBBBBBGBBK.", "..KKKKKKKKKKKK..",
    "................", "................",
]
URCHIN = [
    "................", ".......KK.......", "..K....KK....K..", "...K.KKKKKK.K...",
    "....KPPPPPPK....", ".K.KPPLLPPPPK.K.", "..KKPLLPPPPPKK..", "KKKKPPPPPPPPKKKK",
    "KKKKPPPPPPPPKKKK", "..KKPPPPPPPPKK..", ".K.KPPPPPPPPK.K.", "...K.KPPPPK.K...",
    "..K..KKKKKK..K..", ".......KK.......", "................", "................",
]


def sprite_png(rows, colors, path):
    im = Image.new("RGBA", (16, 16), (0, 0, 0, 0))
    for y, row in enumerate(rows):
        assert len(row) == 16, (path, y)
        for x, ch in enumerate(row):
            if ch != ".":
                im.putpixel((x, y), colors[ch] + (255,))
    im.save(path)


def write_object_sprites():
    out = ROOT / "assets" / "sprites"
    sprite_png(CHEST, {"K": BLACK, "B": BROWN, "G": GOLD}, out / "treasure_16x16.png")
    sprite_png(URCHIN, {"K": BLACK, "P": PURPLE, "L": PINK}, out / "hazard_16x16.png")


# --- output ---------------------------------------------------------------------


def tile_base():
    text = (ROOT / "include" / "vram_layout.h").read_text()
    return int(re.search(r"#define VRAM_BG_WORLD\s+(\d+)u", text).group(1))


def c555(c):
    r, g, b = c
    return f"RGB8({r:3d},{g:3d},{b:3d})"


def render_outputs(d):
    """Return {path: text} for the generated sources (pure, used by the stale-file test)."""
    base = tile_base()
    n_tiles = len(d["tiles"])
    lines = ["/* AUTOGENERATED by tools/build_world.py - do not edit. Included only by gameplay.c. */", ""]
    lines.append(f"#define WORLD_TILE_COUNT {n_tiles}u")
    lines.append(f"#define WORLD_QUAD_COUNT {len(d['quads'])}u")
    lines.append("")
    lines.append(f"static const palette_color_t world_palettes[{MAX_PALETTES * 4}] = {{")
    for p in d["palettes"]:
        lines.append("    " + ", ".join(c555(c) for c in p) + ",")
    lines.append("};")
    lines.append("")
    lines.append(f"static const uint8_t world_tiles[{n_tiles * 16}] = {{")
    for t in d["tiles"]:
        lines.append("    " + ",".join(f"0x{b:02x}" for b in t) + ",")
    lines.append("};")
    lines.append("")
    lines.append(f"/* {WATER_FRAMES} frames x {WATER_TILES} tiles (deep 0-3, shallow 4-7), 16 bytes per tile. */")
    lines.append(f"static const uint8_t world_water[{WATER_FRAMES}][{WATER_TILES * 16}] = {{")
    for f in d["water_frames"]:
        flat = [b for t in f for b in t]
        lines.append("    {" + ",".join(f"0x{b:02x}" for b in flat) + "},")
    lines.append("};")
    lines.append("")
    lines.append(f"/* Per quad: 4 tile ids (absolute VRAM index), 4 BG attributes, then cell flags. */")
    lines.append(f"static const uint8_t world_quad_tiles[{len(d['quads'])}][4] = {{")
    for tl, at, fl in d["quads"]:
        lines.append("    {" + ",".join(str(base + t) for t in tl) + "},")
    lines.append("};")
    lines.append(f"static const uint8_t world_quad_attrs[{len(d['quads'])}][4] = {{")
    for tl, at, fl in d["quads"]:
        lines.append("    {" + ",".join(str(a) for a in at) + "},")
    lines.append("};")
    lines.append(f"static const uint8_t world_quad_flags[{len(d['quads'])}] = {{")
    lines.append("    " + ",".join(str(fl) for _, _, fl in d["quads"]))
    lines.append("};")
    lines.append("")
    lines.append(f"static const uint8_t island_map[{H}][{W}] = {{")
    for row in d["cell_quad"]:
        lines.append("    {" + ",".join(str(v) for v in row) + "},")
    lines.append("};")
    inc_text = "\n".join(lines) + "\n"

    h = ["/* AUTOGENERATED by tools/build_world.py - do not edit. */",
         "#ifndef WORLD_MAP_H", "#define WORLD_MAP_H", "",
         f"#define WORLD_WATER_FRAMES {WATER_FRAMES}u",
         f"#define WORLD_WATER_TILES {WATER_TILES}u",
         f"#define WORLD_FLAG_SOLID {F_SOLID}u", f"#define WORLD_FLAG_SLOW {F_SLOW}u", ""]
    for name, (cx, cy) in POI.items():
        h.append(f"#define WORLD_{name.upper()}_X {cx * CELL}u")
        h.append(f"#define WORLD_{name.upper()}_Y {cy * CELL}u")
    h += ["", "#endif /* WORLD_MAP_H */", ""]
    return {ROOT / "res" / "maps" / "world_data.inc": inc_text,
            ROOT / "res" / "maps" / "world_map.h": "\n".join(h)}


def write_outputs(d):
    (ROOT / "res" / "maps").mkdir(parents=True, exist_ok=True)
    for path, text in render_outputs(d).items():
        path.write_text(text, newline="\n")
    (ROOT / "assets" / "world").mkdir(parents=True, exist_ok=True)
    render_final(d).save(ROOT / "assets" / "world" / "world_preview.png")


def main():
    d = build()
    n = len(d["tiles"])
    print(f"tiles {n}/{MAX_TILES}, quads {len(d['quads'])}, palettes "
          f"{sum(1 for p in d['palettes'] if len(set(p)) > 1)}/{MAX_PALETTES}, colour error {d['err']}")
    if n > MAX_TILES:
        sys.exit("ERROR: world tiles exceed VRAM budget")
    write_outputs(d)
    write_object_sprites()


if __name__ == "__main__":
    main()
