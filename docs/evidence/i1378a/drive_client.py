"""Plays the client character's hunt with client input: teleports it beside a hunt object, targets it, presses the interact
key and the attack keys, and prints the crystal widget 7663 the client shows after every change of progress.

usage: drive_client.py <slice> <minutes> <stop stage 2|3> <character> [<target name> <trap name>]
Keys: CTRL-J interact, CTRL-K/L/H/G attacks (bound beforehand); Lua function PW reads the widget.
"""
import re, subprocess, sys, time
SLICE, MINUTES, STOP, CHAR = sys.argv[1], float(sys.argv[2]), int(sys.argv[3]), sys.argv[4]
ROOT = '/home/accoleon/wowmidnight/'
NAMES = {'CoalescingAnguish': 'Minor Coalescing Anguish', 'CoalescedAnguish': 'Minor Coalesced Anguish', 'Trap': 'Void-Warped Trap',
         'Crystal': 'Charged Anguish Crystal'}
if len(sys.argv) > 5:
    NAMES['Trap'] = sys.argv[6]
for t in ('Ambusher', 'WoundedPrey', 'Target'):
    NAMES[t] = sys.argv[5] if len(sys.argv) > 5 else 'Consul Nebulor'
HOSTILE = ('Ambusher', 'CoalescedAnguish', 'Target')

def run(*a):
    r = subprocess.run(a, capture_output=True, text=True, cwd=ROOT)
    return r.stdout + r.stderr
def console(line): return run(ROOT + 'tools/observe/observe', SLICE, 'console', line)
def wth(*a): return run(ROOT + 'tools/observe/observe', SLICE, 'wth', *a).strip().splitlines()[-1]
def key(k): run(ROOT + 'client.sh', SLICE, 'key', k)
def go(x, y, z):
    run(ROOT + 'client.sh', SLICE, 'type', f'.go xyz {x:.1f} {y:.1f}' + (f' {z:.1f} 0' if z is not None else '')); time.sleep(1.5)

progress = None
end = time.time() + MINUTES * 60
while time.time() < end:
    out = console(f'bots prey {CHAR} status')
    m = re.search(r'stage (\d) progress (\d+)/(\d+) .* combat (\d) alive (\d) hp (\d+) crystal (\S+) (\S+) (\S+)', out)
    if not m:
        print('no hunt', out[-200:]); break
    objects = sorted((float(d), t, float(x), float(y), float(z)) for t, x, y, z, d in re.findall(r'object (\w+) (\S+) (\S+) (\S+) dist (\S+)', out))
    print(time.strftime('%H:%M:%S'), f'stage {m[1]} {m[2]}/{m[3]} hp {m[6]} combat {m[4]} |', ', '.join(f'{t} {d:.0f}' for d, t, *_ in objects), flush=True)
    if (m[1], m[2]) != progress:
        progress = (m[1], m[2])
        print('    widget', wth('eval', CHAR, 'return PW()'), flush=True)
    if int(m[1]) >= STOP:
        break
    hostile = [o for o in objects if o[1] in HOSTILE]
    if hostile:
        d, t, x, y, z = hostile[0]
        if d > 6: go(x + 1.5, y, None)
        wth('do', CHAR, 'target', NAMES[t])
        for k in ('ctrl+j', 'ctrl+k', 'ctrl+l', 'ctrl+h', 'ctrl+g'): key(k); time.sleep(0.6)
        continue
    objects = [o for o in objects if o[1] != 'Remnant']
    objects.sort(key=lambda o: ({'WoundedPrey': 0, 'AmbushTrail': 1}.get(o[1], 2), o[0]))
    if not objects:
        time.sleep(3); continue
    d, t, x, y, z = objects[0]
    if t == 'AmbushTrail':
        go(x, y, None); continue
    if d > 4 or d < 2: go(x + 3, y, None)
    print('   ', wth('do', CHAR, 'target', NAMES[t])[:120])
    key('ctrl+j'); time.sleep(3.5 if t == 'Crystal' else 2.6)
