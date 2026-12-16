# usage: gap.py <bots-events.sqlite> <reference txt> <before ids> <after ids>
# Shadow Priest per ability against the reference player: retail k/s, then per side the median over its pulls of
# k/s, casts per minute and damage per hit. Our ids that Warcraft Logs reports under another id are summed under it.
import sqlite3, sys, re, statistics
db, ref, before, after = sys.argv[1:5]
SPEC, LABEL = 258, 'Priest-Shadow 1'
ALIAS = {147193: [413231, 1264176, 1264177], 120644: [390964, 120644], 373277: [373279], 373280: [1243105, 1243106]}
CASTS = {147193: [341263], 373280: [], 373277: []}
retail, names, sect = {}, {}, None
for line in open(ref):
    if line.startswith('=='):
        sect = line.strip(); continue
    if sect and LABEL in sect and 'DamageDone' in sect:
        m = re.match(r'\s+(\d+) (.+?)\s+(\d+)\s+([\d.]+) k/s', line)
        if m:
            retail[int(m.group(1))] = float(m.group(4)); names[int(m.group(1))] = m.group(2).strip()
c = sqlite3.connect('file:%s?mode=ro' % db, uri=True)
def pull(n):
    dur = c.execute('select (ended_ms-opened_ms)/1000.0 from encounter where id=?', (n,)).fetchone()[0]
    rows = c.execute("select s.spell, s.kind, sum(s.amount), sum(s.hits) from encounter_spell s join encounter_player p on p.guid=s.guid and p.encounter=s.encounter where s.encounter=? and p.spec=? and s.kind in ('damage','cast') group by s.spell, s.kind", (n, SPEC)).fetchall()
    d = {}
    for sp, kind, amt, hits in rows:
        d[(sp, kind)] = (amt, hits)
    return dur, d
def side(ids):
    pulls = [pull(int(n)) for n in ids.split(',')]
    def stat(key):
        ours = ALIAS.get(key, [key]); casts = CASTS.get(key, ours)
        ks, cpm, ph = [], [], []
        for dur, d in pulls:
            amt = sum(d.get((s, 'damage'), (0, 0))[0] for s in ours); hits = sum(d.get((s, 'damage'), (0, 0))[1] for s in ours)
            cs = sum(d.get((s, 'cast'), (0, 0))[1] for s in casts)
            ks.append(amt / dur / 1000); cpm.append(cs / dur * 60); ph.append(amt / hits / 1000 if hits else 0)
        return statistics.median(ks), statistics.median(cpm), statistics.median(ph)
    return stat, pulls
bs, bp = side(before); as_, ap = side(after)
ours_ids = set(k[0] for _, d in bp + ap for k in d if k[1] == 'damage')
aliased = set(x for v in ALIAS.values() for x in v)
keys = list(retail) + sorted(i for i in ours_ids if i not in retail and i not in aliased)
print('%-8s %-24s %7s | %22s | %22s' % ('spell', 'ability', 'retail', 'before k/s cpm k/hit', 'after k/s cpm k/hit'))
for k in sorted(keys, key=lambda s: -(retail.get(s, 0) + as_(s)[0])):
    b, a = bs(k), as_(k)
    print('%-8s %-24s %7.1f | %6.1f %6.1f %7.1f | %6.1f %6.1f %7.1f' % (k, names.get(k, '')[:24], retail.get(k, 0.0), *b, *a))
for lbl, pulls in (('before', bp), ('after', ap)):
    tot = [sum(v[0] for (s, kind), v in d.items() if kind == 'damage') / dur / 1000 for dur, d in pulls]
    print('%s total per pull: %s k/s (retail %.1f)' % (lbl, ' '.join('%.1f' % t for t in tot), sum(retail.values())))
