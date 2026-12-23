"""Plays Prey: Anguish from Beyond (96528) with the client: GM travel beside each relic and each group, then client input (J interact,
CTRL-T/K/L/H/G/B/W attacks and heal), and prints the client's own progress bar after every step.
usage: drive_tomb.py <slice> <character> [<max minutes>]"""
import re, subprocess, sys, time
SLICE, CHAR = sys.argv[1], sys.argv[2]
END = time.time() + 60 * float(sys.argv[3] if len(sys.argv) > 3 else 20)
ROOT = '/home/accoleon/wowmidnight/'
SQL = ROOT + f'stacks/active/{SLICE}/tree/sql/updates/world/master/2026_12_23_21_world_prey_anguish_from_beyond.sql'
def run(*a):
    r = subprocess.run(a, capture_output=True, text=True, cwd=ROOT)
    return r.stdout + r.stderr
def wth(*a): return run(ROOT + 'tools/observe/observe', SLICE, 'wth', *a).strip().splitlines()[-1]
def key(k): return run(ROOT + 'client.sh', SLICE, 'key', k)
def go(x, y, z): run(ROOT + 'client.sh', SLICE, 'type', f'.go xyz {x:.1f} {y:.1f} {z + 0.3:.1f} 0'); time.sleep(2)
def state():
    s = wth('eval', CHAR, 'return {p=GetQuestProgressBarPercent(96528),c=C_QuestLog.IsComplete(96528),k=UnitAffectingCombat("player"),d=UnitIsDeadOrGhost("player"),t=UnitName("target"),td=UnitIsDead("target")}')
    return s
rows = re.findall(r"^\((\d+),(265515|265566|653484),0,'0',([-\d.]+),([-\d.]+),([-\d.]+)", open(SQL).read(), re.M)
relics = [(float(x), float(y), float(z)) for g, e, x, y, z in rows if e == '653484']
mobs = [(e, float(x), float(y), float(z)) for g, e, x, y, z in rows if e != '653484']
def fight(limit=50):
    t = time.time()
    while time.time() - t < limit:
        for k in ('ctrl+t', 'ctrl+k', 'ctrl+l', 'ctrl+h', 'ctrl+b', 'ctrl+g', 'ctrl+w'): key(k)
        s = state()
        if '"d":true' in s: print('dead', s); return s
        if '"k":false' in s: return s
        if '"td":true' in s or '"t"' not in s:
            run(ROOT + 'client.sh', SLICE, 'type', '/targetenemy')
    return 'limit ' + s
steps = sorted([('mob', *m) for m in mobs] + [('relic', '653484', *r) for r in relics], key=lambda s: (-round(s[4] / 8), s[2]))
while time.time() < END:
    for kind, entry, x, y, z in steps:
        if time.time() > END: break
        go(x - 1.5, y, z)
        if kind == 'mob':
            run(ROOT + 'client.sh', SLICE, 'type', '/target ' + ('Revenant Prey' if entry == '265515' else "Servant of Ral'kala"))
            s = fight()
        else:
            s = state()
            if '"k":true' in s: s = fight()
            key('j'); time.sleep(3)
            s = state()
        print(time.strftime('%H:%M:%S'), kind, entry, x, y, s, flush=True)
        if '"c":true' in s: sys.exit(0)
        if '"d":true' in s: sys.exit(1)
sys.exit(2)
