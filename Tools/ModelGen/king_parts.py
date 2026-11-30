"""The two kings, and what their duels put on the floor.

Lucius, the king of light: tall, straight, pale plate and a white mantle, a
sun still burning on his breast, a whole bright halo, a long spear.
Noctis, the king of dark: lean and sharp, black plate barbed at the shoulder, a
crown of black spikes, violet eyes that give off no light, a curved blade.

Colours follow Palette.h (kLuciusArmor/Mantle, kNoctisArmor/Mantle). Same
conventions as the other models: Y up, +Z forward, "R" = +X (the weapon hand),
origin between the feet, weapons' origin at the grip. Legs are split at the
knee so a yielding king can go down on one knee.
"""
import math
from lowpoly import *

KINGS = ["Lucius", "Noctis"]


def _o(name, part):
    return Obj("Boss_%s_%s" % (name, part))


# ---------------------------------------------------------------- Lucius


def lucius():
    n = "Lucius"
    P = []
    for s, side in ((1, "R"), (-1, "L")):
        x = s * .17
        shin = _o(n, "Shin" + side)
        shin.add("luc_armor", frustum(x, .08, 0, .17, .19, .22, .24, .44))
        shin.add("luc_gold", frustum(x, .30, .0, .205, .225, .21, .23, .025))
        shin.add("luc_steel", box(x, .06, .08, .22, .12, .34))
        shin.add("luc_steel", spike((x, .50, .10), (x, .66, .15), .17))
        thigh = _o(n, "Thigh" + side)
        thigh.add("luc_armor", frustum(x, .50, 0, .20, .22, .25, .26, .44))
        P += [thigh, shin]

    sk = _o(n, "Skirt")
    sk.add("luc_armor", frustum(0, .78, 0, .72, .56, .48, .36, .28, sides=8, rot=math.pi / 8))
    for x, z, w, d in ((0, .27, .24, .05), (-.30, .16, .20, .05), (.30, .16, .20, .05), (0, -.27, .24, .05)):
        sk.add("luc_steel", frustum(x, .58, z, w * .55, d, w, d, .34))
        sk.add("luc_gold", frustum(x, .58, z + (.004 if z > 0 else -.004), w * .55, d + .01, w * .60, d + .01, .035))
    sk.add("luc_gold", frustum(0, 1.03, 0, .52, .40, .52, .40, .06, sides=8, rot=math.pi / 8))
    P.append(sk)

    t = _o(n, "Torso")
    t.add("luc_armor", frustum(0, 1.06, 0, .46, .34, .74, .44, .66))                               # a tall breastplate flaring to the shoulders
    t.add("luc_steel", frustum(0, 1.38, .02, .50, .40, .66, .46, .30))
    t.add("luc_gold", taper_rod((-.34, 1.68, .235), (0, 1.40, .245), .035, .035) +
          taper_rod((0, 1.40, .245), (.34, 1.68, .235), .035, .035))
    t.add("luc_steel", frustum(0, 1.70, 0, .40, .34, .28, .26, .14, sides=8, rot=math.pi / 8))      # gorget
    t.add("luc_gold", frustum(0, 1.82, 0, .30, .28, .32, .30, .035, sides=8, rot=math.pi / 8))
    P.append(t)

    sun = _o(n, "Sun")                                                                              # a sun on his breast, still burning
    sun.add("luc_gold", rotate(box(0, 1.50, .262, .15, .15, .03), 0, 0, 45, (0, 1.50, .262)))
    for i in range(8):
        a = i * math.pi / 4
        sun.add("luc_gold", spike((.10 * math.cos(a), 1.50 + .10 * math.sin(a), .256),
                                  ((.25 if i % 2 == 0 else .19) * math.cos(a), 1.50 + (.25 if i % 2 == 0 else .19) * math.sin(a), .245), .05))
    P.append(sun)

    for s, side in ((1, "R"), (-1, "L")):
        a = _o(n, "Arm" + side)
        x = s * .50
        a.add("luc_steel", sphere(s * .49, 1.66, 0, .27, .20, .27, seg=8, rings=3, th1=math.radians(100)))      # great rounded pauldrons
        a.add("luc_gold", rod_ring(s * .49, 1.63, 0, .265, .035, 8))
        a.add("luc_steel", sphere(s * .56, 1.56, 0, .19, .13, .21, seg=8, rings=2, th1=math.radians(95)))
        a.add("luc_gold", spike((s * .55, 1.80, 0), (s * .78, 2.08, -.04), .10))
        a.add("luc_armor", frustum(x, 1.02, 0, .12, .13, .17, .18, .60))
        a.add("luc_steel", frustum(x, .94, 0, .17, .18, .20, .21, .30))
        a.add("luc_gold", frustum(x, 1.20, 0, .215, .225, .22, .23, .03))
        a.add("luc_steel", box(x, .89, .0, .13, .14, .13))
        P.append(a)

    h = _o(n, "Head")                                                                               # bare-faced, white-haired
    h.add("luc_face", cylinder(0, 1.80, 0, .08, .12, 8))
    h.add("luc_face", sphere(0, 2.04, 0, .19, .22, .19, seg=8, rings=4))
    h.add("luc_hair", sphere(0, 2.07, -.015, .215, .23, .215, seg=8, rings=3, th1=math.radians(68)))
    h.add("luc_hair", sphere(0, 2.07, -.015, .215, .23, .215, seg=6, rings=2, th0=math.radians(68), th1=math.radians(120),
                             ph0=math.pi - 2.1, ph1=math.pi + 2.1))
    h.add("luc_hair", frustum(0, 1.68, -.20, .30, .10, .38, .12, .40))
    h.add("luc_hair", frustum(0, 1.80, .12, .06, .05, .18, .10, .13))                               # short beard
    for s in (-1, 1):
        h.add("luc_eye", box(s * .07, 2.05, .178, .055, .022, .02))
        h.add("luc_hair", rotate(box(s * .075, 2.095, .180, .09, .025, .02), 0, 0, s * 12, (s * .075, 2.095, .180)))
    h.add("luc_face", box(0, 1.99, .19, .035, .07, .04))
    P.append(h)

    crown = _o(n, "Crown")
    crown.add("luc_gold", rod_ring(0, 2.19, 0, .185, .045, 10))
    for i in range(7):
        a = 2 * math.pi * i / 7
        tall = .24 if i == 0 else .15
        p = (.185 * math.sin(a), 2.19, .185 * math.cos(a))
        crown.add("luc_gold", spike(p, (p[0] * 1.2, 2.19 + tall, p[2] * 1.2), .06))
    crown.add("luc_gem", gem(0, 2.23, .20, .035, .055, .025))
    P.append(crown)

    halo = _o(n, "Halo")                                                                            # whole and bright
    halo.add("luc_gold", rod_ring(0, 2.56, -.02, .42, .055, 20))
    halo.add("luc_gold", rod_ring(0, 2.56, -.02, .31, .025, 16))
    for i in range(12):
        a = 2 * math.pi * i / 12
        r = .62 if i % 2 == 0 else .52
        halo.add("luc_gold", spike((.44 * math.sin(a), 2.56, .44 * math.cos(a) - .02), (r * math.sin(a), 2.56, r * math.cos(a) - .02), .055))
    P.append(halo)

    m = _o(n, "Mantle")                                                                             # falling behind him to the ground
    m.add("luc_mantle", frustum(0, .06, -.46, 1.30, .10, .86, .12, 1.64, dz=.20))
    m.add("luc_mantle_shade", frustum(0, .06, -.50, .50, .06, .30, .08, 1.50, dz=.18))
    m.add("luc_gold", frustum(0, .06, -.46, 1.32, .12, 1.29, .12, .07))
    for s in (-1, 1):
        m.add("luc_mantle", taper_rod((s * .42, 1.74, -.22), (s * .70, .08, -.44), .14, .16))
        m.add("luc_gold", sphere(s * .34, 1.74, -.20, .08, .08, .08, seg=6, rings=3))
    P.append(m)

    sp = _o(n, "Spear")                                                                             # grip at the origin
    sp.add("luc_steel", taper_rod((0, -.92, 0), (0, 1.55, 0), .055, .05, 6))
    sp.add("luc_gold", frustum(0, 1.45, 0, .11, .11, .09, .09, .10, sides=8))
    sp.add("luc_gold", taper_rod((0, 1.55, 0), (0, 1.78, 0), .07, .20) + taper_rod((0, 1.78, 0), (0, 2.16, 0), .20, 0.0))
    for s in (-1, 1):
        sp.add("luc_gold", taper_rod((s * .04, 1.55, 0), (s * .22, 1.72, 0), .05, .04) +
               taper_rod((s * .22, 1.72, 0), (s * .19, 1.98, 0), .04, 0.0))
    sp.add("luc_gold", spike((0, -.92, 0), (0, -1.06, 0), .08))
    P.append(sp)

    meta = {"heightMetres": 2.62, "origin": "Light", "role": "ranged: spear volleys, judgment, sanctuary",
            "joints": {"ArmR": [.50, 1.66, 0], "ArmL": [-.50, 1.66, 0], "ThighR": [.17, .94, 0], "ThighL": [-.17, .94, 0],
                       "ShinR": [.17, .50, 0], "ShinL": [-.17, .50, 0], "Head": [0, 1.84, 0], "Torso": [0, 1.06, 0],
                       "Mantle": [0, 1.70, -.26], "HandGrip": [.50, .89, .04]},
            "anchors": {"spearTip": [0, 2.16, 0], "halo": [0, 2.56, 0], "sun": [0, 1.50, .27]},
            "pose": {"kneel": "lower everything above the knees about 0.4 m, fold ThighL/ShinL back, bow Head, plant the spear",
                     "volley": "spear drawn back level", "judgment": "spear raised to the sky"}}
    return P, meta


