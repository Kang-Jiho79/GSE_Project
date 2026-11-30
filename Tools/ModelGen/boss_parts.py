"""The tainted pieces of the god's set (field bosses), their soldiers and the
stones the rook raises.

The shapes keep the grammar of TaintedPieceActor: a stepped pedestal, a
column narrowing as it rises, a collar, then the head - with the same
proportions (a screen pixel up = 1/31.35 m, a tile = 1.25 m). Eight cracks are
separate objects, in the order the game opens them as the piece is hurt.
Origin: centre of the foot on the ground, +Z = the way it faces.
"""
import math
import random
import final_parts
import king_parts
from lowpoly import *

PX = 1.0 / 31.35
TILE = 1.25

# TaintedPieceActor.cpp: where the eight cracks lie (pixels up, across, long).
CRACK_UP = [18, 30, 12, 24, 36, 8, 28, 40]
CRACK_ACROSS = [-4, 5, 6, -6, 2, -2, -1, 4]
CRACK_LEN = [10, 8, 7, 9, 6, 5, 8, 5]

PIECES = ["TaintedPawn", "TaintedBishop", "TaintedRook"]
ORIGIN = {"TaintedPawn": "Dark", "TaintedBishop": "Light", "TaintedRook": "Mixed"}


class Stack:
    """Tapered stone blocks one on another; remembers its outline for cracks."""

    def __init__(self, sides):
        self.sides = sides
        self.rows = []   # (y0, y1, half0, half1)

    def block(self, o, mat, y_px, h_px, foot_tiles, taper):
        y, h = y_px * PX, h_px * PX
        w0 = foot_tiles * TILE
        w1 = w0 * taper
        if self.sides == 4:
            o.add(mat, frustum(0, y, 0, w0, w0, w1, w1, h))
        else:
            k = 1.0 / math.cos(math.pi / 8)       # so the flats are as wide as the square would be
            o.add(mat, frustum(0, y, 0, w0 * k, w0 * k, w1 * k, w1 * k, h, sides=8, rot=math.pi / 8))
        self.rows.append((y, y + h, w0 / 2, w1 / 2))

    def half(self, y):
        best = 0.0
        for y0, y1, a, b in self.rows:
            if y0 - 1e-6 <= y <= y1 + 1e-6:
                best = max(best, a + (b - a) * (y - y0) / (y1 - y0))
        return best

    def surface(self, y, angle):
        """A point just proud of the stone at height y, `angle` degrees round
        from the front."""
        t = math.radians(angle)
        step = 90.0 if self.sides == 4 else 45.0
        off = math.radians((angle + step / 2) % step - step / 2)
        r = (self.half(y) + .014) / math.cos(off)
        return (r * math.sin(t), y, r * math.cos(t))


def _cracks(name, stack, origin):
    out = []
    rng = random.Random(hash_name(name))
    for i in range(8):
        o = Obj("Boss_%s_Crack%d" % (name, i + 1))
        light = origin == "Light" or (origin == "Mixed" and i % 2 == 0)
        mat = "tp_crack_light" if light else "tp_crack_dark"
        y0 = CRACK_UP[i] * PX
        length = CRACK_LEN[i] * PX * 1.15
        for side in (0, 180):                       # front and back
            ang = side + CRACK_ACROSS[i] * 7.0
            prev = stack.surface(y0, ang)
            for k in range(1, 4):
                ang_k = ang + rng.uniform(-11, 11)
                p = stack.surface(min(y0 + length * k / 3, stack.rows[-1][1] - .01), ang_k)
                o.add(mat, taper_rod(prev, p, .05 - .01 * (k - 1), .04 - .01 * (k - 1)))
                prev = p
        out.append(o)
    return out


def hash_name(name):
    return sum(ord(c) * (i + 1) for i, c in enumerate(name))


def _ash(name, radius, seed):
    """The gray crusting up from its foot."""
    rng = random.Random(seed)
    o = Obj("Boss_%s_Ash" % name)
    for i in range(14):
        a = 2 * math.pi * i / 14 + rng.uniform(-.15, .15)
        r = radius * rng.uniform(.92, 1.05)
        base = (r * math.sin(a), 0.0, r * math.cos(a))
        tip = (base[0] * rng.uniform(.80, 1.12), rng.uniform(.22, .62), base[2] * rng.uniform(.80, 1.12))
        o.add("tp_ash", taper_rod(base, tip, rng.uniform(.14, .30), 0.0, 5))
    return o


