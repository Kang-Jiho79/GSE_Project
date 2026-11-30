"""The last two: Kinis, the first of the gray, and the god 「   」.

Kinis: taller than any man, robed from hood to hem - nothing but gray and
silver, eyes and cracks included.

The god: a colossal white body rising from beyond the board - a smooth head
with no face, the altars' mark before it, a broad muscled chest, heavy arms
resting with the hands at the waist. Its lower body is sunk below the ground.
Also its ward cores and the mark itself.

Same conventions as the other models; a screen pixel up = 1/31.35 m, a tile =
1.25 m.
"""
import math
import random
from lowpoly import *

PX = 1.0 / 31.35
TILE = 1.25
FINALS = ["Kinis", "God", "WardCore", "GodMark"]


def _o(name, part):
    return Obj("Boss_%s_%s" % (name, part))


def _arc(o, mat, cy, r, thick, a0, a1, n, z=0.0, plane="xz"):
    """Bars along part of a circle (degrees)."""
    pts = []
    for i in range(n + 1):
        a = math.radians(a0 + (a1 - a0) * i / n)
        if plane == "xz":
            pts.append((r * math.sin(a), cy, r * math.cos(a) + z))
        else:
            pts.append((r * math.cos(a), cy + r * math.sin(a), z))
    for p, q in zip(pts, pts[1:]):
        o.add(mat, taper_rod(p, q, thick, thick))


def _loft(rings, sides=12):
    """A smooth body through elliptic cross-sections (y, half width, half
    depth, z centre), lowest or highest first."""
    def ring(r):
        y, rx, rz, z = r
        return [(rx * math.sin(2 * math.pi * (i + .5) / sides), y, z + rz * math.cos(2 * math.pi * (i + .5) / sides))
                for i in range(sides)]
    out = []
    for a, b in zip(rings, rings[1:]):
        p, q = ring(a), ring(b)
        faces = [[p[i], p[(i + 1) % sides], q[(i + 1) % sides], q[i]] for i in range(sides)]
        out += orient(faces, (0.0, (a[0] + b[0]) / 2, (a[3] + b[3]) / 2))
    for r, other in ((rings[0], rings[1]), (rings[-1], rings[-2])):
        cap = ring(r)
        out += orient([cap], (0.0, other[0], r[3]))
    return out


# ---------------------------------------------------------------- Kinis


