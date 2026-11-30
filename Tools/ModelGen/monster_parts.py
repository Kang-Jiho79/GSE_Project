"""The four common monsters: knights and mages eaten by the gray.

Bodies are ash-grey; only the eyes and the sign they bore keep a faded trace of
their side. Light = upright, straight and square; dark = low, hunched, barbed.
Same conventions as the other models (Y up, +Z forward, metres, origin between
the feet). Parts are separate objects so the game can animate them (windup,
strike, charge). Weapons have their origin at the grip, like NPC props.
"""
import math
from lowpoly import *

KINDS = ["LightKnight", "DarkKnight", "LightMage", "DarkMage"]


def _o(kind, part):
    return Obj("Monster_%s_%s" % (kind, part))


def _pitch(faces, deg, pivot):
    return rotate(faces, deg, 0, 0, pivot)


def _broken_ring(o, mat, cy, r, thick, n, skip):
    for i in range(n):
        if i in skip:
            continue
        a0, a1 = 2 * math.pi * i / n, 2 * math.pi * (i + 1) / n
        p0 = (r * math.sin(a0), cy, r * math.cos(a0))
        p1 = (r * math.sin(a1), cy, r * math.cos(a1))
        o.add(mat, taper_rod(p0, p1, thick, thick))


# ---------------------------------------------------------------- light knight


def light_knight():
    k = "LightKnight"
    P = {}
    for s, n in ((1, "LegR"), (-1, "LegL")):
        o = _o(k, n)
        x = s * .14
        o.add("mon_ash_dark", frustum(x, .12, 0, .18, .20, .21, .23, .58))
        o.add("mon_steel", frustum(x, .12, .02, .22, .24, .20, .22, .36))
        o.add("mon_steel", box(x, .04, .07, .22, .10, .30))
        o.add("mon_steel", box(x, .58, .11, .19, .12, .06))
        P[n] = o
    t = _o(k, "Torso")
    t.add("mon_ash_dark", frustum(0, .62, 0, .40, .26, .46, .28, .18))
    t.add("mon_steel", frustum(0, .78, 0, .50, .34, .64, .36, .68))
    t.add("mon_light_faded", rotate(box(0, 1.10, .195, .15, .15, .03), 0, 0, 45, (0, 1.10, .195)))      # the sun-sign it wore
    t.add("mon_cloth", frustum(0, .36, .17, .12, .03, .30, .03, .40))                                     # ragged tabard
    t.add("mon_cloth", frustum(0, .30, -.17, .10, .03, .26, .03, .46))
    t.add("mon_steel", frustum(0, 1.42, 0, .36, .30, .26, .24, .10, sides=6))
    t.add("mon_crack", box(-.14, 1.0, .185, .02, .30, .01) + box(.17, .86, .185, .02, .22, .01))
    P["Torso"] = t
    h = _o(k, "Head")
    h.add("mon_steel", box(0, 1.66, 0, .34, .38, .34))
    h.add("mon_steel", box(0, 1.89, 0, .05, .10, .30))
    h.add("mon_steel", box(0, 1.60, .18, .04, .18, .03))
    h.add("mon_light_faded", box(0, 1.68, .175, .24, .035, .02))                                          # slit of old gold
    P["Head"] = h
    halo = _o(k, "Halo")
    _broken_ring(halo, "mon_light_faded", 2.16, .27, .045, 8, {5})                                        # the last of its light
    P["Halo"] = halo
    for s, n in ((1, "ArmR"), (-1, "ArmL")):
        o = _o(k, n)
        x = s * .40
        o.add("mon_steel", box(x, 1.40, 0, .26, .14, .30))
        o.add("mon_steel", box(x + s * .02, 1.33, 0, .24, .04, .28))
        o.add("mon_ash_dark", frustum(x, .72, 0, .12, .13, .15, .16, .62))
        o.add("mon_steel", frustum(x, .66, 0, .15, .16, .15, .16, .26))
        o.add("mon_ash_dark", box(x, .62, 0, .11, .12, .11))
        P[n] = o
    sw = _o(k, "Sword")           # far hand, grip at the origin, blade up
    sw.add("mon_leather", taper_rod((0, -.14, 0), (0, .10, 0), .05, .05, 6))
    sw.add("mon_steel", box(0, .12, 0, .30, .06, .08))
    sw.add("mon_steel", frustum(0, .14, 0, .10, .035, .07, .03, 1.00))
    sw.add("mon_steel", frustum(0, 1.14, 0, .07, .03, 0, 0, .16))
    P["Sword"] = sw
    sh = _o(k, "Shield")          # a tall slab on the near side
    sh.add("mon_steel", box(-.52, 1.02, .22, .52, 1.02, .08))
    sh.add("mon_ash_dark", box(-.52, 1.02, .27, .42, .92, .03))
    sh.add("mon_light_faded", rotate(box(-.52, 1.12, .295, .17, .17, .02), 0, 0, 45, (-.52, 1.12, .295)))
    sh.add("mon_steel", box(-.52, 1.55, .22, .56, .06, .10) + box(-.52, .50, .22, .56, .06, .10))
    P["Shield"] = sh
    meta = {"heightMetres": 1.95, "alignment": "Light", "role": "melee",
            "joints": {"ArmR": [.40, 1.38, 0], "ArmL": [-.40, 1.38, 0], "LegR": [.14, .66, 0], "LegL": [-.14, .66, 0],
                       "Head": [0, 1.46, 0], "Torso": [0, .62, 0], "HandGrip": [.40, .62, .05]},
            "anchors": {"swordTip": [0, 1.30, 0], "shieldFront": [-.52, 1.02, .31], "halo": [0, 2.16, 0]},
            "note": "windup: sword raised high behind the head; shield on ArmL side (-X) faces the target"}
    return P, meta


