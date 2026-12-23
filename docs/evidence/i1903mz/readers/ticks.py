"""ticks.py BINARY SERVER.log PERF.txt OFFSET EVENTS.sqlite: each world tick over 200 ms with its time, the span and work that made it long, its cause by the sampled frames, and what the events date to that second."""
import sys, re, subprocess, sqlite3, collections, time
binary, log, off, ev = sys.argv[1], sys.argv[2], float(sys.argv[3]), sys.argv[4]
named = subprocess.run([sys.executable, '-I', __file__.replace('ticks.py', 'stacks.py'), binary, log], capture_output=True, text=True).stdout
blocks = []
for l in named.splitlines():
    if l.startswith('=='): blocks.append([l, []])
    else: blocks[-1][1].append(l)
def kv(h): return dict(x.split('=') for x in h.split() if '=' in x and not x.startswith('=='))
RULES = [('ForEachSpellInfo', 'index over every spell, first use'), ('SpawnPoints|CreatureSpawnCells|TransportEntriesBySpawnMap', 'index over every spawn, first use'),
    ('ProvisionSpecSet', 'gear set chosen over every item'), ('readChunk|readFile|loadMap |loadMap$|LoadMapTile|loadData|loadHeight|loadLiquid|BIH::readFromFile|readFromFile|addTile', 'ground files read'),
    ('EnsureGridLoaded|LoadHelper', 'grid objects created')]
def cause(stacks):
    n = collections.Counter()
    for s in stacks:
        for r, c in RULES:
            if re.search(r, s): n[c] += 1; break
    return n
db = sqlite3.connect(ev)
prev = []
print('time PST | tick ms | world thread before maps | longest map update: map wall/cpu/queued ms, waits | cause by samples | events in the second')
for head, stacks in blocks:
    name = head.split()[1]
    if name == 'map_update': prev.append((head, stacks)); continue
    if name == 'world_maps': continue
    k = kv(head); wall, end = int(k['wall_ms']), int(k['end_ms'])
    mine = [p for p in prev if int(kv(p[0])['end_ms']) >= end - wall]; prev = []
    if wall <= 200: continue
    n = cause([s for s in stacks if '_M_do_wait_v' not in s])
    for p in mine: n += cause(p[1])
    top = max(mine, key=lambda p: int(kv(p[0])['wall_ms']), default=None)
    t = 'none over 150 ms'
    if top:
        m = kv(top[0]); t = f"{m['map']} {m['wall_ms']}/{m['cpu_ms']}/{m['queued_ms']}, {m['waits']}"
        if int(m['queued_ms']) * 2 > int(m['wall_ms']): n['waiting for a processor'] += 1
    t1 = off + end / 1000; t0 = t1 - wall / 1000
    rows = db.execute("select type, map, count(*) from event where t between ? and ? and type in ('teleported','map_change','leave','attached','login','trip_open','planned','hop_done','finished','wipe') group by 1,2", (int(t0 * 1000) - 1000, int(t1 * 1000) + 300)).fetchall()
    w = {x: k[x] for x in ('bots', 'sessions', 'cli') if x in k}
    print(f"{time.strftime('%H:%M:%S', time.localtime(t1))} | {wall} | {w or '-'} cpu {k['cpu_ms']} | {t} | {dict(n) or '-'} | {rows}")