def kinis():
    n = "Kinis"
    P = []
    rng = random.Random(41)
    robe = _o(n, "Robe")                                    # to the hem; no legs to be seen
    robe.add("kin_robe", frustum(0, .20, 0, .88, .70, .50, .36, 1.00, sides=8, rot=math.pi / 8))
    robe.add("kin_robe_dark", frustum(0, .22, .02, .30, .66, .20, .37, .96))                     # the fold down the front
    P.append(robe)
    hem = _o(n, "Hem")                                      # torn to rags where it meets the ground
    for i in range(14):
        a = 2 * math.pi * i / 14
        x, z = .43 * math.sin(a), .34 * math.cos(a)
        drop = rng.uniform(.22, .44)
        hem.add("kin_robe" if i % 2 else "kin_robe_dark", frustum(x * 1.12, .42 - drop, z * 1.12, .02, .02, .22, .08, drop + .06))
    P.append(hem)
    t = _o(n, "Torso")
    t.add("kin_robe", frustum(0, 1.16, 0, .50, .36, .66, .40, .54))
    t.add("kin_robe_dark", frustum(0, 1.52, 0, .90, .58, .40, .34, .30, sides=8, rot=math.pi / 8))   # the mantle over its shoulders
    t.add("kin_edge", frustum(0, 1.17, 0, .54, .40, .54, .40, .05, sides=8, rot=math.pi / 8))
    for s in (-1, 1):                                                                              # barbs of dead stone
        t.add("kin_blade", spike((s * .34, 1.72, -.02), (s * .66, 2.02 if s < 0 else 1.92, -.10), .12))
        t.add("kin_blade", spike((s * .38, 1.66, .08), (s * .58, 1.78, .14), .08))
    P.append(t)
    head = _o(n, "Head")                                    # a deep hood and shadow in it
    head.add("kin_robe_dark", sphere(0, 2.00, 0, .29, .31, .30, seg=8, rings=3, th1=math.radians(80)))
    head.add("kin_robe_dark", sphere(0, 2.00, 0, .29, .31, .30, seg=8, rings=2, th0=math.radians(80), th1=math.radians(128),
                                     ph0=.65, ph1=2 * math.pi - .65))
    head.add("kin_robe_dark", taper_rod((0, 2.22, -.10), (0, 2.34, -.38), .22, .12) + taper_rod((0, 2.34, -.38), (0, 2.18, -.62), .12, 0.0))
    head.add("kin_void", sphere(0, 1.98, .015, .235, .26, .235, seg=8, rings=4))
    for s in (-1, 1):
        head.add("kin_glow", box(s * .08, 2.00, .252, .065, .045, .025))
    P.append(head)
    cracks = _o(n, "Cracks")                                # pale seams down it
    for side in (-1, 1):
        x = side * .15
        cracks.add("kin_glow", taper_rod((x, 1.50, .222), (x + side * .05, 1.30, .232), .035, .030) +
                   taper_rod((x + side * .05, 1.30, .232), (x - side * .01, 1.12, .226), .030, .022))
        cracks.add("kin_glow", taper_rod((x * 1.4, 1.02, .275), (x * 1.9, .78, .325), .032, .025) +
                   taper_rod((x * 1.9, .78, .325), (x * 1.6, .50, .385), .025, .008))
    P.append(cracks)
    for s, side in ((1, "R"), (-1, "L")):
        a = _o(n, "Arm" + side)
        a.add("kin_robe", taper_rod((s * .38, 1.62, 0), (s * .54, 1.16, .10), .19, .15))
        a.add("kin_robe_dark", taper_rod((s * .52, 1.20, .09), (s * .56, .94, .16), .16, .27))      # a wide ragged cuff
        a.add("kin_skin", box(s * .565, .90, .18, .10, .12, .10))
        for j in (-1, 0, 1):
            a.add("kin_skin", spike((s * .565 + j * .03, .87, .20), (s * .565 + j * .05, .75, .25), .028))
        P.append(a)
    blade = _o(n, "Blade")                                  # a blade of the gray, grip at the origin
    blade.add("kin_robe_dark", taper_rod((0, -.16, 0), (0, .10, 0), .055, .055, 6))
    blade.add("kin_edge", box(0, .11, 0, .24, .05, .08))
    blade.add("kin_blade", frustum(0, .13, 0, .13, .035, .09, .03, .82))
    blade.add("kin_blade", frustum(0, .95, 0, .09, .03, 0, 0, .30, dx=.06))
    for i, y in enumerate((.34, .58, .80)):
        blade.add("kin_blade", spike((-.055, y, 0), (-.15 + i * .015, y + .17, 0), .055))
    P.append(blade)
    ring = _o(n, "Ring")                                    # a broken ring behind its head
    for a0, a1 in ((10, 100), (125, 200), (230, 345)):
        _arc(ring, "kin_edge", 2.05, .52, .045, a0, a1, 5, z=-.30, plane="xy")
    for ang in (112, 215, 358):
        a = math.radians(ang)
        ring.add("kin_glow", gem(.60 * math.cos(a), 2.05 + .60 * math.sin(a), -.30, .045, .10, .045))
    P.append(ring)
    sh = _o(n, "Shards")
    for i in range(9):
        a = 2 * math.pi * i / 9 + .2
        r = rng.uniform(.78, 1.0)
        s = rng.uniform(.035, .08)
        sh.add("kin_edge", gem(r * math.sin(a), rng.uniform(.35, 1.7), r * math.cos(a), s, s * 2, s))
    P.append(sh)
    pool = _o(n, "Pool")                                    # the gray pooled about its feet
    pool.add("kin_pool", frustum(0, .004, 0, 2.2, 1.9, 2.0, 1.7, .012, sides=12))
    P.append(pool)
    orb = _o(n, "LanceOrb")                                 # gathering in the raised hand
    orb.add("kin_glow", gem(0, 0, 0, .10, .17, .10))
    for i in range(5):
        a = 2 * math.pi * i / 5
        orb.add("kin_glow", spike((.12 * math.sin(a), 0, .12 * math.cos(a)), (.30 * math.sin(a), .03, .30 * math.cos(a)), .04))
    P.append(orb)
    meta = {"heightMetres": 2.40, "origin": "Ash", "role": "lance, cleave, ring of gray",
            "joints": {"ArmR": [.38, 1.62, 0], "ArmL": [-.38, 1.62, 0], "Head": [0, 1.76, 0], "Torso": [0, 1.16, 0],
                       "HandGrip": [.565, .90, .20], "LanceOrb": [-.72, 2.02, .12]},
            "pose": {"cleave": "blade drawn back, then swept across", "lance": "raise ArmL and show LanceOrb",
                     "fallen": "lower everything above the Hem about 0.45 m, bow Head, hide Blade/Ring/Shards; eyes and cracks dim"},
            "note": "gray and silver only; replaces the placeholder 'kinis' NPC preset"}
    return P, meta


