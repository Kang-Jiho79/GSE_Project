"""Named material slots shared by every model, and the NPC palettes.

The OBJ files only carry slot names (usemtl). Materials.mtl holds neutral
defaults; the game recolours the `npc_*` slots per NPC from NpcParts.json
(palette, skin tone, hair colour) so a few meshes make many people.
"""

# slot -> (diffuse, emissive or None)
NPC_SLOTS = {
    "npc_main": ((0.50, 0.50, 0.52), None),     # outer cloth: robe, tunic, sleeves
    "npc_under": ((0.36, 0.36, 0.38), None),    # under layer: trousers, body suit
    "npc_trim": ((0.78, 0.80, 0.83), None),     # belt, collar, hem band
    "npc_metal": ((0.62, 0.64, 0.68), None),    # armour plates, crown, helm
    "npc_leather": ((0.34, 0.31, 0.28), None),  # boots, straps, packs
    "npc_accent": ((0.85, 0.88, 0.92), (0.85, 0.88, 0.92)),  # glowing mark, gems
    "npc_skin": ((0.93, 0.78, 0.66), None),
    "npc_hair": ((0.30, 0.20, 0.15), None),
    "npc_eye": ((0.08, 0.08, 0.10), None),
    "npc_wood": ((0.40, 0.28, 0.18), None),     # staves, handles
}

# Palette per look. Index = `palette` in NpcPresets.json.
PALETTES = [
    ("Light", {   # gold and white
        "npc_main": (0.92, 0.90, 0.82), "npc_under": (0.78, 0.72, 0.58), "npc_trim": (0.95, 0.78, 0.30),
        "npc_metal": (0.86, 0.85, 0.80), "npc_leather": (0.55, 0.42, 0.28), "npc_accent": (1.00, 0.85, 0.35)}),
    ("Dark", {    # violet and ink
        "npc_main": (0.20, 0.17, 0.27), "npc_under": (0.12, 0.10, 0.16), "npc_trim": (0.55, 0.32, 0.85),
        "npc_metal": (0.28, 0.27, 0.33), "npc_leather": (0.20, 0.15, 0.14), "npc_accent": (0.65, 0.40, 1.00)}),
    ("Ashen", {   # grey and silver
        "npc_main": (0.50, 0.50, 0.52), "npc_under": (0.36, 0.36, 0.38), "npc_trim": (0.78, 0.80, 0.83),
        "npc_metal": (0.62, 0.64, 0.68), "npc_leather": (0.34, 0.31, 0.28), "npc_accent": (0.85, 0.88, 0.92)}),
    ("Borderborn", {  # worn green-brown, belonging to neither side
        "npc_main": (0.38, 0.45, 0.32), "npc_under": (0.30, 0.27, 0.20), "npc_trim": (0.70, 0.60, 0.35),
        "npc_metal": (0.45, 0.45, 0.42), "npc_leather": (0.40, 0.30, 0.20), "npc_accent": (0.75, 0.80, 0.50)}),
    ("Mixed", {   # travellers: earth tones with a gold and violet thread
        "npc_main": (0.55, 0.45, 0.38), "npc_under": (0.35, 0.30, 0.28), "npc_trim": (0.80, 0.60, 0.55),
        "npc_metal": (0.55, 0.52, 0.50), "npc_leather": (0.38, 0.28, 0.20), "npc_accent": (0.90, 0.70, 0.80)}),
]

SKIN_TONES = [(0.93, 0.78, 0.66), (0.80, 0.62, 0.48), (0.55, 0.38, 0.28), (0.75, 0.74, 0.76)]
SKIN_NAMES = ["Fair", "Tan", "Brown", "AshPale"]
HAIR_COLORS = [(0.90, 0.80, 0.50), (0.10, 0.09, 0.12), (0.60, 0.60, 0.62), (0.40, 0.25, 0.15),
               (0.85, 0.87, 0.90), (0.55, 0.20, 0.15), (0.30, 0.20, 0.45)]
HAIR_NAMES = ["Blonde", "Black", "Gray", "Brown", "SilverWhite", "Auburn", "VioletBlack"]

