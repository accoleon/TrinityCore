"""Every final fight of the staged hunters: outcome, the target's casts, and the damage the hunter took by ability.

usage: fights.py <gen_prey_higher.py's directory> <bots-events.sqlite> <Server.log> [older Server.log parts first ...]
"""
import collections, json, re, sqlite3, sys

sys.path.insert(0, sys.argv[1])
sys.dont_write_bytecode = True
import gen_prey_higher as g

NAMES = {s: n for s, (n, *_) in g.SPELL.items()}
entry_of = {e: (g.TARGETS[i][0], d) for d, es in (('Hard', g.HARD), ('Nightmare', g.NIGHTMARE)) for i, e in enumerate(es)}
casts, outcome, hunter, order = collections.defaultdict(collections.Counter), {}, {}, []
for path in sys.argv[3:]:
    for line in open(path, errors='replace'):
        if m := re.search(r'target (\d+) of (\w+) appears', line):
            hunter[m[2]] = int(m[1])
            if int(m[1]) not in order:
                order.append(int(m[1]))
        elif m := re.search(r'Prey hunt: (\w+) (killed its target|lost the fight)', line):
            if m[1] in hunter:
                outcome.setdefault(hunter[m[1]], (m[1], []))[1].append('won' if 'killed' in m[2] else 'lost')
        elif m := re.search(r'SMART_ACTION_CAST:: Creature-\d+-\d+-\d+-\d+-(\d+)-\w+ casts spell (\d+) .* result 0$', line):
            if int(m[1]) in entry_of:
                casts[int(m[1])][int(m[2])] += 1
db = sqlite3.connect(f'file:{sys.argv[2]}?mode=ro', uri=True)
damage, window = collections.defaultdict(collections.Counter), {}
for t, guid, payload in db.execute("SELECT t, guid, payload FROM event WHERE subsystem='Combat' AND feature='damage' AND type='taken'"):
    p = json.loads(payload)
    if p['source_entry'] in entry_of:
        damage[p['source_entry']][p['spell']] += p['damage']
for e in sorted(entry_of, key=lambda e: (entry_of[e][1], g.HARD.index(e) if e in g.HARD else g.NIGHTMARE.index(e))):
    index, d = (g.HARD.index(e), 2) if e in g.HARD else (g.NIGHTMARE.index(e), 3)
    want = [a[0] for a in g.kit_of(index, d)]
    total = sum(damage[e].values()) or 1
    print(f"{entry_of[e][0]} ({entry_of[e][1]}) {e} | {outcome.get(e, ('-', ['not finished' if e in order else 'NOT FOUGHT']))[0]}: {', '.join(outcome.get(e, ('', ['not finished' if e in order else 'NOT FOUGHT']))[1])}"
          f" | casts: {', '.join(f'{NAMES.get(s, s)} {n}' for s, n in casts[e].items()) or 'none logged'}"
          f" | not cast: {', '.join(NAMES[s] for s in want if s not in casts[e]) or '-'}"
          f" | taken: {', '.join(f'{s or chr(109)+chr(101)+chr(108)+chr(101)+chr(101)} {100 * n // total}%' for s, n in damage[e].most_common(4)) or 'none'}")
