#!/usr/bin/env python3
"""cpu.py CONTAINER OUT : every second the processor time (ns) of each worldserver thread, until OUT.stop exists."""
import os, subprocess, sys, time
c, out = sys.argv[1:3]
pid = subprocess.check_output(['docker', 'inspect', c, '--format', '{{.State.Pid}}'], text=True).strip()
f = open(out, 'w', buffering=1 << 16); nxt = time.time()
while not os.path.exists(out + '.stop'):
    now = time.time()
    try: tids = os.listdir(f'/proc/{pid}/task')
    except OSError:
        pid = subprocess.check_output(['docker', 'inspect', c, '--format', '{{.State.Pid}}'], text=True).strip(); time.sleep(1); continue
    row = []
    for t in tids:
        try:
            v = open(f'/proc/{pid}/task/{t}/schedstat').read().split()
            row.append(f'{t}:{v[0]}:{v[1]}')
        except OSError: pass
    f.write(f'{now:.3f} ' + ' '.join(row) + '\n'); f.flush()
    nxt += 1; time.sleep(max(0, nxt - time.time()))