# ---------------------------------------------------------------- dark knight


def dark_knight():
    k = "DarkKnight"
    P = {}
    for s, n in ((1, "LegR"), (-1, "LegL")):
        o = _o(k, n)
        x = s * .17
        o.add("mon_ash_dark", taper_rod((x, .68, 0), (x * 1.25, .40, .22), .20, .17))
        o.add("mon_ash_dark", taper_rod((x * 1.25, .40, .22), (x, .12, -.02), .17, .13))
        o.add("mon_steel", box(x * 1.25, .42, .32, .15, .13, .10))
        o.add("mon_steel", box(x, .05, .09, .18, .10, .32))
        o.add("mon_steel", spike((x, .06, .24), (x, .06, .40), .10))
        P[n] = o
    piv = (0, .66, 0)
    lean = 24
    t = _o(k, "Torso")
    t.add("mon_ash_dark", _pitch(frustum(0, .62, 0, .28, .20, .74, .34, .70), lean, piv))                 # narrow waist, broad shoulders
    t.add("mon_steel", _pitch(frustum(0, .98, .02, .56, .30, .70, .34, .36), lean, piv))
    t.add("mon_dark_faded", _pitch(taper_rod((-.22, 1.24, .20), (.24, .92, .20), .07, .07), lean, piv))   # the slash of old violet
    t.add("mon_crack", _pitch(box(.16, 1.12, .18, .02, .22, .01), lean, piv))
    for s in (-1, 1):                                                                                      # barbs raking back off the shoulders
        t.add("mon_steel", _pitch(box(s * .42, 1.28, -.02, .24, .12, .26), lean, piv))
        t.add("mon_steel", _pitch(spike((s * .46, 1.30, -.06), (s * .74, 1.46, -.46), .12), lean, piv))
        t.add("mon_steel", _pitch(spike((s * .38, 1.34, -.10), (s * .52, 1.64, -.40), .09), lean, piv))
    P["Torso"] = t
    hd = _o(k, "Head")
    hd.add("mon_steel", sphere(0, 1.30, .40, .20, .20, .22, seg=7, rings=3))
    hd.add("mon_ash_dark", box(0, 1.22, .50, .22, .12, .10))
    hd.add("mon_dark_faded", box(.07, 1.33, .60, .06, .025, .02) + box(-.07, 1.33, .60, .06, .025, .02))
    for s in (-1, 1):                                                                                      # horns sweeping back
        hd.add("mon_steel", taper_rod((s * .14, 1.40, .38), (s * .34, 1.58, .16), .08, .06) +
               taper_rod((s * .34, 1.58, .16), (s * .28, 1.66, -.18), .06, 0.0))
    P["Head"] = hd
    for s, n in ((1, "ArmR"), (-1, "ArmL")):
        o = _o(k, n)
        o.add("mon_ash_dark", taper_rod((s * .42, 1.22, .06), (s * .38, .64, .32), .16, .11))
        o.add("mon_steel", taper_rod((s * .40, .92, .20), (s * .38, .66, .32), .14, .12))
        o.add("mon_ash_dark", box(s * .38, .58, .34, .11, .12, .11))
        P[n] = o
    for s, n in ((1, "BladeR"), (-1, "BladeL")):                                                           # a curved blade in each hand
        b = _o(k, n)
        b.add("mon_leather", taper_rod((0, -.12, 0), (0, .08, 0), .05, .05, 6))
        b.add("mon_steel", box(0, .09, 0, .20, .05, .07))
        b.add("mon_steel", taper_rod((0, .10, 0), (0, .58, .08), .09, .08) +
              taper_rod((0, .58, .08), (0, .98, .28), .08, 0.0))
        b.add("mon_dark_faded", taper_rod((0, .12, .045), (0, .56, .12), .02, .02))
        P[n] = b
    meta = {"heightMetres": 1.60, "alignment": "Dark", "role": "melee, charges",
            "joints": {"ArmR": [.42, 1.20, .06], "ArmL": [-.42, 1.20, .06], "LegR": [.17, .68, 0], "LegL": [-.17, .68, 0],
                       "Head": [0, 1.20, .30], "Torso": [0, .66, 0],
                       "HandGripR": [.38, .56, .34], "HandGripL": [-.38, .56, .34]},
            "anchors": {"bladeTipR": [0, .98, .28], "bladeTipL": [0, .98, .28]},
            "note": "always hunched; Blade pieces have their origin at the grip, place at HandGripR/L. In a charge: lean the Torso/Head further forward and trail the blades"}
    return P, meta


