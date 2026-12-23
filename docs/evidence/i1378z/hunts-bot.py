"""hunts.py CHAR N: N hunts of a self-bot client character. The bot accepts, fights and turns in; this moves it between table and crystal and brings the progress to 100."""
import subprocess, sys, time, re
C, N = sys.argv[1], int(sys.argv[2])
O = ['tools/observe/observe', 'i1378z']
def run(*a, t=200): return subprocess.run(a, capture_output=True, text=True, timeout=t).stdout.strip()
def con(l): return run(*O, 'console', l)
def typ(l): return run('./client.sh', 'i1378z', 'type', l)
def go(x, y, z, m):
    print('  ', con(f'bots teleport {C} {x:.1f} {y:.1f} {z:.1f} {m}').splitlines()[-1][:120], flush=True)
    run(*O, 'wait', '--for', '3')
    con(f'bots goal {C} prey')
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
