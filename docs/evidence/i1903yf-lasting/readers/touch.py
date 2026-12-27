"""touch.py SLICE SERVERLOG STOPFILE OUT: in every Nalorakk fight of a party u? or t? (w? in the first wave), from 30 s on and every 40 s, one member is put beside an
Echo that has settled (4 s old or more; in turn the one with the farthest and with the nearest second Echo): the members in turn, another first one per party. Nobody is moved from the
start of an Overwhelming Onslaught until 6 s after its last hit: it strikes whoever is out of Zul'jarra's barrier five times as hard. One line per touch."""
import os, re, subprocess, sys, time
SLICE, LOG, STOP, OUT = sys.argv[1:5]; ROOT = '/home/accoleon/wowmidnight'
ORDER = ['Menvar', 'Mirelda', 'Mogrun', 'Mabreda', 'Morvik']
fights = {}; out = open(OUT, 'a', buffering=1)
f = open(LOG, errors='replace'); f.seek(0, 2 if len(sys.argv) < 6 else 0); n = 0   # a fifth argument: from the log's start
def console(line):
    r = subprocess.run([f'{ROOT}/tools/observe/observe', SLICE, 'console', line], capture_output=True, text=True); return (r.stdout + r.stderr).strip().replace('\n', ' ')[:160]
while not os.path.exists(STOP):
    line = f.readline()
    if line:
        m = re.search(r'i(\d+) Nalorakk: (?:engaged by \w+?([wutvxs][a-n])$|.*)', line.strip())
        if m and m[2]: fights[int(m[1])] = dict(tag=m[2], at=time.time(), echoes={}, next=time.time() + 30, barrier=0, n=len(fights)); continue
        m = re.search(r'i(\d+) .*mark expires on \w+ at \(([-\d.]+), ([-\d.]+)\).*247301-(\w+)', line)
        if m and int(m[1]) in fights: fights[int(m[1])]['echoes'][m[4]] = (float(m[2]), float(m[3]), time.time())
        m = re.search(r'i(\d+) .*247301-(\w+)\S* vanishes', line)
        if m and int(m[1]) in fights: fights[int(m[1])]['echoes'].pop(m[2], None)
        m = re.search(r"i(\d+) Nalorakk: Overwhelming Onslaught (final hit)?", line)
        if m and int(m[1]) in fights: fights[int(m[1])]['barrier'] = time.time() + (6 if m[2] else 30)
        m = re.search(r"i(\d+) Nalorakk (?:defeated|combat 2 s after)", line)
        if m: fights.pop(int(m[1]), None)
        continue
    for inst, x in list(fights.items()):
        now = time.time()
        if now < max(x['next'], x['barrier']): continue
        if now - x['at'] > 260: fights.pop(inst); continue
        old = [(e, p) for e, p in x['echoes'].items() if now - p[2] >= 4]
        if not old: x['next'] = now + 2; continue
        def gap(p): return min([((p[0] - q[0]) ** 2 + (p[1] - q[1]) ** 2) ** .5 for _, q in old if q is not p] or [99])
        e, p = (min if x['n'] % 2 else max)(old, key=lambda v: gap(v[1])); who = ORDER[x['n'] % 5] + x['tag']; x['n'] += 1; n += 1
        out.write(f"{now:.3f} i{inst} {who} echo {e} at {p[0]} {p[1]} next {gap(p):.1f} | {console(f'bots teleport {who} {p[0] + 1.0} {p[1] + 1.0} -23.2 2825')}\n"); x['next'] = now + 40
    time.sleep(0.1)
print('touches', n)