def _shards(name, mats, height, radius, seed):
    """Chunks broken off it, hanging round the head (the game may circle them)."""
    rng = random.Random(seed)
    o = Obj("Boss_%s_Shards" % name)
    for i in range(7):
        a = 2 * math.pi * i / 7 + rng.uniform(-.2, .2)
        c = (radius * math.sin(a), height + rng.uniform(-.35, .35), radius * math.cos(a))
        s = rng.uniform(.06, .13)
        o.add(mats[i % len(mats)], rotate(gem(c[0], c[1], c[2], s, s * 1.8, s), rng.uniform(-30, 30), rng.uniform(0, 90),
                                          rng.uniform(-30, 30), c))
    return o


def _stone(origin, band):
    white = origin == "Light" or (origin == "Mixed" and band % 2 == 0)
    return "tp_white" if white else "tp_black"


def piece(name):
    origin = ORIGIN[name]
    st = Stack(4 if name == "TaintedRook" else 8)
    st0, st1 = _stone(origin, 0), _stone(origin, 1)
    ped = Obj("Boss_%s_Pedestal" % name)
    st.block(ped, st0, 0, 6, 1.4, .9)
    st.block(ped, st1, 6, 5, 1.15, .85)
    col = Obj("Boss_%s_Column" % name)
    st.block(col, st0, 11, 30, .75, .75)
    collar = Obj("Boss_%s_Collar" % name)
    st.block(collar, st1, 41, 4, .95, 1.0)
    head = Obj("Boss_%s_Head" % name)
    extra = []
    if name == "TaintedPawn":
        st.block(head, st0, 45, 6, .45, 1.3)
        st.block(head, st1, 51, 12, .6, 1.15)
        st.block(head, st0, 63, 7, .7, .35)
        top = 70 * PX
        crown = Obj("Boss_TaintedPawn_Crown")          # promoted only
        y = 67 * PX
        crown.add("tp_black", rod_ring(0, y, 0, .36, .09, 8))
        for i in range(5):
            x = (i - 2) * .16
            tall = .42 if i == 2 else .28
            crown.add("tp_black", spike((x, y, .30 - abs(x) * .3), (x * 1.35, y + tall + .12, .34 - abs(x) * .3), .12))
            crown.add("tp_black", spike((x, y, -.28), (x * 1.35, y + tall, -.36), .11))
        crown.add("tp_crack_dark", gem(0, y + .06, .40, .09, .07, .05))
        extra.append(crown)
    elif name == "TaintedBishop":
        st.block(head, st1, 45, 4, .5, 1.3)
        st.block(head, st0, 49, 20, .58, .4)
        st.block(head, st1, 69, 4, .16, .6)
        top = 73 * PX
        head.add(st1, spike((0, top, 0), (0, top + .20, 0), .09))
        slit = Obj("Boss_TaintedBishop_Slit")           # the split down the mitre
        a, b = st.surface(53 * PX, -16), st.surface(66 * PX, 14)
        slit.add("tp_crack_light", taper_rod(a, b, .075, .045))
        extra.append(slit)
    else:
        st.block(head, st0, 45, 12, .9, 1.08)
        y = 57 * PX
        for i, (sx, sz) in enumerate(((-1, -1), (1, -1), (1, 1), (-1, 1))):
            head.add("tp_white" if i % 2 == 0 else "tp_black", box_base(sx * .47, y, sz * .47, .30, .30, .30))
        for sx, sz in ((0, 1), (0, -1), (1, 0), (-1, 0)):
            head.add("tp_black" if sz else "tp_white", box_base(sx * .50, y, sz * .50, .22 if sz else .12, .14, .12 if sz else .22))
        top = y + .30
        slits = Obj("Boss_TaintedRook_Slits")           # arrow slits on its four faces, light and dark
        for ang in (0, 90, 180, 270):
            a, b = st.surface(23 * PX, ang), st.surface(33 * PX, ang)
            slits.add("tp_crack_light" if ang in (0, 180) else "tp_crack_dark", taper_rod(a, b, .07, .07))
        extra.append(slits)
    mats = ["tp_white", "tp_black"] if origin == "Mixed" else [_stone(origin, 0), "tp_ash"]
    parts = [ped, col, collar, head] + extra + _cracks(name, st, origin)
    parts += [_ash(name, .86, hash_name(name)), _shards(name, mats, top - .45, 1.0 if name == "TaintedRook" else .82, len(name))]
    meta = {"heightMetres": round(top, 2), "origin": origin,
            "stone": [p.name for p in (ped, col, collar, head)],
            "cracksInOrder": ["Boss_%s_Crack%d" % (name, i + 1) for i in range(8)],
            "cracksShown": "2 at full health, up to 8 as health falls; none on a fallen piece",
            "extras": [p.name for p in extra], "ash": "Boss_%s_Ash" % name, "shards": "Boss_%s_Shards" % name}
    if name == "TaintedPawn":
        meta["promoted"] = "show Boss_TaintedPawn_Crown and scale the whole piece 1.3"
    return parts, meta


