"""Item 1129: per paladin, Shield of the Righteous 415091 casts and the mana 1270617 returned (Server.log debug lines): sotr_mana.py <Server.log...>"""
import re, sys, collections
n = collections.Counter(); got = collections.Counter(); full = collections.Counter(); capped = collections.Counter()
for f in sys.argv[1:]:
    for l in open(f, errors='replace'):
        m = re.search(r'Shield of the Righteous 415091 mana: caster (\w+) cast 1270617 result \d+ mana (\d+) -> (\d+) \(max (\d+)', l)
        if m:
            c = m.group(1); g = int(m.group(3)) - int(m.group(2)); n[c] += 1; got[c] += g
            if g >= 140: full[c] += 1
            elif int(m.group(3)) >= int(m.group(4)): capped[c] += 1
for c in sorted(n): print(f'{c}: 415091 casts {n[c]}, mana gained {got[c]} ({got[c]/n[c]:.0f} per cast); {full[c]} casts gained the full 140, {capped[c]} were capped by the full pool')
print('total', sum(n.values()), 'casts, gained', sum(got.values()), f'({sum(got.values())/max(1,sum(n.values())):.0f} per cast)')
