"""NpcPresets.json + NpcParts.json -> SimpleGame/NpcLooks.Table.inc

The game reads no data files for these: this writes the table as C++ that
NpcLooks.cpp includes. Run from the repository root:
    python Tools/ModelGen/npc_looks.py
"""
import json
import os

root = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..')
models = os.path.join(root, 'Assets', 'Models')
parts = json.load(open(os.path.join(models, 'NpcParts.json'), encoding='utf-8'))
presets = json.load(open(os.path.join(models, 'NpcPresets.json'), encoding='utf-8'))

slots = ['npc_main', 'npc_under', 'npc_trim', 'npc_metal', 'npc_leather', 'npc_accent']


def color(c):
    return '{ %.3ff, %.3ff, %.3ff }' % (c[0], c[1], c[2])


out = []
out.append('// Written by Tools/ModelGen/npc_looks.py from Assets/Models/NpcPresets.json and')
out.append('// NpcParts.json - do not edit here; change the generator and run it again.')
out.append('')
out.append('// Each land\'s cloth: main, under, trim, metal, leather, accent.')
out.append('const float kClothColors[%d][6][3] =' % len(parts['palettes']))
out.append('{')
for p in parts['palettes']:
    out.append('\t{ // ' + p['name'])
    for s in slots:
        out.append('\t\t' + color(p['colors'][s]) + ',')
    out.append('\t},')
out.append('};')
out.append('')
out.append('const float kSkinColors[%d][3] =' % len(parts['skinTones']))
out.append('{')
for s in parts['skinTones']:
    out.append('\t' + color(s['color']) + ', // ' + s['name'])
out.append('};')
out.append('')
out.append('const float kHairColors[%d][3] =' % len(parts['hairColors']))
out.append('{')
for s in parts['hairColors']:
    out.append('\t' + color(s['color']) + ', // ' + s['name'])
out.append('};')
out.append('')

for n in presets['npcs']:
    out.append('const char* const k_%s[] =' % n['id'])
    out.append('{')
    for m in n['meshes']:
        out.append('\t"%s",' % m)
    out.append('};')
out.append('')
out.append('const Look kLooks[] =')
out.append('{')
for n in presets['npcs']:
    c = n['colors']
    out.append('\t{ "%s", k_%s, (int)(sizeof(k_%s) / sizeof(k_%s[0])), %d, %d, %d, %.2ff, -1 },'
               % (n['id'], n['id'], n['id'], n['id'], c['palette'], c['skin'], c['hairColor'], n['height']))
out.append('};')

path = os.path.join(root, 'SimpleGame', 'NpcLooks.Table.inc')
open(path, 'w', encoding='utf-8', newline='\n').write('\n'.join(out) + '\n')
print('wrote', path, len(presets['npcs']), 'looks')