# ---------------------------------------------------------------- light mage


def light_mage():
    k = "LightMage"
    P = {}
    rb = _o(k, "Robe")
    rb.add("mon_cloth", frustum(0, 0, 0, 1.00, .92, .46, .36, 1.08, sides=6))
    rb.add("mon_light_faded", frustum(0, .02, 0, 1.01, .93, .99, .91, .05, sides=6))
    rb.add("mon_crack", box(-.18, .50, .28, .02, .50, .01))
    P["Robe"] = rb
    t = _o(k, "Torso")
    t.add("mon_ash", frustum(0, 1.04, 0, .46, .32, .60, .34, .52))
    t.add("mon_light_faded", rotate(box(0, 1.34, .175, .12, .12, .02), 0, 0, 45, (0, 1.34, .175)))
    t.add("mon_ash_dark", frustum(0, 1.0, 0, .50, .36, .46, .32, .08, sides=6))
    for s in (-1, 1):                                                                                      # pauldrons swept up and out like folded wings
        for tip in ((s * .56, 1.98, -.06), (s * .74, 1.80, -.06), (s * .84, 1.58, -.04)):
            t.add("mon_steel", taper_rod((s * .34, 1.50, -.02), tip, .13, 0.0))
    P["Torso"] = t
    h = _o(k, "Head")
    h.add("mon_cloth", frustum(0, 1.54, 0, .46, .42, .30, .28, .16, sides=6))
    h.add("mon_cloth", cone(0, 1.66, 0, .27, .70, 6))                                                      # tall pointed hood
    h.add("mon_crack", box(0, 1.74, .20, .24, .26, .05))
    h.add("mon_light_faded", box(.06, 1.76, .235, .035, .035, .02) + box(-.06, 1.76, .235, .035, .035, .02))
    P["Head"] = h
    for s, n in ((1, "ArmR"), (-1, "ArmL")):
        o = _o(k, n)
        o.add("mon_cloth", taper_rod((s * .38, 1.42, 0), (s * .32, .98, .24), .16, .22))
        o.add("mon_ash", box(s * .32, .92, .26, .10, .10, .10))
        P[n] = o
    st = _o(k, "Staff")           # far hand, grip at the origin
    st.add("mon_steel", taper_rod((0, -.95, 0), (0, 1.15, 0), .05, .04, 6))
    st.add("mon_light_faded", sphere(0, 1.32, 0, .14, .14, .14, seg=6, rings=3))                          # the orb that swells as it chants
    for i in range(4):
        a = i * math.pi / 2 + math.pi / 4
        st.add("mon_steel", taper_rod((0, 1.12, 0), (.14 * math.sin(a), 1.40, .14 * math.cos(a)), .04, .02))
    P["Staff"] = st
    meta = {"heightMetres": 2.05, "alignment": "Light", "role": "ranged, stands and chants",
            "joints": {"ArmR": [.38, 1.42, 0], "ArmL": [-.38, 1.42, 0], "Head": [0, 1.52, 0], "Torso": [0, 1.0, 0],
                       "HandGrip": [.32, .94, .26]},
            "anchors": {"orb": [0, 1.32, 0], "castOrigin": [0, 1.32, 0]},
            "note": "no legs: it glides, the robe hides any stride. The staff tips forward and the orb swells when it casts"}
    return P, meta


