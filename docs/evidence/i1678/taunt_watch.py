#!/usr/bin/env python3
"""Follow the slice's Server.log; when Nek'zali begins Possession Barrage (1284103) on one tank, have the other
tank taunt her <offset> s later through `.bots cast`. Offsets cycle through argv[2:] (seconds), one per cast.
Usage: taunt_watch.py <slice> [--hold N] [--suffix S] <offset>... ; writes one line per action with wall-clock times.
--hold N: for the first N casts, set her health back to 95% after the taunt (`.bots enemyhp`), so Stage One and its
36 s Barrage timer last. The taunt is `.bots cast <bot> <spell> creature:259927 100` (the trailing 100 clears the
bot's cooldowns and global cooldown, so the taunt is not refused NOT_READY by the bot's own rotation)."""
import re, subprocess, sys, time, threading
from pathlib import Path

args = sys.argv[1:]
slice_ = args.pop(0)
hold = 0
suffix = 'z'
while args and args[0].startswith('--'):
    k = args.pop(0)
    if k == '--hold': hold = int(args.pop(0))
    elif k == '--suffix': suffix = args.pop(0)
offsets = [float(x) for x in args] or [3.0]
root = Path('/home/accoleon/wowmidnight')
log = root / 'stacks/active' / slice_ / 'logs/worldserver/Server.log'
TAUNT = {f'Hornarbris{suffix}': 355, f'Vorgufen{suffix}': 6795}
start = re.compile(r'\[3470 t=([\d.]+)s i(\d+)\] .*casts 1284103 Possession Barrage on (\S+)')
n = 0

def say(msg):
    print(f'{time.strftime("%H:%M:%S")}.{int(time.time()*1000)%1000:03d} {msg}', flush=True)

def console(cmd):
    r = subprocess.run([str(root / 'tools/observe/observe'), slice_, 'console', cmd], capture_output=True, text=True)
    return (r.stdout.strip().splitlines() or [''])[0]

def taunt(tankA, off, t, inst, idx):
    time.sleep(off)
    others = [b for b in TAUNT if b != tankA]
    if not others:
        say(f'cast on {tankA} (not a tank): no taunt'); return
    b = others[0]
    sent = time.time()
    reply = console(f'bots cast {b} {TAUNT[b]} creature:259927 100')
    say(f'TAUNT i{inst} barrage_t={t} tankA={tankA} tankB={b} spell={TAUNT[b]} planned_offset={off} '
        f'console_rtt={time.time()-sent:.2f}s reply={reply}')
    if idx <= hold:
        say(f'HOLD {console(f"bots enemyhp {b} 259927 95")}')

import os
f = open(log); f.seek(0, 2); ino = os.fstat(f.fileno()).st_ino
while True:
    line = f.readline()
    if not line:
        time.sleep(0.05)
        try:
            if os.stat(log).st_ino != ino:  # the worldserver restarted: Server.log is a new file
                f.close(); f = open(log); ino = os.fstat(f.fileno()).st_ino; say('reopened Server.log')
        except FileNotFoundError:
            pass
        continue
    m = start.search(line)
    if m:
        off = offsets[n % len(offsets)]; n += 1
        say(f'START #{n} i{m.group(2)} t={m.group(1)} on {m.group(3)} -> taunt in {off}s')
        threading.Thread(target=taunt, args=(m.group(3), off, m.group(1), m.group(2), n), daemon=True).start()
