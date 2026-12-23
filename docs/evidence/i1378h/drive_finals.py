"""One final fight per staged hunter: offers a hunt, takes it at the Hunt Table, fills its progress with `.prey progress`,
stands the bot at the crystal, starts the fight once and turns a slain target's quest in. The fights overlap; the console
lines go one after the other. Outcomes are read from the Server.log.

usage: drive_finals.py <slice> <name prefix> <difficulty 2|3> <zone shift> [target index ...]
Hunter i (name prefix + aa, ab, ...) takes target i in zone (i + shift) % 4 + 1. A lost fight is reported, not repeated.
"""
import os, re, subprocess, sys, time

ROOT = '/home/accoleon/wowmidnight/'
SLICE, PREFIX, DIFFICULTY, SHIFT = sys.argv[1], sys.argv[2], int(sys.argv[3]), int(sys.argv[4])
INDEXES = [int(a) for a in sys.argv[5:]] or list(range(1, 31))
MAPS = {1: 0, 2: 0, 3: 2694, 4: 2771}
ABC = 'abcdefghijklmnopqrstuvwxyz'
PATH = f'{ROOT}stacks/active/{SLICE}/logs/worldserver/Server.log'
LOG = open(PATH, errors='replace')
LOG.seek(0, 2)


def console(line):
    for _ in range(4):
        r = subprocess.run([ROOT + 'tools/observe/observe', SLICE, 'console', line], capture_output=True, text=True, cwd=ROOT)
        if 'console timed out' not in r.stdout + r.stderr:
            break
    return r.stdout + r.stderr


def quest(index):
    if index <= 16:
        return 91208 + 2 * index + (DIFFICULTY - 2)
    return (91225 if DIFFICULTY == 2 else 91239) + index


started, ended, waiting = {}, {}, {}


def read_log():
    global LOG
    lines = LOG.readlines()
    if os.stat(PATH).st_ino != os.fstat(LOG.fileno()).st_ino:     # the server rolled its log
        LOG = open(PATH, errors='replace')
        lines += LOG.readlines()
    for line in lines:
        if m := re.search(r'target (\d+) of (\w+) appears, (.*)', line):
            if m[2] in waiting and m[2] not in started:
                started[m[2]] = time.time()
                say(m[2], 'target', m[1], m[3].strip())
                console(f'bots prey {m[2]} use')
        elif m := re.search(r'Prey hunt: (\w+) (killed its target|lost the fight)', line):
            if m[1] in started and m[1] not in ended:
                ended[m[1]] = m[2]
                seconds = time.time() - started[m[1]]
                status = console(f'bots prey {m[1]} status')
                hp = re.search(r'alive (\d) hp (\d+)', status)
                say(m[1], m[2], f'after {seconds:.0f} s, alive {hp[1]} hp {hp[2]}' if hp else '',
                    console(f'bots prey {m[1]} complete').strip()[-60:] if 'killed' in m[2] else '')


def say(bot, *a):
    print(time.strftime('%H:%M:%S'), bot, *a, flush=True)


for i in INDEXES:
    bot, zone = PREFIX + ABC[(i - 1) // 26] + ABC[(i - 1) % 26], (i - 1 + SHIFT) % 4 + 1
    if 'at the Hunt Table' not in console(f'bots prey {bot} table') and f'quest {quest(i)} stage' not in console(f'bots prey {bot} status'):
        console(f'bots teleport {bot} 8551.5 -4924.5 25.6 0')
        time.sleep(3)
        console(f'bots prey {bot} table')
    for _ in range(3):      # the server recomputes its offers once a minute, which ends the staged one
        console(f'prey offer {quest(i)} {zone}')
        out = console(f'bots prey {bot} accept {quest(i)}')
        if 'accepted' in out:
            break
    if 'accepted' not in out and f'quest {quest(i)} stage' not in console(f'bots prey {bot} status'):
        say(bot, quest(i), 'refused:', out.strip()[-90:])
        continue
    console(f'prey progress {bot} 9999')
    p = re.search(r'crystal (\S+) (\S+) (\S+)', console(f'bots prey {bot} status'))
    x, y, z = map(float, p.groups())
    console(f'bots teleport {bot} {x + 3:.1f} {y:.1f} {z + 1:.1f} {MAPS[zone]}')
    say(bot, quest(i), 'zone', zone, 'at the crystal')
    waiting[bot] = (zone, time.time(), 0)
    read_log()

end = time.time() + 480
while time.time() < end and len(ended) < len(waiting):
    read_log()
    for bot, (zone, at, tries) in waiting.items():
        if bot in started or tries >= 6 or time.time() - at < 8:
            continue
        waiting[bot] = (zone, time.time(), tries + 1)
        status = console(f'bots prey {bot} status')
        c = re.search(r'object Crystal (\S+) (\S+) (\S+) dist (\S+)', status)
        if c and float(c[4]) > 4.5:
            console(f'bots teleport {bot} {float(c[1]) + 2:.1f} {c[2]} {float(c[3]) + 0.5:.1f} {MAPS[zone]}')
            waiting[bot] = (zone, time.time() - 6, tries + 1)
        elif c:
            console(f'bots prey {bot} use')
        else:
            say(bot, 'no crystal:', status.strip()[-150:])
        read_log()
    time.sleep(1)
for bot in waiting:
    if bot not in ended:
        say(bot, 'no result', 'after the target appeared' if bot in started else 'the target never appeared')
