#!/usr/bin/env python3
"""host.py OUT : every second the one-minute load, the host's busy jiffies and the processor jiffies of every worldserver on the host, until OUT.stop exists."""
import glob, os, subprocess, sys, time
out = sys.argv[1]; names = {}
def name(cid):
    if cid not in names:
        names[cid] = subprocess.run(['docker', 'inspect', cid, '--format', '{{.Name}}'], capture_output=True, text=True).stdout.strip().lstrip('/') or cid[:12]
    return names[cid]
f = open(out, 'w'); nxt = time.time()
while not os.path.exists(out + '.stop'):
    v = [int(x) for x in open('/proc/stat').readline().split()[1:]]
    busy = sum(v[:8]) - v[3] - v[4]
    row = [f'{time.time():.3f}', open('/proc/loadavg').read().split()[0], str(busy)]
    for p in glob.glob('/proc/[0-9]*'):
        try:
            if open(p + '/comm').read().strip() != 'worldserver': continue
            s = open(p + '/stat').read().rsplit(')', 1)[1].split()
            cg = open(p + '/cgroup').read()
            cid = cg.split('docker-')[-1].split('.')[0] if 'docker-' in cg else cg.strip().rsplit('/', 1)[-1]
            row.append(f'{name(cid)}:{int(s[11]) + int(s[12])}')
        except OSError: pass
    f.write(' '.join(row) + '\n'); f.flush()
    nxt += 1; time.sleep(max(0, nxt - time.time()))
