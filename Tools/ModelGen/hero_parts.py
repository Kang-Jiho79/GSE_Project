"""The protagonist: a hooded assassin, his three forms' weapons and auras.

Same rig as the NPCs (1.8 m, three heads tall, origin between the feet, +Z
forward, "R" = the +X side - the hand that holds the form's weapon, the gold
eye, the light half of the hem), so the same walk and swing code can drive it.

  Hero_Body.obj   Hood (shadowed face behind a mask: a slit with two eyes),
                  Scarf, Torso, Cloak, CloakHemDark (-X tatters), CloakHemLight
                  (+X tatters), ArmL (spiked pauldron), ArmR, LegL, LegR
  Hero_Forms.obj  per form a weapon (origin = the grip, like NPC props) and an
                  aura set round the feet / body

All black cloth and dark steel; only the eyes and the hem tatters glow.
"""
import math
from lowpoly import *

FORMS = ["Light", "Dark", "Ash"]
BODY_PARTS = ["Hood", "Scarf", "Torso", "Cloak", "CloakHemDark", "CloakHemLight", "ArmL", "ArmR", "LegL", "LegR"]

SH_X, LEG_X = .26, .10
JOINTS = {
    "Hood": (0.0, 1.14, 0.0),
    "Scarf": (0.0, 1.12, -0.05),          # streams back from the neck
    "Torso": (0.0, 0.60, 0.0),
    "Cloak": (0.0, 1.12, -0.12),          # swings from the shoulders
    "CloakHemDark": (0.0, 1.12, -0.12),
    "CloakHemLight": (0.0, 1.12, -0.12),
    "ArmR": (SH_X, 1.10, 0.0),
    "ArmL": (-SH_X, 1.10, 0.0),
    "LegR": (LEG_X, 0.62, 0.0),
    "LegL": (-LEG_X, 0.62, 0.0),
    "HandGrip": (SH_X, 0.54, 0.02),
}


def _tilt(faces, cx, cy, cz, rz):
    return rotate(faces, 0, 0, rz, (cx, cy, cz))


def hood():
    """Hood down over the brow, a mask up to the eyes: only a slit of shadow
    with two eyes - gold on +X, violet on -X - shows."""
    h = Obj("Hero_Hood")
    r = (.36, .38, .35)
    h.add("hero_cloak", sphere(0, 1.50, 0, *r, seg=8, rings=3, th1=math.radians(82)))                       # crown and brow
    h.add("hero_cloak", sphere(0, 1.50, 0, *r, seg=8, rings=2, th0=math.radians(82), th1=math.radians(125),
                               ph0=.55, ph1=2 * math.pi - .55))                                           # cheeks and nape
    h.add("hero_cloak_shade", frustum(0, 1.06, 0, .52, .42, .36, .30, .22, sides=6))                       # cowl round the neck
    h.add("hero_cloak", taper_rod((0, 1.68, -.22), (0, 1.62, -.52), .22, .15) +
          taper_rod((0, 1.62, -.52), (0, 1.40, -.85), .15, 0.0))                                         # long tail swept behind
    h.add("hero_hood_shadow", sphere(0, 1.50, .02, .30, .31, .29, seg=8, rings=4))
    h.add("hero_cloak_shade", sphere(0, 1.50, .02, .325, .335, .315, seg=8, rings=3, th0=math.radians(100),
                                     th1=math.radians(142), ph0=-1.15, ph1=1.15))                         # mask: nose, mouth, chin
    h.add("hero_steel", box(0, 1.37, .31, .03, .12, .03))                                                 # a seam down the mask
    zf = .02 + .30 * math.sqrt(max(1 - (.09 / .30) ** 2 - (.015 / .31) ** 2, 0))
    h.add("hero_eye_gold", _tilt(box(.09, 1.515, zf, .085, .028, .03), .09, 1.515, zf, -14))
    h.add("hero_eye_violet", _tilt(box(-.09, 1.515, zf, .085, .028, .03), -.09, 1.515, zf, 14))
    return h


