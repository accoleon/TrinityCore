"""One hunt per bot from the Hunt Table on: accept, stand at the crystal, fill it there (the reveal is said there), then the goal prey.
usage: drive.py <slice> <bot>:<quest>:<zone> ..."""
import re, subprocess, sys, time
ROOT = '/home/accoleon/wowmidnight/'
SLICE = sys.argv[1]
MAPS = {1: 0, 2: 0, 3: 2694, 4: 2771, 5: 0}
SEE_LINE_SECONDS = 10


def console(line):
    r = subprocess.run([ROOT + 'tools/observe/observe', SLICE, 'console', line], capture_output=True, text=True, cwd=ROOT)
    return (r.stdout + r.stderr).strip()


def say(*what):
    print(time.strftime('%H:%M:%S'), *what, flush=True)


hunts = [spec.split(':') for spec in sys.argv[1 + 1:]]
for bot, quest, zone in hunts:
    out = console(f'bots prey {bot} table')
    if 'at the Hunt Table' not in out:
        sys.exit(f'{bot}: {out[-200:]}')
    for _ in range(3):      # the offers are recomputed once a minute
        console(f'prey offer {quest} {zone}')
        out = console(f'bots prey {bot} accept {quest}')
        if 'accepted' in out:
            break
    else:
        sys.exit(f'{bot}: {out[-200:]}')
    say(bot, 'accepted', quest)
time.sleep(SEE_LINE_SECONDS)
for bot, quest, zone in hunts:
    status = console(f'bots prey {bot} status')
    x, y, z = map(float, re.search(r'crystal (\S+) (\S+) (\S+)', status).groups())
    console(f'bots teleport {bot} {x + 3:.1f} {y:.1f} {z + 1:.1f} {MAPS[int(zone)]}')
    say(bot, 'at the crystal')
time.sleep(2 * SEE_LINE_SECONDS)
for bot, quest, zone in hunts:
    say(bot, console(f'prey progress {bot} 9999')[-120:])
time.sleep(SEE_LINE_SECONDS)
for bot, quest, zone in hunts:
    console(f'bots goal {bot} prey')
    say(bot, 'goal prey')
