"""Plays the hunts of staged bots through `.bots prey` and `.bots moveto`: walks each bot to its nearest hunt object and uses it.

usage: drive_hunt.py <slice> <minutes> <until: progress|slain> <bot>...
Progress comes only from the hunt's own activities; the script never sets it.
"""
import re, subprocess, sys, time
SLICE, MINUTES, UNTIL, BOTS = sys.argv[1], float(sys.argv[2]), sys.argv[3], sys.argv[4:]
ROOT = '/home/accoleon/wowmidnight/'

def console(line):
    r = subprocess.run([ROOT + 'tools/observe/observe', SLICE, 'console', line], capture_output=True, text=True)
    return r.stdout + r.stderr

last = {}
def walk(bot, x, y, z):
    key = (round(x), round(y))
    if last.get(bot, (None, 0))[0] == key and time.time() - last[bot][1] < 25:
        return
    last[bot] = (key, time.time())
    console(f'bots moveto {bot} {x:.1f} {y:.1f} {z:.1f} 60 walk')

done = set()
end = time.time() + MINUTES * 60
while time.time() < end and len(done) < len(BOTS):
    for bot in BOTS:
        if bot in done:
            continue
        out = console(f'bots prey {bot} status')
        m = re.search(r'stage (\d) progress (\d+)/(\d+) in zone (\d) ambushed (\d) combat (\d) alive (\d) hp (\d+) crystal (\S+) (\S+) (\S+)', out)
        if not m:
            print(bot, 'no hunt:', out.strip()[-120:]); done.add(bot); continue
        stage, alive = int(m[1]), int(m[7])
        objects = [(float(d), t, float(x), float(y), float(z)) for t, x, y, z, d in
                   re.findall(r'object (\w+) (\S+) (\S+) (\S+) dist (\S+)', out)]
        print(f"{time.strftime('%H:%M:%S')} {bot} stage {stage} {m[2]}/{m[3]} hp {m[8]} combat {m[6]} | " + ', '.join(f'{t} {d:.0f}' for d, t, *_ in sorted(objects)), flush=True)
        if stage == 3 or (stage == 2 and UNTIL == 'progress'):
            done.add(bot); continue
        if not alive:
            console(f'revive {bot}'); continue
        hostile = [o for o in objects if o[1] in ('Ambusher', 'CoalescedAnguish', 'Target')]
        if hostile:
            last.pop(bot, None)
            if hostile[0][0] > 40:
                walk(bot, *hostile[0][2:])
            print('   ', console(f'bots prey {bot} use').strip()[-80:]); continue
        order = {'WoundedPrey': 0, 'AmbushTrail': 1, 'Remnant': 2}
        objects.sort(key=lambda o: (order.get(o[1], 3), o[0]))
        if not objects:
            if stage == 2:
                walk(bot, float(m[9]) + 2, float(m[10]), float(m[11]))
            continue
        d, t, x, y, z = objects[0]
        if t != 'AmbushTrail' and d < 4.5:
            print('   ', console(f'bots prey {bot} use').strip()[-80:]); time.sleep(0.3)
        else:
            # stop short of a trap: walking onto it springs it
            if t == 'Trap' and d > 0:
                pos = re.search(r'at \((\S+), (\S+), ', console(f'bots position {bot}'))
                bx, by = float(pos[1]), float(pos[2])
                n = max(((x - bx) ** 2 + (y - by) ** 2) ** 0.5, 0.1)
                x, y = x - 3 * (x - bx) / n, y - 3 * (y - by) / n
            walk(bot, x, y, z)
    time.sleep(1)
print('done', sorted(done))
