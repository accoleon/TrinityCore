"""make_stage.py SET.stage ARCHIVE.sqlite OUT.stage: the 14 parties of SET at +21 after Loa Speaker Nanea, each with the cooldowns its own key had
left at her death (last cast plus recovery, or the shortest gap between two casts of it), and 7 more whose Rogue and Warrior carry no weapon,
so that the pack drawn to Nalorakk still lives at his first Fury of the War God."""
import collections as C, json, re, sqlite3, subprocess, sys
src, path, out = sys.argv[1:4]; W = '/home/accoleon/wowmidnight/dev-tools/wowdb2/bin/wowdb2'; base = {}
def rec(s):
    if s not in base:
        r = json.loads(subprocess.run([W, '--json', 'find', 'SpellCooldowns', '--where', f'SpellID={s}'], capture_output=True, text=True).stdout or '[]')
        r = r if isinstance(r, list) else r.get('rows', r.get('matches', [])); r = [x.get('fields', x) for x in r]
        base[s] = max([max(x['RecoveryTime'], x['CategoryRecoveryTime']) for x in r if not x.get('DifficultyID')] or [0]) / 1000
    return base[s]
db = sqlite3.connect(f'file:{path}?mode=ro', uri=True); keys = {}; gaps = C.defaultdict(list)
for k, a, inst, run in db.execute('select id,started_ms,instance_id,run_id from keystone_run').fetchall():
    mem = dict(db.execute('select guid,name from keystone_member where keystone_run=?', (k,)))
    e = db.execute("select max(c.end_ms) from creature_combat c join unit u on u.id=c.unit where c.run_id=? and c.instance_id=? and u.name='Loa Speaker Nanea'", (run, inst)).fetchone()[0]
    casts = C.defaultdict(list)
    for t, g, p in db.execute(f"select t,guid,payload from event_row where run_id={run} and feature='rotation' and type in('cast_verified','cast_unverified') and guid in ({','.join(map(str, mem))}) and t between {a} and {e+400000} order by t"):
        p = json.loads(p)
        if p.get('spell'): casts[mem[g], p['spell']].append(t)
    for (who, s), at in casts.items(): gaps[who[:-1], s] += [(y - x) / 1000 for x, y in zip(at, at[1:]) if y - x > 20000]
    keys[next(iter(mem.values()))[-1]] = (e, casts)
text = re.sub(r'(?m)^#.*\n', '', open(src).read())
blocks = [b for b in re.split(r'(?m)^(?=bot Torvenur)', text) if b.startswith('bot Torvenur')]
assert len(blocks) == 14
res = ['# Parties of route log-22980036 at +21 after Loa Speaker Nanea: nya..nyn as logged, nwa..nwg with an unarmed Rogue and Warrior (readers/make_stage.py).', '']; tail = []
for tag, n in (('ny', 14), ('nw', 7)):
    for i in range(n):
        p = blocks[i]; letter = 'abcdefghijklmn'[i]; old = re.findall(r'(?m)^bot (\S+) ', p); e, casts = keys[old[0][-1]]
        p = re.sub(r'(?m)^  (cooldown|cleared|pulls_done|used) .*\n?', '', p).rstrip('\n')
        if tag == 'nw':
            bots = re.split(r'(?m)^(?=bot |party )', p)
            p = ''.join(re.sub(r'(?m)^    (main_hand|off_hand)=.*\n', '', b) if re.match(r'bot \S+ .*(Rogue|Warrior)', b) else b for b in bots)
        L = []
        for (who, s), at in sorted(casts.items()):
            b = [t for t in at if t <= e]
            if rec(s) < 20 or not b: continue
            left = round((b[-1] - e) / 1000 + min([g for g in gaps[who[:-1], s] if g >= .4 * rec(s)] + [rec(s)]))
            if left >= 3: L.append(f'  cooldown {who} {s} {left}')
        p = re.sub(r'(?m)^(  keystone_route .*)$', r'\1\n  cleared 3207,3208\n  pulls_done 40', p) + '\n' + '\n'.join(L)
        for nm in old: p = re.sub(rf'\b{nm}\b', nm[:-3] + tag + letter, p)
        at = p.index('\nparty '); res += [p[:at], '']; tail += [p[at + 1:], '']
        print(tag + letter, len(L), 'cooldowns')
open(out, 'w').write('\n'.join(res + tail) + '\n')