# ---------------------------------------------------------------- the god

# Rest pose of the right arm (the left is its mirror): hands at the waist.
SHOULDER = (2.85, 5.05, 0.0)
ELBOW = (4.35, 2.95, .10)
WRIST = (2.05, 1.70, 1.00)

# The trunk: (y, half width, half depth, z centre).
TRUNK = [(-1.0, 1.35, .85, 0), (0.2, 1.22, .78, 0), (1.3, 1.08, .72, 0), (2.2, 1.32, .80, 0), (3.2, 1.80, .92, 0),
         (4.2, 2.30, 1.02, 0), (5.0, 2.55, .98, -.06), (5.55, 2.42, .86, -.12), (6.0, 1.85, .70, -.12),
         (6.45, 1.05, .56, -.08), (6.75, .62, .48, -.04), (7.15, .44, .44, 0)]
HEAD_Y = 7.95


def _front(y):
    """The z of the trunk's surface straight ahead at height y."""
    for a, b in zip(TRUNK, TRUNK[1:]):
        if a[0] <= y <= b[0]:
            k = (y - a[0]) / (b[0] - a[0])
            return a[3] + (b[3] - a[3]) * k + (a[2] + (b[2] - a[2]) * k) * .97
    return TRUNK[-1][2]


def _aim(faces, a, b):
    """Turn a piece modelled down -Y from the origin so it runs from a toward b."""
    d = norm(sub(b, a))
    down = (0.0, -1.0, 0.0)
    axis = cross(down, d)
    s = math.sqrt(dot(axis, axis))
    c = dot(down, d)
    if s < 1e-6:
        return move(faces, *a)
    k = mul(axis, 1.0 / s)

    def turn(p):
        r = add(add(mul(p, c), mul(cross(k, p), s)), mul(k, dot(k, p) * (1 - c)))
        return add(r, a)
    return [[turn(p) for p in f] for f in faces]


def _upper_arm():
    """Shoulder at the origin, elbow straight down."""
    l = math.dist(SHOULDER, ELBOW)
    return [("god_body", _loft([(0, .56, .56, 0), (-l * .18, .64, .66, .04), (-l * .34, .72, .78, .12), (-l * .50, .76, .82, .16),
                                (-l * .66, .66, .70, .12), (-l * .82, .52, .54, .04), (-l * 1.02, .44, .46, 0)], 12))]


def _forearm():
    """Elbow at the origin, wrist straight down."""
    l = math.dist(ELBOW, WRIST)
    return [("god_body", sphere(0, 0, 0, .47, .47, .47, seg=12, rings=6)),
            ("god_body", _loft([(0, .46, .47, 0), (-l * .12, .60, .58, .03), (-l * .26, .66, .64, .05), (-l * .45, .55, .52, .02),
                                (-l * .66, .41, .38, 0), (-l * .84, .31, .28, 0), (-l * 1.0, .28, .24, 0)], 12))]


def _rest_hand(side):
    """Wrist at the origin, fingers straight down; `side` +1 = the right."""
    f = [("god_body", _loft([(.05, .28, .23, 0), (-.30, .46, .24, .02), (-.70, .46, .19, .05)], 8))]
    for i in range(4):
        x = (i - 1.5) * .22
        length = (.58, .70, .68, .52)[i]
        f.append(("god_light" if i % 2 else "god_body",
                  taper_rod((x, -.64, .06), (x * 1.08, -.64 - length * .55, .16), .21, .18, 6) +
                  taper_rod((x * 1.08, -.64 - length * .55, .16), (x * 1.12, -.64 - length, .02), .18, .08, 6)))
    f.append(("god_body", taper_rod((-side * .34, -.20, .08), (-side * .74, -.56, .26), .28, .22, 6) +
              taper_rod((-side * .74, -.56, .26), (-side * .78, -.98, .20), .22, .09, 6)))
    return f


