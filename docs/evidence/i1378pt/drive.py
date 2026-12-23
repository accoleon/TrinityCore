"""Give staged hunters their hunt and stand them beside the crystal with full progress.
usage: drive.py <slice> <bot>:<quest>:<zone>[:<goal, default prey>] ..."""
import re, subprocess, sys, time
ROOT = '/home/accoleon/wowmidnight/'
SLICE = sys.argv[1]
MAPS = {1: 0, 2: 0, 3: 2694, 4: 2771, 5: 0}

def console(line):
    r = subprocess.run([ROOT + 'tools/observe/observe', SLICE, 'console', line], capture_output=True, text=True, cwd=ROOT)
    return (r.stdout + r.stderr).strip()

for spec in sys.argv[2:]:
    bot, quest, zone, *goal = spec.split(':')
    running = f'quest {quest} stage' in console(f'bots prey {bot} status')
    out = running or console(f'bots prey {bot} table')
    if not running and 'at the Hunt Table' not in out:
        sys.exit(f'{bot}: {out[-200:]}')
    for _ in range(0 if running else 3):      # the offers are recomputed once a minute
        console(f'prey offer {quest} {zone}')
        out = console(f'bots prey {bot} accept {quest}')
        if 'accepted' in out:
            break
    else:
        if not running:
            sys.exit(f'{bot}: {out[-200:]}')
    console(f'prey progress {bot} 9999')
    status = console(f'bots prey {bot} status')
    x, y, z = map(float, re.search(r'crystal (\S+) (\S+) (\S+)', status).groups())
    console(f'bots teleport {bot} {x + 3:.1f} {y:.1f} {z + 1:.1f} {MAPS[int(zone)]}')
    console(f'bots goal {bot} {goal[0] if goal else "prey"}')
    rank = re.search(r'rank \d+', console(f'prey info {bot}'))
    print(time.strftime('%H:%M:%S'), bot, quest, 'zone', zone, rank and rank[0], flush=True)