def scarf():
    o = Obj("Hero_Scarf")
    pts = [(.0, 1.10, .0), (.06, 1.06, -.22), (.0, .92, -.52), (-.08, .72, -.78), (.02, .50, -.98)]
    ws = [.13, .12, .11, .09, .0]
    for i in range(4):
        o.add("hero_cloak_shade", taper_rod(pts[i], pts[i + 1], ws[i], ws[i + 1]))
    o.add("hero_cloak_shade", frustum(0, 1.04, 0, .30, .26, .30, .26, .10, sides=6))
    return o


def torso():
    t = Obj("Hero_Torso")
    t.add("hero_tunic", frustum(0, .56, 0, .34, .24, .44, .24, .58))
    t.add("hero_strap", taper_rod((.19, 1.10, .125), (-.16, .70, .125), .055, .055))          # bandolier
    t.add("hero_steel", box(-.02, .88, .14, .06, .06, .02))
    t.add("hero_strap", box(0, .66, 0, .40, .07, .27))                                        # belt
    t.add("hero_steel", box(0, .66, .14, .07, .055, .02))
    for s in (-1, 1):                                                                         # a dagger at each hip, pouches
        t.add("hero_steel", taper_rod((s * .21, .63, -.02), (s * .25, .28, -.12), .055, .02))
        t.add("hero_strap", box(s * .21, .64, -.02, .07, .08, .09))
        t.add("hero_strap", box(s * .13, .60, .13, .09, .10, .05))
    t.add("hero_cloak_shade", frustum(0, 1.0, 0, .56, .38, .38, .28, .18, sides=6))           # gathered cloth at the shoulders
    return t


def arm(side):
    """side +1 = R (+X): a cloth wrap on the shoulder. side -1 = L: a spiked pauldron."""
    x = side * SH_X
    o = Obj("Hero_Arm%s" % ("R" if side > 0 else "L"))
    o.add("hero_tunic", frustum(x, .64, 0, .09, .10, .11, .12, .50))
    o.add("hero_steel", frustum(x, .58, 0, .115, .125, .12, .13, .22))
    o.add("hero_glove", box(x, .53, 0, .095, .12, .095))
    if side < 0:
        for i in range(3):
            c = (x - .02 - i * .01, 1.13 - i * .065, 0)
            o.add("hero_steel", _tilt(box(c[0], c[1], c[2], .24 - i * .02, .045, .21 - i * .02), c[0], c[1], c[2], 16))
        o.add("hero_steel", spike((x - .06, 1.15, 0), (x - .17, 1.42, -.02), .075))
        o.add("hero_steel", spike((x - .10, 1.12, .06), (x - .24, 1.28, .08), .05))
    else:
        o.add("hero_cloak_shade", frustum(x, 1.00, 0, .22, .22, .15, .15, .16))
        o.add("hero_steel", frustum(x + .02, 1.10, 0, .16, .16, .12, .12, .04, sides=6))
    return o


def leg(side):
    x = side * LEG_X
    o = Obj("Hero_Leg%s" % ("R" if side > 0 else "L"))
    o.add("hero_trousers", frustum(x, .16, 0, .12, .13, .15, .16, .46))
    o.add("hero_boot", frustum(x, 0, .02, .14, .24, .15, .20, .26))
    o.add("hero_boot", frustum(x, 0, .10, .13, .16, .06, .04, .08))
    o.add("hero_steel", box(x, .55, .09, .12, .10, .05))
    for y in (.20, .27):
        o.add("hero_strap", frustum(x, y, 0, .165, .175, .165, .175, .035))
    return o


def body():
    cloak = Obj("Hero_Cloak")
    cloak.add("hero_cloak", frustum(0, .56, -.19, .86, .08, .46, .12, .56))
    cloak.add("hero_cloak", frustum(0, .18, -.19, .02, .03, .17, .07, .40))                  # centre tatter
    for s in (-1, 1):
        cloak.add("hero_cloak_shade", taper_rod((s * .30, 1.08, -.10), (s * .46, .34, -.17), .10, .07))
    dark, light = Obj("Hero_CloakHemDark"), Obj("Hero_CloakHemLight")
    drops = {-.36: .40, -.24: .52, -.12: .38, .12: .44, .24: .56, .36: .34}
    for x, d in drops.items():
        (dark if x < 0 else light).add("hero_hem_dark" if x < 0 else "hero_hem_light",
                                       frustum(x, .56 - d, -.19, .02, .03, .17, .07, d))
    parts = {"Hood": hood(), "Scarf": scarf(), "Torso": torso(), "Cloak": cloak, "CloakHemDark": dark,
             "CloakHemLight": light, "ArmL": arm(-1), "ArmR": arm(1), "LegL": leg(-1), "LegR": leg(1)}
    return [parts[k] for k in BODY_PARTS]