def god():
    n = "God"
    P = []
    t = _o(n, "Torso")                                      # waist to neck, rising from below the board
    t.add("god_body", _loft(TRUNK, 14))
    P.append(t)

    m = _o(n, "Muscles")
    for s in (-1, 1):
        y = 4.52                                            # the two slabs of the chest
        pec = sphere(s * 1.06, y, _front(y) - .34, 1.20, .80, .50, seg=14, rings=8)
        m.add("god_light", rotate(pec, 0, s * 12, s * 9, (s * 1.06, y, _front(y) - .34)))
        for row, (ay, w, h) in enumerate(((3.34, .47, .37), (2.60, .43, .35), (1.88, .39, .33))):   # the abdomen
            m.add("god_light" if row < 2 else "god_body", sphere(s * .43, ay, _front(ay) - .19, w, h, .27, seg=10, rings=6))
        m.add("god_body", sphere(s * .36, 1.18, _front(1.18) - .22, .36, .44, .25, seg=8, rings=4))
        m.add("god_body", rotate(sphere(s * 1.72, 3.75, -.08, .58, 1.28, .70, seg=10, rings=6), 0, 0, -s * 24, (s * 1.72, 3.75, -.08)))
        m.add("god_shade", rotate(sphere(s * .94, 2.05, .18, .34, .86, .45, seg=8, rings=5), 0, 0, -s * 10, (s * .94, 2.05, .18)))
        m.add("god_light", rotate(sphere(s * 2.72, 5.02, 0, .80, 1.12, .88, seg=14, rings=8), 0, 0, s * 38, (s * 2.72, 5.02, 0)))   # shoulders
    m.add("god_shade", taper_rod((0, 3.70, _front(3.7) - .03), (0, 1.40, _front(1.40) + .02), .06, .04))
    P.append(m)

    head = _o(n, "Head")                                    # smooth, with no face
    head.add("god_body", _loft([(6.85, .44, .44, 0), (7.30, .40, .42, .02)], 12))
    head.add("god_light", sphere(0, HEAD_Y, .06, .66, .94, .72, seg=14, rings=9))
    P.append(head)
    mark_z = 1.18
    mark = _o(n, "Mark")                                    # the altars' mark before its face; origin at its middle
    mark.add("mark_white", gem(0, 0, 0, .20, .36, .09))
    P.append(mark)

    for s, side in ((1, "R"), (-1, "L")):                   # bone-aligned arm pieces, so the game can reach to the board
        for part, pieces in (("UpperArm", _upper_arm()), ("Forearm", _forearm()), ("RestHand", _rest_hand(s))):
            o = _o(n, part + side)
            for mat, faces in pieces:
                o.add(mat, faces if s > 0 or part == "RestHand" else mirror_x(faces))
            P.append(o)

    rest = _o(n, "ArmsRest")                                # both arms already posed, hands at the waist
    for s in (-1, 1):
        a, b, c = [(s * p[0], p[1], p[2]) for p in (SHOULDER, ELBOW, WRIST)]
        for mat, faces in _upper_arm():
            rest.add(mat, _aim(faces, a, b))
        for mat, faces in _forearm():
            rest.add(mat, _aim(faces, b, c))
        grip = (s * 1.05, 1.18, .98)
        for mat, faces in _rest_hand(s):
            rest.add(mat, _aim(faces, c, grip))
    P.append(rest)

    HAND = 2.0                                              # the striking hands: palm down on the board
    for s, side in ((1, "R"), (-1, "L")):
        hand = _o(n, "Hand" + side)                         # origin at the fingertips' ground point
        hand.add("god_body", scale(_loft([(13 * PX, .30, .20, 0), (20 * PX, .32, .22, 0), (28 * PX, .20, .15, -.02)], 8), HAND))
        for i in range(4):
            x = (i - 1.5) * .15
            finger = (taper_rod((x * 1.08, 15 * PX, .04), (x * 1.18, 8 * PX, .16), .13, .11, 6) +
                      taper_rod((x * 1.18, 8 * PX, .16), (x * 1.22, .02, .13), .11, .05, 6))
            hand.add("god_light" if i % 2 else "god_body", scale(finger, HAND))
        thumb = taper_rod((-s * .24, 19 * PX, 0), (-s * .46, 8 * PX, .12), .16, .08, 6)
        hand.add("god_body", scale(thumb, HAND))
        P.append(hand)

    ward = _o(n, "WardAura")                                # shown while a ward stands, in its colour
    for y, r in ((1.4, 5.3), (3.8, 6.0), (6.2, 4.4)):
        _arc(ward, "god_ward", y, r, .08, 0, 360, 36)
    for i in range(8):
        a = 2 * math.pi * i / 8
        ward.add("god_ward", gem(6.3 * math.sin(a), 4.6 + (.7 if i % 2 else -.5), 6.3 * math.cos(a), .16, .40, .16))
    P.append(ward)

    def v(p, s=1):
        return [round(s * p[0], 3), round(p[1], 3), round(p[2], 3)]
    meta = {"heightMetres": round(HEAD_Y + .94, 2), "sunkBelowGround": 1.0, "origin": "Divine",
            "joints": {"Torso": [0, 0, 0], "Head": [0, 7.1, 0], "Mark": [0, HEAD_Y, mark_z],
                       "ShoulderR": v(SHOULDER), "ShoulderL": v(SHOULDER, -1), "ElbowR": v(ELBOW), "ElbowL": v(ELBOW, -1),
                       "WristR": v(WRIST), "WristL": v(WRIST, -1), "WristInHand": [0, round(26 * PX * HAND, 2), 0]},
            "boneLengths": {"UpperArm": round(math.dist(SHOULDER, ELBOW), 3), "Forearm": round(math.dist(ELBOW, WRIST), 3)},
            "handScale": HAND,
            "always": ["Torso", "Muscles", "Head", "Mark"],
            "arms": "idle: draw ArmsRest (already posed). Striking: hide it, aim UpperArm and Forearm (modelled down -Y from "
                    "their upper joint) from shoulder to elbow to wrist, stretching Y as needed, and draw Hand R/L on the board",
            "bow": "pitch Torso/Muscles/Head forward about the origin and bring Head+Mark down to the board's corner",
            "ward": "recolour god_ward by the ward (light, dark, divine white) and show WardAura only while it stands; "
                    "flicker as it turns over, put the mark out as it falls"}
    return P, meta