def soldier():
    st = Stack(8)
    body = Obj("Boss_PawnSoldier_Body")
    st.block(body, "tp_soldier", 0, 4, .8, .85)
    st.block(body, "tp_soldier", 4, 14, .45, .75)
    st.block(body, "tp_soldier", 18, 8, .4, 1.2)
    st.block(body, "tp_soldier", 26, 5, .48, .4)
    crack = Obj("Boss_PawnSoldier_Crack")
    for side in (0, 180):
        a, b, c = st.surface(10 * PX, side + 12), st.surface(14 * PX, side + 2), st.surface(18 * PX, side + 16)
        crack.add("tp_crack_dark", taper_rod(a, b, .045, .04) + taper_rod(b, c, .04, .02))
    return [body, crack], {"heightMetres": round(31 * PX, 2), "origin": "Dark", "stone": [body.name], "extras": [crack.name]}


def stones():
    h = 64 * PX
    p = Obj("Boss_Stone_Pillar")
    p.add("tp_arena_dark", box_base(0, 0, 0, 1.0, 6 * PX, 1.0))
    p.add("tp_arena", frustum(0, 6 * PX, 0, .75, .75, .68, .68, h - 12 * PX))
    p.add("tp_arena_light", box_base(0, h - 6 * PX, 0, .94, 6 * PX, .94))
    b = Obj("Boss_Stone_PillarBroken")
    b.add("tp_arena_dark", frustum(0, 0, 0, .875, .875, .70, .70, 10 * PX, dx=.08))
    for x, z in ((-.2, .1), (.15, -.18), (.25, .2)):
        b.add("tp_arena", spike((x, 10 * PX, z), (x * 1.3, 10 * PX + .26, z * 1.2), .22))
    b.add("tp_arena_dark", rotate(box_base(.78, 0, .35, .62, 6 * PX, .38), 0, 25, 0, (.78, 0, .35)))
    wh = 30 * PX
    w = Obj("Boss_Stone_Wall")
    w.add("tp_arena", box_base(0, 0, 0, 1.125, wh, 1.125))
    for sx in (-1, 1):
        for sz in (-1, 1):
            w.add("tp_arena", box_base(sx * .40, wh, sz * .40, .32, 6 * PX, .32))
    w.add("tp_arena_dark", box_base(0, wh * .5, 0, 1.15, .05, 1.15))
    return [p, b, w], {"note": "the rook's pillars and the wall lengths it raises (the wall rises out of and sinks into the board: scale or move it in Y)",
                       "parts": [p.name, b.name, w.name]}


# ---------------------------------------------------------------- the god's own pieces


GOD_PIECES = ["GodRook", "GodKnight"]
ROYALS = ["LightKing", "LightQueen", "DarkKing", "DarkQueen"]
ROYAL_SCALE = 1.25                       # Tuning::RoyalPiece::kScale
KING_SCALE = ROYAL_SCALE * 1.1


def _scaled(objs, s):
    for o in objs:
        o.faces = [(m, scale([f], s)[0]) for m, f in o.faces]
    return objs


def _body(name, mats):
    """Pedestal, column and collar, the same grammar as every piece."""
    st = Stack(8)
    ped = Obj("Boss_%s_Pedestal" % name)
    st.block(ped, mats[0], 0, 6, 1.4, .9)
    st.block(ped, mats[1], 6, 5, 1.15, .85)
    col = Obj("Boss_%s_Column" % name)
    st.block(col, mats[2], 11, 30, .75, .75)
    collar = Obj("Boss_%s_Collar" % name)
    st.block(collar, mats[3], 41, 4, .95, 1.0)
    return st, [ped, col, collar]