# ---------------------------------------------------------------- forms


def light_weapon():
    """Shards of light circling the hand, an orb in it."""
    o = Obj("Hero_Light_Weapon")
    o.add("hero_shard", sphere(0, .02, 0, .07, .07, .07, seg=6, rings=3))
    for i in range(5):
        a = 2 * math.pi * i / 5
        o.add("hero_shard", gem(.27 * math.sin(a), .08 + (.05 if i % 2 else 0), .27 * math.cos(a), .035, .09, .035))
    return o


def dark_weapon():
    """A blade of shadow: heavy, jagged along the back, a violet edge."""
    o = Obj("Hero_Dark_Weapon")
    o.add("hero_haft", taper_rod((0, -.20, 0), (0, .10, 0), .05, .05, 6))
    o.add("hero_metal", box(0, .11, 0, .30, .06, .09))
    o.add("hero_blade_dark", frustum(0, .12, 0, .15, .05, .09, .035, 1.00))
    o.add("hero_blade_dark", frustum(0, 1.12, 0, .09, .035, 0, 0, .22))
    o.add("hero_blade_edge", frustum(.075, .14, 0, .03, .035, .02, .03, .95))
    for k in range(3):
        y = .4 + k * .3
        o.add("hero_blade_dark", spike((-.06, y, 0), (-.20, y + .12, 0), .06))
    o.add("hero_blade_edge", gem(0, -.22, 0, .04, .05, .04))
    return o


def ash_weapon():
    """The gray's scythe: a long haft and a blade curling forward and down."""
    o = Obj("Hero_Ash_Weapon")
    o.add("hero_haft", taper_rod((0, -.35, 0), (0, 1.55, 0), .05, .045, 6))
    o.add("hero_metal", frustum(0, 1.45, 0, .09, .09, .09, .09, .12, sides=6))
    o.add("hero_metal", spike((0, -.35, 0), (0, -.45, 0), .06))
    pts = []
    for i in range(6):
        t = i / 5
        pts.append((0, 1.58 + .26 * math.sin(t * math.pi * .9) - .30 * t * t, .85 * t))
    for i in range(5):
        w0, w1 = .11 * (1 - i / 5.5), .11 * (1 - (i + 1) / 5.5)
        o.add("hero_scythe_blade", taper_rod(pts[i], pts[i + 1], w0, max(w1, .01)))
    return o


def aura(form):
    o = Obj("Hero_Aura_%s" % form)
    if form == "Light":      # floating shards circling the chest
        for i in range(6):
            a = 2 * math.pi * i / 6
            o.add("hero_shard", gem(.55 * math.sin(a), .85 + (.18 if i % 2 else 0), .55 * math.cos(a), .04, .11, .04))
    elif form == "Dark":     # a ring of low thorns through the ground
        for i in range(8):
            a = 2 * math.pi * i / 8 + .2
            r = .55
            o.add("hero_aura_dark", spike((r * math.sin(a), 0, r * math.cos(a)),
                                          (r * 1.1 * math.sin(a), .30 + (.14 if i % 2 else 0), r * 1.1 * math.cos(a)), .10))
    else:                    # the gray: a cracked ring at the feet and drifting flakes
        for i in range(4):
            a0 = math.radians(i * 90 + 10)
            p0 = (.5 * math.sin(a0), .02, .5 * math.cos(a0))
            a1 = a0 + math.radians(55)
            p1 = (.5 * math.sin(a1), .02, .5 * math.cos(a1))
            o.add("hero_aura_ash", taper_rod(p0, p1, .05, .05))
        for i in range(5):
            a = 2 * math.pi * i / 5 + .5
            o.add("hero_aura_ash", gem(.62 * math.sin(a), .5 + .22 * (i % 3), .62 * math.cos(a), .035, .06, .035))
    return o


def forms():
    return [light_weapon(), dark_weapon(), ash_weapon()] + [aura(f) for f in FORMS]


def build_all():
    return {"Hero_Body": body(), "Hero_Forms": forms()}
