"""hunts.py CHAR N: N hunts of a self-bot client character. The bot accepts, fights and turns in; this moves it between table and crystal and brings the progress to 100."""
import subprocess, sys, time, re
C, N = sys.argv[1], int(sys.argv[2])
O = ['tools/observe/observe', 'i1378z']
def run(*a, t=200): return subprocess.run(a, capture_output=True, text=True, timeout=t).stdout.strip()
def con(l): return run(*O, 'console', l)
def typ(l): return run('./client.sh', 'i1378z', 'type', l)
def go(x, y, z, m):
    con(f'bots self off {C}')
    typ(f'.go xyz {x:.1f} {y:.1f} {z:.1f} {m}')
    for _ in range(8):
        run(*O, 'wait', '--for', '3')
        r = run(*O, 'wth', 'eval', C, 'local y,x=UnitPosition("player") return {x=x or 0,y=y or 0,m=select(8,GetInstanceInfo())}')
        k = re.search(r'"x":(-?[\d.]+)', r); n = re.search(r'"y":(-?[\d.]+)', r)
        if k and n and min(abs(float(k[1]) - x) + abs(float(n[1]) - y), abs(float(n[1]) - x) + abs(float(k[1]) - y)) < 40: break
    else: sys.exit(f'teleport not seen: {r}')
    run(*O, 'wait', '--for', '3')
    print('  ', con(f'bots self on {C}').splitlines()[0], con(f'bots goal {C} prey').splitlines()[0], flush=True)
rows = [l.rstrip('\n').split('\t') for l in open('crystals.tsv')][1:]
for i in range(N):
    info = con(f'prey info {C}'); print(time.strftime('%T'), info[:100], flush=True)
    if 'refused' in info: break
    resume = i == 0 and len(sys.argv) > 3
    if not resume and 'has the progress' in con(f'prey progress {C} 100'): resume = True
    if not resume: go(8551.5, -4924.5, 25.6, 0)
    for _ in range(12):
        if resume: break
        r = con(f'prey progress {C} 100')
        if 'has the progress' in r: break
        run(*O, 'wait', '--for', '4')
    else: sys.exit(f'no hunt accepted: {r}')
    run(*O, 'wait', '--for', '2')
    l = run(*O, 'logs', '--grep', f'Prey hunt: {C} revealed', '--lines', '1', '--match', 'tail')
    x, y = (float(re.search(k + r': (-?[\d.]+)', l)[1]) for k in 'XY')
    near = min(rows, key=lambda r: abs(float(r[2]) - x) + abs(float(r[3]) - y))
    go(float(near[2]) - 4, float(near[3]) - 4, float(near[4]) + 1, near[5])
    w = run(*O, 'wait', '--log', 'Server.log', '--grep', f'PreyRewards: {C} currency 3515', '--from', 'now', '--timeout', '150')
    print(time.strftime('%T'), 'map', near[5], w.splitlines()[-1][:200] if w else 'no turn-in within 150 s', flush=True)
print(time.strftime('%T'), con(f'prey info {C}'))
