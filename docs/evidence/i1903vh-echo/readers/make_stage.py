"""make_stage.py SET.stage OUT_PREFIX LOG.sqlite BLOOD.sqlite: two rounds of fourteen parties at +21 after Loa Speaker Nanea out of the
parties of SET.stage (seven of each route), each with the cooldowns one whole key of its route's archive had left at her death: last cast
plus the recovery (the spell's, or the shortest gap between two casts of it when that is shorter; talents shorten it)."""
import collections as C, json, re, sqlite3, subprocess, sys
src, out, logdb, blooddb = sys.argv[1:5]; W = '/home/accoleon/wowmidnight/dev-tools/wowdb2/bin/wowdb2'; base = {}
PULLS = {'blood': 34, 'log-22980036': 40}
def rec(s):
    if s not in base:
        def rows(t):
            r = json.loads(subprocess.run([W, '--json', 'find', t, '--where', f'SpellID={s}'], capture_output=True, text=True).stdout or '[]')
            r = r if isinstance(r, list) else r.get('rows', r.get('matches', [])); return [x.get('fields', x) for x in r]
        r = [x for x in rows('SpellCooldowns') if not x.get('DifficultyID')]
        base[s] = max([max(x['RecoveryTime'], x['CategoryRecoveryTime']) for x in r] or [0]) / 1000
    return base[s]
def keys(path, want):
    db = sqlite3.connect(f'file:{path}?mode=ro', uri=True); got = []; gaps = C.defaultdict(list)
    for k, a, inst, run in db.execute('select id,started_ms,instance_id,run_id from keystone_run').fetchall():
        mem = dict(db.execute('select guid,name from keystone_member where keystone_run=?', (k,))); lab = next(iter(mem.values()))[-2:]
        if not want(lab): continue
        e = db.execute("select max(c.end_ms) from creature_combat c join unit u on u.id=c.unit where c.run_id=? and c.instance_id=? and u.name='Loa Speaker Nanea'", (run, inst)).fetchone()[0]
        if not e: continue
        G = ','.join(map(str, mem)); casts = C.defaultdict(list)
        for t, g, p in db.execute(f"select t,guid,payload from event_row where run_id={run} and feature='rotation' and type in('cast_verified','cast_unverified') and guid in ({G}) and t between {a} and {e+400000} order by t"):
            p = json.loads(p)
            if p.get('spell'): casts[mem[g][:-2], p['spell']].append(t)
        for q, at in casts.items(): gaps[q] += [(y - x) / 1000 for x, y in zip(at, at[1:]) if y - x > 20000]
        got.append((lab, e, casts))
    return sorted(got, key=lambda x: x[0]), gaps
A = {'log-22980036': keys(logdb, lambda l: l[0] != 'b'), 'blood': keys(blooddb, lambda l: True)}
text = re.sub(r'(?m)^#.*\n', '', open(src).read()); parts = [p for p in re.split(r'(?m)^(?=party )', text)]
# a party's bots stand before its `party` block
blocks = []; carry = ''
for p in re.split(r'(?m)^(?=bot Morvik)', text):
    if p.strip(): blocks.append(p)
assert len(blocks) == 14
for rnd, tag in ((0, 'v'), (1, 'x')):
    parties = []
    res = ['# Fourteen parties at +21 after Loa Speaker Nanea, seven of route blood and seven of log-22980036: readers/make_stage.py.', '']
    n = C.Counter()
    for i, p in enumerate(blocks):
        route = re.search(r'keystone_route (\S+)', p)[1]; ks, gaps = A[route]; lab, e, casts = ks[(n[route] + 7 * rnd) % len(ks)]; n[route] += 1
        p = re.sub(r'(?m)^  (cooldown|cleared|pulls_done|dead|used) .*\n?', '', p).rstrip('\n')
        for nm in re.findall(r'(?m)^bot (\S+) ', p): p = re.sub(rf'\b{nm}\b', nm[:-2] + tag + 'abcdefghijklmn'[i], p)
        p = re.sub(r'(?m)^(  keystone_route .*)$', rf'\1\n  cleared 3207,3208\n  pulls_done {PULLS[route]}', p)
        new = re.findall(r'(?m)^bot (\S+) ', p); L = []
        for (who, s), at in sorted(casts.items()):
            if rec(s) < 20: continue
            b = [t for t in at if t <= e]
            if not b: continue
            left = round((b[-1] - e) / 1000 + min([g for g in gaps[who, s] if g >= .4 * rec(s)] + [rec(s)]))
            m = next((x for x in new if x.startswith(who)), None)
            if left >= 3 and m: L.append(f'  cooldown {m} {s} {left}')
        print(rnd + 1, tag + 'abcdefghijklmn'[i], route, 'cooldowns of key', lab, len(L)); at = p.index('\nparty '); res += [p[:at], '']; parts_ = p[at + 1:]; parties += [parts_] + L + ['']
    open(f'{out}{rnd+1}.stage', 'w').write('\n'.join(res + parties) + '\n')
