"""Item 1129: per paladin, Shield of the Righteous 415091 casts and the mana 1270617 returned (Server.log debug lines). sotr_mana.py <Server.log...>"""
import re, sys, collections
n = collections.Counter(); got = collections.Counter(); amt = collections.Counter()
for f in sys.argv[1:]:
    for l in open(f, errors='replace'):
        m = re.search(r'Shield of the Righteous 415091 mana: caster (\w+) cast 1270617 for (\d+) result \d+ mana (\d+) -> (\d+) \(max (\d+)', l)
        if m:
            c = m.group(1); n[c] += 1; amt[c] += int(m.group(2)); got[c] += int(m.group(4)) - int(m.group(3))
for c in sorted(n): print(f'{c}: 415091 casts {n[c]}, 1270617 requested {amt[c]} mana ({amt[c]/n[c]:.0f} per cast), gained {got[c]} (the pool cap trims a cast near full mana)')
print('total', sum(n.values()), 'casts, requested', sum(amt.values()), 'gained', sum(got.values()))
