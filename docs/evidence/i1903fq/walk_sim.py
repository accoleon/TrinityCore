"""Seconds the pace lane saves on the walks of the route between two pulls: BotPaceRules.h itself over a one-second clock.

usage: python3 walk_sim.py      writes walks.json (part of levels.py -> seconds saved, for levels.py --walks)

The party of the +24 runs: Brewmaster, Feral, Arms, Outlaw, Restoration Shaman. The tank's arrival is the walk's end, so only its own abilities and
Stampeding Roar count; the others' keep them with it (the tank waits when a member is 30 yd behind). Run speed 7 yards a second; a walk is as long as the seconds
i1903fl measured for it at 8.1 yards a second allow, less the part of it that is no walk. Overlapped walks (in combat) spend nothing and are left out."""
import ctypes, json, pathlib, subprocess
HERE = pathlib.Path(__file__).resolve().parent; D = pathlib.Path('/tmp/fq/pace'); D.mkdir(parents=True, exist_ok=True)
(D / 'Define.h').write_text('#include <cstdint>\ntypedef uint32_t uint32; typedef int32_t int32; typedef uint8_t uint8;\n')
(D / 'pace.cpp').write_text('''#include "Define.h"
#include "BotPaceRules.h"
extern "C" int decide(float min, int kept, uint32 need, int32 chargesKept, bool group, uint32 cd, int32 charges, int32 max, uint32 recharge, bool tank, float left, uint32 fight, uint32 boss)
{ using namespace BotPaceRules; Ability a{min, Kept(kept), need, chargesKept, false, group}; Clock c{cd, charges, max, recharge}; Walk w{tank, left, 10.0f, 4, 4, true, fight, boss}; return int(Decide(a, c, w)); }''')
subprocess.run(['g++', '-std=c++20', '-O2', '-shared', '-fPIC', f'-I{D}', f'-I{HERE.parents[2] / "src/server/game/Bots"}', str(D / 'pace.cpp'), '-o', str(D / 'pace.so')], check=True)
L = ctypes.CDLL(str(D / 'pace.so')); f, i, u, b = ctypes.c_float, ctypes.c_int, ctypes.c_uint32, ctypes.c_bool; L.decide.argtypes = [f, i, u, i, b, u, i, i, u, b, f, u, u]
# part of levels.py: yards walked out of combat, pulls before the next boss, seconds of fight and waiting after it
WALKS = [('to The Hoardmonger', 90, 0, 250), ('walk to route pull 16', 150, 6, 400), ('to Sentinel of Winter', 170, 0, 227), ('to route pull 23', 150, 5, 300), ('to Nanea', 25, 0, 90)]
RUN = 7.0; rolls = 3.0; lust = roar = 0.0; saved = {}
for part, yd, before, after in WALKS:
    t = 0.0; left = yd; used = []; fast = 0.0; rate = 1.0
    while left > 0:
        fight = int(left / RUN * 1000); boss = fight + before * 45000
        if fast <= 0:
            if roar <= 0 and not L.decide(60, 2, 60000, 0, True, 120000, -1, 0, 0, False, left, fight, boss): roar, fast, rate = 120, 8, 1.6; used.append('Stampeding Roar')
            elif lust <= 0 and not L.decide(40, 1, 6000, 0, False, 30000, -1, 0, 0, True, left, fight, boss): lust, fast, rate = 30, 6, 1.7; used.append("Tiger's Lust")
        if rolls >= 1 and not L.decide(30, 0, 0, 2, False, 800, int(rolls), 3, 20000, True, left, fight, boss): rolls -= 1; left -= 15 - RUN; used.append('Roll')
        left -= RUN * (rate if fast > 0 else 1); fast -= 1; t += 1; lust -= 1; roar -= 1; rolls = min(3, rolls + 1 / 20)
    saved[part] = round(max(0, yd / RUN - t), 1); lust -= after; roar -= after; rolls = min(3, rolls + after / 20)
    print(f'{part}: {yd} yd, {yd / RUN:.1f} s at a run, {t:.0f} s with {", ".join(used) or "nothing"}: {saved[part]} s')
print(f'route: {sum(saved.values()):.0f} s'); (HERE / 'walks.json').write_text(json.dumps(saved) + '\n')