# World materials: name -> (diffuse, emissive or None)
ENV = {
    "stone_light": ((0.88, 0.86, 0.78), None), "stone_dark": ((0.17, 0.15, 0.22), None),
    "stone_ash": ((0.45, 0.45, 0.46), None), "stone_ash_dark": ((0.30, 0.30, 0.32), None),
    "altar_stone": ((0.80, 0.80, 0.84), None),
    "roof_light": ((0.93, 0.80, 0.42), None), "roof_dark": ((0.22, 0.16, 0.30), None),
    "roof_ash": ((0.32, 0.32, 0.34), None),
    "wood": ((0.40, 0.28, 0.18), None), "wood_dark": ((0.25, 0.17, 0.11), None),
    "thatch": ((0.58, 0.52, 0.34), None), "door": ((0.20, 0.13, 0.09), None),
    "trim_gold": ((0.95, 0.78, 0.30), (0.45, 0.35, 0.10)), "trim_violet": ((0.50, 0.30, 0.80), (0.20, 0.10, 0.35)),
    "trim_silver": ((0.75, 0.77, 0.80), None), "cloth_border": ((0.45, 0.50, 0.35), None),
    "glow_window": ((1.00, 0.85, 0.50), (1.00, 0.80, 0.40)),
    "glow_violet": ((0.70, 0.45, 1.00), (0.55, 0.30, 0.90)),
    "bark_ash": ((0.33, 0.32, 0.31), None), "bark_dark": ((0.20, 0.15, 0.20), None),
    "leaf_light": ((0.88, 0.80, 0.50), None), "thorn_dark": ((0.35, 0.18, 0.45), None),
    "rock_ash": ((0.42, 0.42, 0.43), None), "rock_dark": ((0.22, 0.20, 0.26), None),
    "rock_light": ((0.70, 0.68, 0.62), None),
    "crystal_dark": ((0.55, 0.30, 0.90), (0.35, 0.15, 0.60)),
    "crystal_light": ((1.00, 0.88, 0.45), (0.70, 0.55, 0.15)),
    "mark_white": ((1.00, 1.00, 1.00), (1.00, 1.00, 1.00)),
    "fire": ((1.00, 0.60, 0.20), (1.00, 0.50, 0.10)),
    "iron": ((0.30, 0.30, 0.33), None), "cloth_light": ((0.95, 0.92, 0.80), None),
    "cloth_dark": ((0.25, 0.15, 0.35), None), "canvas": ((0.62, 0.58, 0.48), None),
    "white_stone": ((0.92, 0.92, 0.94), None), "black_stone": ((0.10, 0.10, 0.12), None),
    "carpet_light": ((0.85, 0.70, 0.30), None), "carpet_dark": ((0.30, 0.15, 0.40), None),
    "ash_mist": ((0.55, 0.55, 0.57), None), "ground_scar": ((0.20, 0.20, 0.21), None),
}


# The protagonist (colours follow Palette.h: kCloak, kTunic, ...). The hem
# halves and eyes are meant to be recoloured by the game (balance, form).
HERO = {
    "hero_cloak": ((0.060, 0.060, 0.075), None), "hero_cloak_shade": ((0.035, 0.035, 0.045), None),
    "hero_tunic": ((0.080, 0.080, 0.095), None), "hero_trousers": ((0.045, 0.045, 0.055), None),
    "hero_boot": ((0.035, 0.035, 0.040), None), "hero_glove": ((0.050, 0.050, 0.060), None),
    "hero_strap": ((0.040, 0.035, 0.040), None), "hero_steel": ((0.20, 0.20, 0.26), None),
    "hero_hood_shadow": ((0.015, 0.015, 0.020), None),
    "hero_eye_gold": ((1.00, 0.85, 0.35), (1.00, 0.85, 0.35)),
    "hero_eye_violet": ((0.65, 0.40, 1.00), (0.65, 0.40, 1.00)),
    "hero_hem_dark": ((0.30, 0.18, 0.50), (0.12, 0.06, 0.25)),
    "hero_hem_light": ((0.85, 0.68, 0.28), (0.30, 0.22, 0.06)),
    "hero_blade_dark": ((0.17, 0.15, 0.22), None), "hero_blade_edge": ((0.60, 0.35, 1.00), (0.50, 0.25, 0.90)),
    "hero_scythe_blade": ((0.72, 0.74, 0.78), None), "hero_haft": ((0.30, 0.22, 0.15), None),
    "hero_metal": ((0.45, 0.45, 0.50), None),
    "hero_shard": ((1.00, 0.85, 0.35), (1.00, 0.85, 0.35)),
    "hero_aura_dark": ((0.50, 0.30, 0.85), (0.35, 0.18, 0.65)),
    "hero_aura_ash": ((0.75, 0.78, 0.82), (0.25, 0.26, 0.28)),
}


# Common monsters: ash-grey bodies, a faded trace of their side in the eyes
# and the sign they bore (mon_light_faded / mon_dark_faded glow faintly).
MON = {
    "mon_ash": ((0.46, 0.46, 0.48), None), "mon_ash_dark": ((0.30, 0.30, 0.33), None),
    "mon_steel": ((0.56, 0.57, 0.62), None), "mon_cloth": ((0.36, 0.36, 0.39), None),
    "mon_leather": ((0.22, 0.20, 0.20), None), "mon_crack": ((0.09, 0.09, 0.11), None),
    "mon_light_faded": ((0.80, 0.70, 0.42), (0.40, 0.33, 0.12)),
    "mon_dark_faded": ((0.48, 0.34, 0.72), (0.22, 0.13, 0.40)),
}


