"""make_stage.py ROUND UZ.sqlite OUT: fourteen parties. a-g on the stairs (i1903uw's parties with their cooldowns: three of route blood, four of log-22980036, +21),
h-n at the ridge gather beside Sentinel of Winter (i1903uz's parties: three of log-23351536 at +20, four of log-22980036 at +21) with the cooldowns the
same party of i1903uz had left as it began that gather."""
import re, sys, json, sqlite3
A = '/home/accoleon/wowmidnight/stacks/active/'
rnd, arch, out = int(sys.argv[1]), sys.argv[2], sys.argv[3]; first = 'phjt'[rnd - 1]
def parties(f):
    s = re.sub(r'(?m)^#.*\n', '', open(f).read()); s = s[s.index('bot '):]
    ends = [m.end() for m in re.finditer(r'^party .*\n(?:  .*\n)+', s, re.M)]
    return [s[a:b] for a, b in zip([0] + ends, ends)]
def rename(p, letter):
    for n in sorted(set(re.findall(r'(?m)^bot (\w+)', p)), key=len, reverse=True): p = re.sub(rf'\b{n}\b', n[:-2] + first + letter, p)
    return p.rstrip('\n') + '\n'
res = []
for i, p in enumerate(parties(A + 'i1903uw/tree/docs/evidence/i1903uw-stairs/set.stage')[(rnd - 1) * 7 % 14:][:7]):
    if i >= 3: p = p.replace('keystone_route blood', 'keystone_route log-22980036').replace('pulls_done 29', 'pulls_done 35')
    res.append(rename(p, 'abcdefg'[i]))
c = sqlite3.connect(f'file:{arch}?mode=ro', uri=True); ridge = {}
whole = parties(A + 'i1903uz/tree/docs/evidence/i1903uz-whole/set.stage')
for k, run, inst, start, route in c.execute('select id,run_id,instance_id,started_ms,route from keystone_run').fetchall():
    mem = dict(c.execute('select guid,name from keystone_member where keystone_run=?', (k,))); g = ','.join(map(str, mem)); lab = next(iter(mem.values()))[-2:]
    at = c.execute(f"select min(t) from event_row where run_id={run} and guid in ({g}) and feature='pull' and type='route_pull' and json_extract(payload,'$.route_pull')=35").fetchone()[0]
    p = next((x for x in whole if re.search(rf'(?m)^bot \w+{lab} ', x)), None)
    if not at or not p: continue
    cds = {}
    for t, who, q in c.execute(f"select t,guid,payload from event_row where run_id={run} and guid in ({g}) and feature='cooldown' and type='cast' and t between {start} and {at} order by t"):
        q = json.loads(q)
        if q['cooldown_ms'] >= 20000: cds[mem[who], q['spell']] = round((t + q['cooldown_ms'] - at) / 1000)
    ridge.setdefault(route, []).append((lab, p.rstrip('\n') + '\n  cleared 3207\n  pulls_done 34\n' + ''.join(f'  cooldown {n} {s} {l}\n' for (n, s), l in sorted(cds.items()) if l >= 3)))
for v in ridge.values(): v.sort()
a, b = ridge['log-23351536'], ridge['log-22980036']; assert len(a) >= 5 and len(b) >= 7, (len(a), len(b))
# The parties turn over from round to round; the one of the 450 s (wb) is in every round.
pick = [next(x for x in a if x[0] == 'wb')] + [[x for x in a if x[0] != 'wb'][(2 * (rnd - 1) + j) % (len(a) - 1)] for j in (0, 1)] + [b[(4 * (rnd - 1) + j) % len(b)] for j in range(4)]
res += [rename(p, 'hijklmn'[i]) for i, (_, p) in enumerate(pick)]
open(out, 'w').write('# Round %d: seven parties on the stairs, seven at the ridge gather beside Sentinel of Winter: readers/make_stage.py.\n\n' % rnd + '\n'.join(res))
print(rnd, 'ridge parties of', [x[0] for x in pick], len(re.findall(r'(?m)^bot ', '\n'.join(res))), 'bots')