def _ring(o, mat, y, inner, outer, n=16):
    """A flat band on the ground or in the air (radii in tiles)."""
    for i in range(n):
        a0, a1 = 2 * math.pi * i / n, 2 * math.pi * (i + 1) / n
        pts = [(r * TILE * math.sin(a), r * TILE * math.cos(a))
               for r, a in ((inner, a0), (outer, a0), (outer, a1), (inner, a1))]
        o.add(mat, frustum_ring(pts, y, .03))


def frustum_ring(pts, y, h):
    low = [(x, y, z) for x, z in pts]
    high = [(x, y + h, z) for x, z in pts]
    faces = [[low[i], low[(i + 1) % 4], high[(i + 1) % 4], high[i]] for i in range(4)]
    return orient(faces + [low[::-1], high])


def god_piece(name):
    st, parts = _body(name, ["gp_stone_dark", "gp_stone", "gp_stone", "gp_stone_light"])
    head = Obj("Boss_%s_Head" % name)
    ward = Obj("Boss_%s_Seams" % name)           # lit in the colour of its ward
    for side in (0, 180):
        for ang, mid in ((-26, 26), (32, 24)):
            a, b = st.surface((mid - 11) * PX, side + ang), st.surface(min(mid + 11, 40.5) * PX, side + ang)
            ward.add("gp_ward", taper_rod(a, b, .06, .06))
    if name == "GodRook":
        st.block(head, "gp_stone", 45, 12, .9, 1.08)
        y = 57 * PX
        for sx, sz in ((-1, -1), (1, -1), (1, 1), (-1, 1)):
            head.add("gp_stone_light", box_base(sx * .47, y, sz * .47, .30, .32, .30))
        for sx, sz in ((0, 1), (0, -1), (1, 0), (-1, 0)):
            head.add("gp_stone", box_base(sx * .50, y, sz * .50, .22 if sz else .12, .14, .12 if sz else .22))
        for ang in (0, 90, 180, 270):
            t = math.radians(ang)
            p = st.surface(51 * PX, ang)
            ward.add("gp_ward", rotate(box(p[0], p[1], p[2], .38, .07, .04), 0, ang, 0, p))
        top = y + .32
    else:
        y0 = 45 * PX
        head.add("gp_stone", taper_rod((0, y0 - .05, -.06), (0, 59 * PX, .16), .62, .46))            # a thick neck, thrust forward
        head.add("gp_stone_light", taper_rod((0, 60 * PX, .06), (0, 57 * PX, .78), .46, .24))      # the head
        head.add("gp_stone_dark", taper_rod((0, 55 * PX, .46), (0, 53 * PX, .76), .22, .14))      # jaw
        for s in (-1, 1):                                                                             # ears laid back
            head.add("gp_stone", spike((s * .13, 63 * PX, .12), (s * .17, 70 * PX, -.12), .13))
            ward.add("gp_ward", box(s * .185, 61 * PX, .38, .04, .05, .09))
        for i in range(5):                                                                            # mane
            y = (46 + i * 4) * PX
            head.add("gp_stone_dark", spike((0, y, -.24 + i * .035), (0, y + .20, -.56 + i * .05), .17 - i * .012))
        top = 70 * PX
    ring = Obj("Boss_%s_WardRing" % name)
    _ring(ring, "gp_ward", .02, 1.05, 1.2)
    mark = Obj("Boss_%s_Mark" % name).add("mark_white", gem(0, top + .55, 0, .17, .32, .17))
    parts += [head, ward, ring, mark]
    meta = {"heightMetres": round(top, 2), "origin": "God",
            "stone": [p.name for p in parts[:4]], "ward": [ward.name, ring.name],
            "wardNote": "recolour material gp_ward: gold ward turns light aside, violet the dark; it flickers just before turning",
            "extras": [mark.name]}
    return parts, meta