# Tainted pieces: the board's white and black gone 35% to gray
# (TaintedPieceActor.cpp). Light shines out of the cracks; dark does not.
BOSS = {
    "tp_white": ((0.595, 0.595, 0.615), None), "tp_black": ((0.238, 0.231, 0.251), None),
    "tp_ash": ((0.40, 0.40, 0.42), None), "tp_soldier": ((0.36, 0.35, 0.37), None),
    "tp_crack_light": ((1.00, 0.85, 0.35), (1.00, 0.80, 0.30)),
    "tp_crack_dark": ((0.58, 0.34, 0.92), (0.16, 0.08, 0.30)),
    "tp_arena": ((0.36, 0.35, 0.37), None), "tp_arena_dark": ((0.31, 0.30, 0.32), None),
    "tp_arena_light": ((0.40, 0.39, 0.41), None),
    # the god's pieces (pale, cold stone; gp_ward is recoloured by its ward)
    "gp_stone": ((0.50, 0.50, 0.54), None), "gp_stone_dark": ((0.45, 0.45, 0.49), None),
    "gp_stone_light": ((0.55, 0.55, 0.59), None), "gp_ward": ((1.00, 0.85, 0.35), (0.80, 0.65, 0.25)),
    # king and queen: clean board stone, untouched by the gray
    "rp_white": ((0.88, 0.87, 0.84), None), "rp_black": ((0.11, 0.10, 0.14), None),
    "rp_light": ((1.00, 0.84, 0.32), (0.75, 0.58, 0.18)), "rp_dark": ((0.60, 0.34, 0.96), (0.28, 0.14, 0.52)),
    # Lucius, the king of light (Palette.h kLuciusArmor / kLuciusMantle)
    "luc_armor": ((0.78, 0.76, 0.70), None), "luc_steel": ((0.86, 0.85, 0.82), None),
    "luc_mantle": ((0.88, 0.86, 0.80), None), "luc_mantle_shade": ((0.70, 0.67, 0.58), None),
    "luc_gold": ((1.00, 0.82, 0.28), (0.70, 0.52, 0.12)), "luc_gem": ((1.00, 0.96, 0.80), (0.90, 0.85, 0.60)),
    "luc_face": ((0.70, 0.66, 0.60), None), "luc_hair": ((0.93, 0.91, 0.85), None),
    "luc_eye": ((0.45, 0.32, 0.08), None), "luc_lamp_metal": ((0.50, 0.45, 0.35), None),
    # Noctis, the king of dark: his violet gives off no light
    "noct_armor": ((0.13, 0.12, 0.16), None), "noct_armor_light": ((0.19, 0.17, 0.24), None),
    "noct_mantle": ((0.20, 0.13, 0.30), None), "noct_face": ((0.42, 0.40, 0.44), None),
    "noct_edge": ((0.30, 0.28, 0.34), None), "noct_violet": ((0.60, 0.36, 0.95), None),
    "noct_orb": ((0.55, 0.30, 0.90), (0.35, 0.18, 0.65)),
    "shade": ((0.05, 0.045, 0.07), None), "shade_edge": ((0.09, 0.08, 0.12), None),
    # Kinis: gray and silver only (Palette.h kAsh)
    "kin_robe": ((0.34, 0.34, 0.36), None), "kin_robe_dark": ((0.25, 0.25, 0.27), None),
    "kin_edge": ((0.70, 0.70, 0.73), (0.14, 0.14, 0.16)), "kin_blade": ((0.55, 0.55, 0.58), None),
    "kin_void": ((0.03, 0.03, 0.04), None), "kin_skin": ((0.58, 0.58, 0.61), None),
    "kin_pool": ((0.42, 0.42, 0.44), None), "kin_glow": ((0.90, 0.91, 0.95), (0.70, 0.71, 0.76)),
    # the god: a pale, shining body; god_ward is recoloured
    "god_body": ((0.90, 0.93, 0.92), (0.14, 0.15, 0.15)), "god_shade": ((0.78, 0.84, 0.86), (0.08, 0.09, 0.10)),
    "god_light": ((0.98, 0.99, 0.95), (0.30, 0.31, 0.29)),
    "god_plinth": ((0.30, 0.30, 0.32), None),
    "god_ward": ((1.00, 0.85, 0.35), (0.80, 0.65, 0.25)),
}


def write_mtl(path):
    lines = ["# The Darkest Light - material slots (neutral defaults).",
             "# npc_* slots are recoloured per NPC by the game (see NpcParts.json)."]
    for name, (kd, ke) in list(NPC_SLOTS.items()) + list(ENV.items()) + list(HERO.items()) + list(MON.items()) + list(BOSS.items()):
        lines += ["", "newmtl %s" % name, "Kd %.3f %.3f %.3f" % kd, "Ka 0 0 0", "Ks 0 0 0", "d 1.0"]
        if ke:
            lines.append("Ke %.3f %.3f %.3f" % ke)
    with open(path, "w", encoding="utf-8", newline="\n") as fh:
        fh.write("\n".join(lines) + "\n")


def palette_colors(palette, skin, hair):
    """Resolved slot colours for one NPC (used by the preview renderer)."""
    cols = {k: v[0] for k, v in NPC_SLOTS.items()}
    cols.update(PALETTES[palette][1])
    cols["npc_skin"] = SKIN_TONES[skin]
    cols["npc_hair"] = HAIR_COLORS[hair]
    return cols
