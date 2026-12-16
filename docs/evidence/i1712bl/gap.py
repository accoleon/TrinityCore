# usage: gap.py <bots-events.sqlite> <reference txt> <spec> <before ids> <after ids>
# per ability (pets merged, as Warcraft Logs does): retail k/s, the median before / after k/s over the pulls
import sqlite3, sys, re, statistics
db, ref, spec, before, after = sys.argv[1], sys.argv[2], int(sys.argv[3]), sys.argv[4], sys.argv[5]
label = {253: 'Hunter-BeastMastery 1', 258: 'Priest-Shadow 1'}[spec]
retail, names, sect = {}, {}, None
for line in open(ref):
    if line.startswith('=='):
        sect = line.strip()
        continue
    if sect and label in sect and 'DamageDone' in sect:
        m = re.match(r'\s+(\d+) (.+?)\s+(\d+)\s+([\d.]+) k/s', line)
        if m:
            retail[int(m.group(1))] = float(m.group(4)); names[int(m.group(1))] = m.group(2).strip()
c = sqlite3.connect('file:%s?mode=ro' % db, uri=True)
def side(ids):
    out = {}
    for n in ids.split(','):
        dur = c.execute('select (ended_ms-opened_ms)/1000.0 from encounter where id=?', (n,)).fetchone()[0]
        rows = c.execute("select s.spell, sum(s.amount) from encounter_spell s join encounter_player p on p.guid=s.guid and p.encounter=s.encounter where s.encounter=? and p.spec=? and s.kind='damage' group by s.spell", (n, spec)).fetchall()
        for sp, amt in rows:
            sp = {0: 1}.get(sp, sp)
            out.setdefault(sp, []).append(amt / dur / 1000)
        for sp in out:
            out[sp] += [0.0] * 0
    k = len(ids.split(','))
    return {sp: statistics.median(v + [0.0] * (k - len(v))) for sp, v in out.items()}
b, a = side(before), side(after)
alias = {34026: 83381, 147193: 413231}
print('%-9s %-34s %8s %8s %8s' % ('spell', 'ability', 'retail', 'before', 'after'))
keys = sorted(set(retail) | set(b) | set(a), key=lambda s: -(retail.get(s, 0) + a.get(s, 0)))
for s in keys:
    ours = alias.get(s, s)
    if s in alias.values() and s not in retail and any(alias[r] == s for r in alias if r in retail):
        continue
    r = retail.get(s, 0.0)
    print('%-9s %-34s %8.1f %8.1f %8.1f' % (s, names.get(s, ''), r, b.get(ours, 0.0), a.get(ours, 0.0)))
