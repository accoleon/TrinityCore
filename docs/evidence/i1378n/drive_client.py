"""Plays the client character's hunt with client input up to a stage: teleports beside a hunt object, targets it, presses
the interact and attack keys, takes a screenshot the first time each kind of thing appears and at every change of the
crystal widget, and prints the client's answer for each.

usage: drive_client.py <slice> <minutes> <stop stage> <character> <target name> <trap name> <shot prefix> [<kinds done>]
Run binds.test first (keys CTRL-J interact, CTRL-K/L/H/G attacks; Lua PW reads the widget, BA the buffs).
"""
import re, subprocess, sys, time
SLICE, MINUTES, STOP, CHAR, TARGET, TRAP, PREFIX = sys.argv[1], float(sys.argv[2]), int(sys.argv[3]), *sys.argv[4:8]
seen = set(sys.argv[8].split(',')) if len(sys.argv) > 8 else set()
ROOT = '/home/accoleon/wowmidnight/'
NAMES = {'CoalescingAnguish': 'Minor Coalescing Anguish', 'CoalescedAnguish': 'Minor Coalesced Anguish', 'Trap': TRAP,
         'Crystal': 'Charged Anguish Crystal', 'Ambusher': TARGET, 'WoundedPrey': TARGET, 'Target': TARGET,
         'Remnant': 'Remnant of Anguish'}
HOSTILE = ('Ambusher', 'CoalescedAnguish', 'Target')


def run(*a):
    r = subprocess.run(a, capture_output=True, text=True, cwd=ROOT)
    return r.stdout + r.stderr


def console(line):
    return run(ROOT + 'tools/observe/observe', SLICE, 'console', line)


def wth(*a):
    return (run(ROOT + 'tools/observe/observe', SLICE, 'wth', *a).strip().splitlines() or [''])[-1]


def lua(code):
    return wth('eval', CHAR, code)


def key(k):
    run(ROOT + 'client.sh', SLICE, 'key', k)


def shot(label):
    m = re.search(r'(\S+\.png)', run(ROOT + 'client.sh', SLICE, 'shot', '--name', f'{PREFIX}-{label}'))
    print(f'    shot {m[1].split("/")[-1] if m else "FAILED"}', flush=True)


def go(x, y, z, o):
    run(ROOT + 'client.sh', SLICE, 'type', f'.go xyz {x:.1f} {y:.1f} {z:.1f} 0 {o}')
    time.sleep(1.5)


def first(kind):
    if kind in seen:
        return False
    seen.add(kind)
    return True


progress = None
end = time.time() + MINUTES * 60
while time.time() < end:
    out = console(f'bots prey {CHAR} status')
    m = re.search(r'stage (\d) progress (\d+)/(\d+) .* ambushed (\d) combat (\d) alive (\d) hp (\d+)', out)
    if not m:
        print('no hunt', out[-300:])
        break
    objects = sorted((float(d), t, float(x), float(y), float(z)) for t, x, y, z, d in
                     re.findall(r'object (\w+) (\S+) (\S+) (\S+) dist (\S+)', out))
    print(time.strftime('%H:%M:%S'), f'stage {m[1]} {m[2]}/{m[3]} ambushed {m[4]} combat {m[5]} hp {m[7]} |',
          ', '.join(f'{t} {d:.0f}' for d, t, *_ in objects), flush=True)
    if m[4] == '1' and first('Ambush'):
        shot('ambush-warning')
        print('    buffs', lua('return BA()'), flush=True)
    if (m[1], m[2]) != progress:
        progress = (m[1], m[2])
        widget = lua('return PW()')
        state = re.search(r'"state":(\d)', widget)
        print('    widget', widget, flush=True)
        if state and first(f'widget{state[1]}'):
            shot(f'widget{state[1]}')
    if int(m[1]) >= STOP:
        break
    wounded = [o for o in objects if o[1] in ('WoundedPrey', 'AmbushTrail')]
    hostile = [o for o in objects if o[1] in HOSTILE]
    if hostile:
        d, t, x, y, z = hostile[0]
        if d > 6:
            go(x + 2, y, z, 3.14)
        wth('do', CHAR, 'target', NAMES[t])
        if first(f'fight{t}'):
            time.sleep(1.5)
            shot(f'fight-{t}')
            print('    buffs', lua('return BA()'), flush=True)
        for k in ('ctrl+j', 'ctrl+g', 'ctrl+k', 'ctrl+l', 'ctrl+h'):
            key(k)
            time.sleep(0.5)
        continue
    objects = wounded or [o for o in objects if not (o[1] == 'Remnant' and 'Remnant' in seen)]
    if not objects:
        time.sleep(2)
        continue
    d, t, x, y, z = sorted(objects, key=lambda o: ({'WoundedPrey': 0, 'AmbushTrail': 0, 'Remnant': 1}.get(o[1], 2), o[0]))[0]
    if t == 'AmbushTrail':
        go(x, y, z, 0)
        if first('AmbushTrail'):
            shot('ambush-trail')
        continue
    if d > 4 or d < 2:
        go(x + 3, y, z + 0.5, 3.14)
    new = first(t)
    if t != 'Remnant':
        wth('do', CHAR, 'target', NAMES[t])
    if new:
        shot(f'{t}-before')
    key('ctrl+j')
    if new:
        time.sleep(0.6)
        shot(f'{t}-using')
    time.sleep(3.5 if t == 'Crystal' else 2.0)
    if new:
        shot(f'{t}-after')
        print('    buffs', lua('return BA()'), flush=True)
print('seen', ','.join(sorted(seen)))
