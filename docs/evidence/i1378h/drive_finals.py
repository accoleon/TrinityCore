"""One final fight per staged hunter: offers a hunt, takes it at the Hunt Table, fills its progress with `.prey progress`,
stands the bot at the crystal, starts the fight once and turns a slain target's quest in.

usage: drive_finals.py <slice> <name prefix> <difficulty 2|3> <zone shift> [target index ...]
Hunter i (name prefix + aa, ab, ...) takes target i in zone (i + shift) % 4 + 1. A lost fight is reported, not repeated.
"""
import re, subprocess, sys, time
from concurrent.futures import ThreadPoolExecutor

ROOT = '/home/accoleon/wowmidnight/'
SLICE, PREFIX, DIFFICULTY, SHIFT = sys.argv[1], sys.argv[2], int(sys.argv[3]), int(sys.argv[4])
INDEXES = [int(a) for a in sys.argv[5:]] or list(range(1, 31))
MAPS = {1: 0, 2: 0, 3: 2694, 4: 2771}
ABC = 'abcdefghijklmnopqrstuvwxyz'


def console(line):
    r = subprocess.run([ROOT + 'tools/observe/observe', SLICE, 'console', line], capture_output=True, text=True, cwd=ROOT)
    return r.stdout + r.stderr


def quest(index):
    if index <= 16:
        return 91208 + 2 * index + (DIFFICULTY - 2)
    return (91225 if DIFFICULTY == 2 else 91239) + index


def hunt(index):
    bot = PREFIX + ABC[(index - 1) // 26] + ABC[(index - 1) % 26]
    zone = (index - 1 + SHIFT) % 4 + 1
    say = lambda *a: print(time.strftime('%H:%M:%S'), bot, quest(index), 'zone', zone, *a, flush=True)
    console(f'bots prey {bot} table')
    out = console(f'bots prey {bot} accept {quest(index)}')
    if 'accepted' not in out:
        return say('refused:', out.strip()[-90:])
    out = console(f'prey progress {bot} 9999')
    status = console(f'bots prey {bot} status')
    p = re.search(r'crystal (\S+) (\S+) (\S+)', status)
    x, y, z = float(p[1]), float(p[2]), float(p[3])
    console(f'bots teleport {bot} {x + 3:.1f} {y:.1f} {z + 1:.1f} {MAPS[zone]}')
    used, started, end = False, 0, time.time() + 420
    while time.time() < end:
        time.sleep(2)
        status = console(f'bots prey {bot} status')
        m = re.search(r'stage (\d) .* alive (\d) hp (\d+)', status)
        if not m:
            continue
        if m[1] == '3':
            say(f'target slain after {time.time() - started:.0f} s, hp {m[3]}:', console(f'bots prey {bot} complete').strip()[-60:])
            return
        if m[2] == '0':
            return say(f'hunter died after {time.time() - started:.0f} s' if started else 'hunter died before the fight')
        if 'object Target' in status:
            if not started:
                started = time.time()
                console(f'bots prey {bot} use')
        elif started:
            return say('fight lost without a death:', status.strip()[-120:])
        elif not used and (c := re.search(r'object Crystal (\S+) (\S+) (\S+) dist (\S+)', status)):
            if float(c[4]) > 4.5:
                console(f'bots teleport {bot} {float(c[1]) + 2:.1f} {c[2]} {float(c[3]) + 0.5:.1f} {MAPS[zone]}')
            else:
                used = 'used Crystal' in console(f'bots prey {bot} use')
    say('no result in time:', status.strip()[-160:])


for i in INDEXES:
    console(f'prey offer {quest(i)} {(i - 1 + SHIFT) % 4 + 1}')
with ThreadPoolExecutor(len(INDEXES)) as pool:
    list(pool.map(hunt, INDEXES))