# ---------------------------------------------------------------- dark mage


FLOAT = .30


def dark_mage():
    k = "DarkMage"
    P = {}
    c = _o(k, "Cloak")
    c.add("mon_cloth", frustum(0, FLOAT + .55, 0, .86, .62, .36, .30, .70, sides=6))                      # narrow at the shoulders, flaring as it falls
    c.add("mon_crack", box(.14, FLOAT + .95, .24, .02, .30, .01))
    P["Cloak"] = c
    hem = _o(k, "Hem")                                                                                      # ragged strips below the cloak
    for i, (x, z) in enumerate(((-.36, .10), (-.22, .22), (-.06, .26), (.10, .24), (.26, .16), (.38, .02),
                                (.28, -.20), (.06, -.28), (-.18, -.24), (-.34, -.12))):
        hem.add("mon_cloth", frustum(x * .9, FLOAT - .12 - (i % 3) * .08, z * .9, .02, .02, .20, .08, .72 + (i % 3) * .08))
    P["Hem"] = hem
    t = _o(k, "Torso")
    t.add("mon_ash_dark", frustum(0, FLOAT + 1.0, 0, .34, .26, .46, .28, .46))
    t.add("mon_dark_faded", taper_rod((-.12, FLOAT + 1.38, .15), (.14, FLOAT + 1.04, .15), .045, .045))
    P["Torso"] = t
    h = _o(k, "Head")
    h.add("mon_cloth", sphere(0, FLOAT + 1.62, .06, .31, .29, .31, seg=8, rings=4, th1=math.radians(130), ph0=.8, ph1=2 * math.pi - .8))
    h.add("mon_cloth", sphere(0, FLOAT + 1.62, .06, .31, .29, .31, seg=8, rings=2, th1=math.radians(78)))    # a low hood pushed forward
    h.add("mon_crack", sphere(0, FLOAT + 1.60, .08, .24, .24, .24, seg=7, rings=3))
    h.add("mon_dark_faded", box(.08, FLOAT + 1.62, .30, .06, .03, .02) + box(-.08, FLOAT + 1.62, .30, .06, .03, .02))
    P["Head"] = h
    for s, n in ((1, "ArmR"), (-1, "ArmL")):                                                               # hands held out in front
        o = _o(k, n)
        o.add("mon_cloth", taper_rod((s * .24, FLOAT + 1.36, 0), (s * .15, FLOAT + 1.08, .50), .14, .09))
        o.add("mon_ash", box(s * .15, FLOAT + 1.06, .54, .09, .09, .09))
        for j in (-1, 0, 1):
            o.add("mon_ash_dark", spike((s * .15 + j * .03, FLOAT + 1.04, .58), (s * .15 + j * .05, FLOAT + 1.02, .70), .03))
        P[n] = o
    orb = _o(k, "Orb")            # between its hands, origin at the middle of the orb
    orb.add("mon_dark_faded", sphere(0, 0, 0, .10, .10, .10, seg=6, rings=3))
    for i in range(5):
        a = 2 * math.pi * i / 5
        orb.add("mon_dark_faded", gem(.20 * math.sin(a), .06 * (i % 2) - .03, .20 * math.cos(a), .025, .05, .025))
    P["Orb"] = orb
    meta = {"heightMetres": 1.90, "floatHeight": FLOAT, "alignment": "Dark", "role": "ranged, circles while casting",
            "joints": {"ArmR": [.24, FLOAT + 1.36, 0], "ArmL": [-.24, FLOAT + 1.36, 0], "Head": [0, FLOAT + 1.38, 0],
                       "Torso": [0, FLOAT + 1.0, 0], "Orb": [0, FLOAT + 1.08, .56]},
            "anchors": {"orb": [0, FLOAT + 1.08, .56], "castOrigin": [0, FLOAT + 1.08, .56]},
            "note": "hangs 0.3 m off the ground (draw a smaller, fainter shadow); the Orb piece sits between the hands and swells as it casts"}
    return P, meta


def build_all():
    """({file: [Obj]}, {kind: meta})"""
    lib, meta = {}, {}
    for kind, fn in zip(KINDS, (light_knight, dark_knight, light_mage, dark_mage)):
        parts, m = fn()
        lib["Monster_%s" % kind] = list(parts.values())
        m["parts"] = [o.name for o in parts.values()]
        meta[kind] = m
    return lib, meta