def ward_core():
    plinth = _o("WardCore", "Plinth").add("god_plinth", box_base(0, 0, 0, .5625, 8 * PX, .5625))
    plinth.add("god_shade", box_base(0, 8 * PX, 0, .36, .05, .36))
    ring = _o("WardCore", "Ring")
    _arc(ring, "god_ward", .03, (.75 - .05) * TILE, .10, 0, 360, 24)
    sh = 34 * PX
    shard = _o("WardCore", "Shard")                          # origin at its middle: hang at shardHeight, turn and bob
    shard.add("god_ward", gem(0, 0, 0, 18 * PX * .5, sh * .5, 18 * PX * .28))
    for s in (-1, 1):
        shard.add("god_ward", gem(s * .42, -.12 * s, 0, .07, .17, .07))
    core = _o("WardCore", "Heart").add("mark_white", gem(0, 0, 0, 18 * PX * .22, sh * .27, 18 * PX * .32))
    meta = {"shardHeight": round(46 * PX, 2), "joints": {"Shard": [0, round(46 * PX, 2), 0], "Heart": [0, round(46 * PX, 2), 0]},
            "note": "recolour god_ward by the ward it holds up; hide Shard and Heart once broken"}
    return [plinth, ring, shard, core], meta


def god_mark():
    """The altars' mark by itself (the intervention cutscene), 1 m tall."""
    o = Obj("Boss_GodMark")
    o.add("mark_white", gem(0, 0, 0, .375, .5, .16))
    return [o], {"note": "origin at its middle, 1 m tall: scale to size and spin about Y"}


def build_all():
    """({file: [Obj]}, meta)"""
    lib, meta = {}, {}
    for name, fn in zip(FINALS, (kinis, god, ward_core, god_mark)):
        lib["Boss_%s" % name], meta[name] = fn()
    return lib, meta
