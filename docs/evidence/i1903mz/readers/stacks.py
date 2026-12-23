"""stacks.py BINARY SERVER.log: every BOTPERF_STALL line with the BOTPERF_STACK samples inside its span, frames named."""
import sys, re, subprocess, collections
binary, log = sys.argv[1:3]
syms = []
for l in subprocess.run(['nm', '-nC', '--defined-only', binary], capture_output=True, text=True).stdout.splitlines():
    p = l.split(' ', 2)
    if len(p) == 3 and p[1] in 'tTwWuUvV': syms.append((int(p[0], 16), p[2]))
import bisect
addrs = [a for a, _ in syms]
def name(off):
    i = bisect.bisect_right(addrs, off) - 1
    n = syms[i][1]
    n = re.sub(r'\(anonymous namespace\)', 'anon', n)
    d = 0; o = ''
    for c in n:
        if c == '<': d += 1
        elif c == '>': d = max(0, d - 1)
        elif d == 0:
            if c == '(' and o and not o.endswith('operator'): break
            o += c
    return o or n[:60]
stalls, stacks = [], []
for l in open(log):
    m = re.match(r'INFO BOTPERF_(STALL|STACK) (\S+) (?:map=(\d+) )?(.*)', l)
    if not m: continue
    if m[1] == 'STALL':
        kv = dict(x.split('=') for x in m[4].split())
        stalls.append((m[2], m[3], int(kv['end_ms']), int(kv['wall_ms']), m[4]))
    else:
        a = re.match(r'at_ms=(\d+) run_ms=(\d+) (.*)', m[4])
        stacks.append((m[2], m[3], int(a[1]), int(a[2]), a[3].split()))
for s in stalls:
    print(f'== {s[0]} map={s[1]} {s[4]}')
    if s[0] == 'world_maps': continue
    for t in stacks:
        if t[0] == s[0] and t[1] == s[1] and abs((t[2] - t[3]) - (s[2] - s[3])) <= 12:
            f = [name(int(x, 16)) if x != '~' else '~' for x in t[4]]
            out = []
            for x in f:
                if not (x == '~' and out and out[-1] == '~'): out.append(x)
            print(f'   +{t[3]}: ' + ' < '.join(out[:-3]))
