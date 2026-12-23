"""One final fight against Consul Nebulor per staged bot: accept at the Hunt Table, progress 100, stand at the crystal, goal prey.
The hunts are taken one after the other, then all bots start together at the crystal of one zone.
usage: drive_wells.py <slice> <suffix> <zone> [bot stem ...]   (bots staged from wells-1378.stage or wellsheroic-1378.stage)"""
import re, subprocess, sys, time
ROOT = '/home/accoleon/wowmidnight/'
SLICE, SUFFIX = sys.argv[1], sys.argv[2]
ZONE = int(sys.argv[3])
STEMS = sys.argv[4:] or [f'Wellh{c}' for c in 'abcdefghij'] + ['Wellpa', 'Wellwa', 'Wellra', 'Wellda']
MAPS = {1: 0, 2: 0, 3: 2694, 4: 2771}
QUEST = 91114
def console(line):
    for _ in range(4):
        r = subprocess.run([ROOT + 'tools/observe/observe', SLICE, 'console', line], capture_output=True, text=True, cwd=ROOT)
        if 'console timed out' not in r.stdout + r.stderr: break
    return r.stdout + r.stderr
def say(*a): print(time.strftime('%H:%M:%S'), *a, flush=True)
running, ready = {}, []
for i, stem in enumerate(STEMS):
    bot, zone = stem + SUFFIX, ZONE
    console(f'bots teleport {bot} 8551.5 -4924.5 25.6 0')
    for _ in range(8):
        if 'at the Hunt Table' in console(f'bots prey {bot} table'): break
        time.sleep(1)
    out = ''
    for _ in range(3):
        console(f'prey offer {QUEST} {zone}')
        out = console(f'bots prey {bot} accept {QUEST}')
        if 'accepted' in out: break
    if 'accepted' not in out:
        say(bot, 'refused', out.strip()[-120:]); continue
    console(f'prey progress {bot} 100')
    m = re.search(r'crystal (\S+) (\S+) (\S+)', console(f'bots prey {bot} status'))
    x, y, z = map(float, m.groups())
    ready.append((bot, f'{x + 3:.1f} {y:.1f} {z + 1:.1f} {MAPS[zone]}'))
for bot, at in ready:
    console(f'bots teleport {bot} {at}')
    console(f'bots goal {bot} prey')
    running[bot] = time.time()
    say(bot, 'at the crystal', at)
end = time.time() + 420
while running and time.time() < end:
    for bot in list(running):
        s = console(f'bots prey {bot} status')
        if s.strip() and 'progress 100/' not in s:     # none, or the next one
            say(bot, f'hunt over after {time.time() - running.pop(bot):.0f} s'); console(f'bots goal {bot} none')
    time.sleep(1)
for bot in running:
    say(bot, 'not over:', console(f'bots prey {bot} status').strip()[:300]); console(f'bots goal {bot} none')
