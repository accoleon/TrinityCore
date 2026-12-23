"""Takes the offered hunt of one zone with each named bot, teleports the bot to that target's crystal point (setup) and
plays the hunt with docs/evidence/i1378a/drive_hunt.py until the target is slain; then turns the quest in.

usage: drive_zones.py <slice> <minutes> <zone>:<bot> ...   (bots stand at the Hunt Table; offers rotate once a minute in
the check build, so bots are accepted 65 s apart per zone to take different targets)
"""
import re, subprocess, sys, time

ROOT = '/home/accoleon/wowmidnight/'
HERE = ROOT + 'stacks/active/i1378g/tree/docs/evidence/'
SLICE, MINUTES, START = sys.argv[1], sys.argv[2], int(sys.argv[3])   # START = worldserver start, unix time
PAIRS = [(int(z), b) for z, b in (a.split(':') for a in sys.argv[4:])]


def console(line):
    r = subprocess.run([ROOT + 'tools/observe/observe', SLICE, 'console', line], capture_output=True, text=True, cwd=ROOT)
    return r.stdout + r.stderr


def offer(zone, period):
    taken = set()
    for z in (1, 2, 3, 4):
        candidates = [i for i in range(1, 31) if i not in taken]
        pick = candidates[period % len(candidates)]
        taken.add(pick)
        if z == zone:
            return 91094 + pick


maps = {1: 0, 2: 0, 3: 2694, 4: 2771}
last_accept, taken = {}, {}
queue = list(PAIRS)
playing = []
while queue:
    for zone, bot in list(queue):
        if time.time() - last_accept.get(zone, 0) < 65:
            continue
        console(f'bots prey {bot} table')
        # the server recomputes the offers once a minute from its start, with the minute of that moment
        tick = START + (int(time.time()) - START) // 60 * 60
        for quest in (offer(zone, tick // 60),):
            if (time.time() - tick) % 60 > 3 and quest not in taken.get(zone, set()) and 'accepted' in console(f'bots prey {bot} accept {quest}'):
                status = console(f'bots prey {bot} status')
                p = re.search(r'crystal (\S+) (\S+) (\S+)', status)
                taken.setdefault(zone, set()).add(quest)
                last_accept[zone] = time.time()
                queue.remove((zone, bot))
                log = subprocess.run([ROOT + 'tools/observe/observe', SLICE, 'logs', '--grep', f'{bot} accepted quest', '--lines', '1'],
                                     capture_output=True, text=True, cwd=ROOT).stdout.strip()
                actual = int(re.search(r'zone (\d)', log)[1])
                print(time.strftime('%H:%M:%S'), 'wanted zone', zone, '|', log, '| crystal', p[1], p[2], p[3], flush=True)
                console(f'bots teleport {bot} {float(p[1]) + 3:.1f} {p[2]} {float(p[3]) + 1:.1f} {maps[actual]}')
                playing.append(bot)
                break
    time.sleep(3)
time.sleep(5)
subprocess.run(['python3', '-I', HERE + 'i1378a/drive_hunt.py', SLICE, MINUTES, 'slain', *playing], cwd=ROOT)
for bot in playing:
    print(console(f'bots prey {bot} complete').strip()[-80:], flush=True)
