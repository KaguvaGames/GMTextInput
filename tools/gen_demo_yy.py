"""Writes the demo's .yy files and GMTextInput.yyp by hand (never gm-cli resourcetool): python tools/gen_demo_yy.py"""
import os, sys

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')
G = os.path.join(ROOT, 'source', 'GMTextInput_gml')
sys.path.insert(0, os.path.join(ROOT, 'tools'))
from demo_templates import *

# event file -> (number, type)
EV = {"Create_0": (0, 0), "Step_0": (0, 3), "Draw_0": (0, 8), "Draw_64": (64, 8), "Draw_75": (75, 8), "CleanUp_0": (0, 12)}
d = os.path.join(G, 'objects', 'obj_ti_app')
write(os.path.join(d, 'obj_ti_app.yy'), object_yy('obj_ti_app', [EV[f[:-4]] for f in sorted(os.listdir(d)) if f.endswith('.gml')], None))
SCRIPTS = ["scr_ti_demo", "scr_ti_tests", "scr_ti_emoji"]
for s in SCRIPTS:
    write(os.path.join(G, 'scripts', s, s + '.yy'), script_yy(s))
write(os.path.join(G, 'rooms', 'rm_ti_demo', 'rm_ti_demo.yy'), room_yy('rm_ti_demo', ['obj_ti_app']))

res = [("ExtensionCore", "extensions/ExtensionCore/ExtensionCore.yy"), ("GMTextInput", "extensions/GMTextInput/GMTextInput.yy")]
res += [(s, f"scripts/{s}/{s}.yy") for s in ["ExtensionCore_api", "ExtensionCore_exports", "GMTextInput_API", "GMTextInput_Tools"] + SCRIPTS]
res += [("fnt_ti_demo", "fonts/fnt_ti_demo/fnt_ti_demo.yy"), ("spr_ti_emoji", "sprites/spr_ti_emoji/spr_ti_emoji.yy")]
res += [("obj_ti_app", "objects/obj_ti_app/obj_ti_app.yy"), ("rm_ti_demo", "rooms/rm_ti_demo/rm_ti_demo.yy")]
write(os.path.join(G, 'GMTextInput.yyp'), project_yy('GMTextInput', res, ['rm_ti_demo']))
print('ok', len(res), 'resources')