def royal(name):
    light = name.startswith("Light")
    king = name.endswith("King")
    stone = "rp_white" if light else "rp_black"
    other = "rp_black" if light else "rp_white"
    accent = "rp_light" if light else "rp_dark"
    st, parts = _body(name, [stone] * 4)
    head = Obj("Boss_%s_Head" % name)
    band = Obj("Boss_%s_Band" % name)          # the nation's colour round its brow
    if king:
        st.block(head, stone, 45, 12, .7, 1.25)
        st.block(head, stone, 57, 3, .8, 1.0)
        head.add(stone, box_base(0, 60 * PX, 0, .15, 12 * PX, .15))
        head.add(stone, box_base(0, 66 * PX, 0, .52, 3 * PX, .15))
        head.add(accent, gem(0, 67.5 * PX, .09, .08, .08, .03))
        band.add(accent, frustum(0, 57 * PX, 0, 1.12, 1.12, 1.12, 1.12, .035, sides=8, rot=math.pi / 8))
        top = 72 * PX
    else:
        st.block(head, stone, 45, 10, .65, 1.35)
        y = 55 * PX
        for i in range(8):                     # the ring of coronet points
            a = 2 * math.pi * i / 8
            head.add(stone, spike((.46 * math.sin(a), y - .02, .46 * math.cos(a)), (.56 * math.sin(a), y + .26, .56 * math.cos(a)), .15))
            band.add(accent, gem(.57 * math.sin(a), y + .29, .57 * math.cos(a), .035, .05, .035))
        st.block(head, stone, 55, 4, .5, .6)
        head.add(accent, sphere(0, 62 * PX, 0, .13, .13, .13, seg=6, rings=3))
        band.add(accent, frustum(0, 48 * PX, 0, .99, .99, 1.03, 1.03, 1.5 * PX, sides=8, rot=math.pi / 8))
        top = 66 * PX
    trim = Obj("Boss_%s_Trim" % name)          # inlaid lines: whole pieces, no cracks
    for y_px, w in ((5.4, 1.30), (10.4, 1.02), (40.6, .84)):
        k = 1.0 / math.cos(math.pi / 8)
        trim.add(accent, frustum(0, y_px * PX, 0, w * TILE * k, w * TILE * k, w * TILE * k, w * TILE * k, .028, sides=8, rot=math.pi / 8))
    for ang in range(0, 360, 90):
        a, b = st.surface(15 * PX, ang), st.surface(37 * PX, ang)
        trim.add(accent, taper_rod(a, b, .05, .02))
    parts += [head, band, trim]
    s = KING_SCALE if king else ROYAL_SCALE
    _scaled(parts, s)
    meta = {"heightMetres": round(top * s, 2), "origin": "Light" if light else "Dark", "bakedScale": round(s, 3),
            "stone": [p.name for p in parts[:4]], "extras": [band.name, trim.name],
            "note": "a whole piece: no cracks. The checkmate ending's statues are these models standing still"}
    if king:
        ring = Obj("Boss_%s_WardRing" % name)
        _ring(ring, accent, .02, 1.3, 1.45, 24)
        guard = Obj("Boss_%s_Guard" % name)        # her guard over him, while the queen stands
        _ring(guard, accent, 40 * PX, 1.12, 1.18, 24)
        _ring(guard, accent, 80 * PX, .64, .70, 16)
        for i in range(6):
            a = 2 * math.pi * i / 6
            pts = [(r * TILE * math.sin(a), y, r * TILE * math.cos(a)) for r, y in
                   ((1.3, .05), (1.15, 40 * PX), (.67, 80 * PX), (0, 96 * PX))]
            for p, q in zip(pts, pts[1:]):
                guard.add(accent, taper_rod(p, q, .035, .035))
        parts += [ring, guard]
        meta["ward"] = [ring.name]
        meta["guard"] = guard.name + " (show while the queen stands; draw it translucent / additive)"
    return parts, meta


def build_all():
    """({file: [Obj]}, meta)"""
    lib, meta = {}, {}
    for name in GOD_PIECES:
        lib["Boss_%s" % name], meta[name] = god_piece(name)
    for name in ROYALS:
        lib["Boss_%s" % name], meta[name] = royal(name)
    for name in PIECES:
        parts, m = piece(name)
        lib["Boss_%s" % name] = parts
        meta[name] = m
    for module in (king_parts, final_parts):
        more, more_meta = module.build_all()
        lib.update(more)
        meta.update(more_meta)
    parts, m = soldier()
    lib["Boss_PawnSoldier"] = parts
    meta["PawnSoldier"] = m
    parts, m = stones()
    lib["Boss_Stones"] = parts
    meta["Stones"] = m
    return lib, meta