# ---------------------------------------------------------------- Noctis


def noctis():
    n = "Noctis"
    P = []
    for s, side in ((1, "R"), (-1, "L")):                  # thin legs, set wide and bent
        hip, knee, foot = (s * .13, .88, 0), (s * .24, .50, .13), (s * .26, .12, -.02)
        thigh = _o(n, "Thigh" + side)
        thigh.add("noct_armor", taper_rod(hip, knee, .17, .13))
        shin = _o(n, "Shin" + side)
        shin.add("noct_armor", taper_rod(knee, foot, .14, .10))
        shin.add("noct_armor_light", spike((knee[0], .52, knee[2] + .04), (knee[0] + s * .04, .74, knee[2] + .16), .10))
        shin.add("noct_armor_light", taper_rod((knee[0], .44, knee[2] + .06), (foot[0], .16, foot[2] + .05), .08, .07))
        shin.add("noct_armor", box(foot[0], .06, .05, .16, .12, .28))
        shin.add("noct_armor_light", spike((foot[0], .05, .17), (foot[0], .04, .42), .10))
        P += [thigh, shin]

    t = _o(n, "Torso")                                     # narrow at the waist, broad and hard at the shoulder
    t.add("noct_armor", frustum(0, .84, 0, .30, .22, .24, .19, .14))
    t.add("noct_armor", frustum(0, .98, 0, .24, .20, .70, .36, .56))
    t.add("noct_armor_light", frustum(0, 1.26, .03, .36, .30, .58, .36, .24))
    for s in (-1, 1):
        t.add("noct_violet", taper_rod((s * .27, 1.50, .222), (0, 1.14, .20), .028, .018))
    t.add("noct_violet", gem(0, 1.35, .235, .05, .09, .025))
    t.add("noct_armor_light", frustum(0, 1.53, 0, .34, .28, .24, .22, .10, sides=6))
    for x, z in ((-.12, .13), (.12, .13), (0, -.14), (-.15, -.08), (.15, -.08)):   # ragged tassets
        t.add("noct_mantle", frustum(x, .52 + abs(x) * .5, z, .01, .02, .16, .04, .46 - abs(x) * .5))
    P.append(t)

    for s, side in ((1, "R"), (-1, "L")):
        a = _o(n, "Arm" + side)
        a.add("noct_armor_light", rotate(box(s * .46, 1.52, 0, .30, .12, .30), 0, 0, -s * 18, (s * .46, 1.52, 0)))     # barbed pauldrons
        a.add("noct_armor_light", rotate(box(s * .54, 1.43, 0, .22, .07, .26), 0, 0, -s * 24, (s * .54, 1.43, 0)))
        a.add("noct_armor_light", spike((s * .50, 1.54, -.02), (s * .86, 1.98, -.14), .13))
        a.add("noct_armor_light", spike((s * .42, 1.56, .08), (s * .60, 1.82, .14), .08))
        a.add("noct_armor_light", spike((s * .58, 1.50, -.08), (s * .90, 1.62, -.34), .08))
        a.add("noct_armor", taper_rod((s * .44, 1.46, 0), (s * .52, 1.14, -.02), .13, .10))
        a.add("noct_armor", taper_rod((s * .52, 1.14, -.02), (s * .50, .80, .12), .11, .09))
        a.add("noct_armor_light", spike((s * .52, 1.14, -.05), (s * .64, 1.20, -.24), .07))
        a.add("noct_armor_light", box(s * .50, .76, .13, .11, .12, .11))
        for j in (-1, 0, 1):
            a.add("noct_armor_light", spike((s * .50 + j * .035, .72, .16), (s * .50 + j * .055, .62, .22), .03))
        P.append(a)

    h = _o(n, "Head")                                      # a narrow helm over a shadowed face
    h.add("noct_face", frustum(0, 1.62, .02, .16, .18, .24, .24, .18, sides=6))
    h.add("noct_armor", frustum(0, 1.76, .01, .30, .30, .22, .24, .22, sides=6))
    h.add("noct_armor_light", taper_rod((0, 1.98, .10), (0, 1.78, .165), .035, .028))
    for s in (-1, 1):
        h.add("noct_armor", taper_rod((s * .13, 1.80, .08), (s * .07, 1.60, .13), .07, .02))
        h.add("noct_violet", rotate(box(s * .062, 1.765, .165, .075, .024, .02), 0, 0, s * 16, (s * .062, 1.765, .165)))   # eyes: no light
    P.append(h)

    crown = _o(n, "Crown")                                 # black spikes
    for i in (-2, -1, 0, 1, 2):
        tall = {0: .40, 1: .30, 2: .19}[abs(i)]
        crown.add("noct_armor_light", spike((i * .068, 1.95, .06 - abs(i) * .025), (i * .12, 1.95 + tall, .02 - abs(i) * .05), .06))
    for i in (-1, 0, 1):
        crown.add("noct_armor_light", spike((i * .09, 1.93, -.10), (i * .16, 2.10 - abs(i) * .03, -.24), .055))
    crown.add("noct_violet", gem(0, 1.975, .135, .028, .05, .02))
    P.append(crown)

    m = _o(n, "Mantle")                                    # long and ragged behind him
    m.add("noct_mantle", frustum(0, .66, -.40, .96, .08, .66, .10, .90, dz=.18))
    for i, x in enumerate((-.40, -.24, -.08, .08, .24, .40)):
        drop = (.62, .44, .56, .64, .40, .52)[i]
        m.add("noct_mantle" if i % 2 == 0 else "noct_armor", frustum(x, .68 - drop, -.40, .01, .02, .19, .07, drop))
    for s in (-1, 1):
        m.add("noct_mantle", taper_rod((s * .30, 1.56, -.18), (s * .66, .46, -.46), .13, .09))
        m.add("noct_mantle", spike((s * .20, 1.50, -.20), (s * .34, 2.00, -.40), .16))          # high collar
    P.append(m)

    b = _o(n, "Blade")                                     # the curved blade, grip at the origin
    b.add("noct_armor", taper_rod((0, -.18, 0), (0, .12, 0), .06, .06, 6))
    b.add("noct_armor_light", box(0, .13, 0, .26, .06, .09))
    b.add("noct_armor_light", spike((-.12, .14, 0), (-.24, .30, -.04), .05))
    b.add("noct_edge", taper_rod((0, .15, 0), (0, .75, .08), .12, .11) + taper_rod((0, .75, .08), (0, 1.28, .40), .11, 0.0))
    b.add("noct_violet", taper_rod((0, .18, .068), (0, .74, .145), .022, .022) + taper_rod((0, .74, .145), (0, 1.14, .36), .022, .008))
    b.add("noct_violet", gem(0, -.21, 0, .045, .06, .045))
    P.append(b)

    orb = _o(n, "CastOrb")                                 # the darkness cupped in his off hand
    orb.add("noct_orb", gem(0, 0, 0, .09, .14, .09))
    for i in range(6):
        a = 2 * math.pi * i / 6
        orb.add("noct_orb", gem(.22 * math.sin(a), .05 * (i % 2), .22 * math.cos(a), .025, .05, .025))
    P.append(orb)

    meta = {"heightMetres": 2.35, "origin": "Dark", "role": "melee: counter stance, cut, lunge, snares, shades",
            "joints": {"ArmR": [.44, 1.46, 0], "ArmL": [-.44, 1.46, 0], "ThighR": [.13, .88, 0], "ThighL": [-.13, .88, 0],
                       "ShinR": [.24, .50, .13], "ShinL": [-.24, .50, .13], "Head": [0, 1.62, 0], "Torso": [0, .86, 0],
                       "Mantle": [0, 1.55, -.22], "HandGrip": [.50, .76, .15], "CastOrb": [-.62, 1.60, .10]},
            "anchors": {"bladeTip": [0, 1.28, .40]},
            "likeness": "the shadow-count likeness is this same model drawn with no shadow under it",
            "pose": {"counter": "blade held level across him, crouched", "casting": "off hand raised, show CastOrb",
                     "kneel": "lower about 0.4 m, bow Head, lay the blade on the ground"}}
    return P, meta


# ---------------------------------------------------------------- what the duels put down


def witness_lamp():
    o = Obj("Boss_WitnessLamp")
    y = 46 / 31.35                      # WitnessLampActor: kHang
    o.add("luc_gold", gem(0, y, 0, .15, .27, .15))
    o.add("luc_lamp_metal", box(0, y + .30, 0, .17, .10, .17))
    o.add("luc_lamp_metal", box(0, y - .29, 0, .10, .05, .10))
    o.add("luc_lamp_metal", rod_ring(0, y + .42, 0, .08, .025, 8, "xy"))
    for i in range(4):
        a = math.pi / 4 + i * math.pi / 2
        o.add("luc_lamp_metal", taper_rod((.07 * math.sin(a), y + .27, .07 * math.cos(a)),
                                          (.20 * math.sin(a), y, .20 * math.cos(a)), .025, .025) +
              taper_rod((.20 * math.sin(a), y, .20 * math.cos(a)), (.05 * math.sin(a), y - .27, .05 * math.cos(a)), .025, .025))
    return [o], {"hangHeight": round(y, 2), "note": "the countdown ring under it is drawn by the game"}


def snare():
    o = Obj("Boss_Snare")
    r = 1.1 * 1.25                      # Tuning::Noctis::kSnareRadius tiles
    o.add("noct_mantle", rod_ring(0, .03, 0, r, .05, 24))
    o.add("noct_mantle", rod_ring(0, .03, 0, r * .45, .04, 12))
    for i in range(10):
        a = 2 * math.pi * i / 10
        o.add("noct_violet", spike((r * math.sin(a), .02, r * math.cos(a)), (r * .74 * math.sin(a), .36, r * .74 * math.cos(a)), .13))
    for i in range(5):
        a = 2 * math.pi * i / 5 + .3
        o.add("noct_mantle", taper_rod((r * .45 * math.sin(a), .03, r * .45 * math.cos(a)),
                                       (r * math.sin(a + .5), .03, r * math.cos(a + .5)), .045, .02))
    return [o], {"radiusMetres": round(r, 3), "note": "hidden while armed (draw faint); rise the thorns as it springs"}


def shade():
    """His own lean outline, all of it shadow."""
    body = Obj("Boss_Shade_Body")
    for s in (-1, 1):
        body.add("shade", taper_rod((s * .10, .62, 0), (s * .17, 0, 0), .15, .08))
    body.add("shade", frustum(0, .60, 0, .30, .22, .60, .30, .76))
    body.add("shade", frustum(0, 1.36, .03, .24, .24, .14, .16, .34, sides=6))
    for i in (-1, 0, 1):
        body.add("shade", spike((i * .06, 1.66, .02), (i * .13, 1.94 - abs(i) * .08, -.04), .06))
    for s in (-1, 1):
        body.add("shade", taper_rod((s * .26, 1.30, 0), (s * .42, .74, .10), .12, .05))
        body.add("shade", spike((s * .28, 1.34, -.02), (s * .56, 1.62, -.14), .12))
    for x in (-.18, .02, .20):
        body.add("shade", spike((x, .80, -.14), (x * 1.6, .06, -.40), .18))
    eyes = Obj("Boss_Shade_Eyes")
    for s in (-1, 1):
        eyes.add("noct_violet", box(s * .045, 1.53, .15, .05, .022, .02))
    blade = Obj("Boss_Shade_Blade")                      # grip at the origin
    blade.add("shade_edge", taper_rod((0, -.08, 0), (0, .55, .06), .08, .07) + taper_rod((0, .55, .06), (0, .95, .28), .07, 0.0))
    return [body, eyes, blade], {"heightMetres": 1.94, "joints": {"HandGrip": [.42, .74, .12]},
                                 "note": "rises out of and sinks into the ground: move in Y"}


def build_all():
    """({file: [Obj]}, meta)"""
    lib, meta = {}, {}
    for name, fn in (("Lucius", lucius), ("Noctis", noctis), ("WitnessLamp", witness_lamp), ("Snare", snare), ("Shade", shade)):
        lib["Boss_%s" % name], meta[name] = fn()
    return lib, meta
