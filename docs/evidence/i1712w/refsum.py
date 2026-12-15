#!/usr/bin/env python3
"""One line per pull from `telemetry encounter N --ref` output files: kill time, raid damage ratio, and per listed ability its
ours/reference k/s ratio and hits. usage: refsum.py SPELL[,SPELL] FILE..."""
import sys, re
spells = sys.argv[1].split(',')
for f in sys.argv[2:]:
    t = open(f).read()
    i = t.find('Damage taken by ability against the reference'); tab = t[i:t.find('\ntotal ', i)] if i >= 0 else ''
    kill = re.search(r'^kill time ([0-9.]+) s', t, re.M)
    raid = re.search(r'^Raid damage done ([0-9.]+) k/s against the reference ([0-9.]+) k/s: ratio ([0-9.]+)', t, re.M)
    parts = []
    for sp in spells:
        m = re.search(r'^%s\s.*$' % sp, tab, re.M)
        if not m: parts.append('%s -' % sp); continue
        cols = re.split(r'\s{2,}', m.group(0).strip())
        # spell ref_spell ability source match k/s ref_k/s ratio flag hits ref_hits players ref_players
        nums = [c for c in cols if re.fullmatch(r'[0-9.]+\+?', c)]
        parts.append('%s %s: k/s %s ref %s ratio %s hits %s ref %s' % (sp, cols[2] if len(cols) > 2 else '', nums[2] if len(nums) > 2 else '?',
            nums[3] if len(nums) > 3 else '?', nums[4] if len(nums) > 4 else '?', nums[-4] if len(nums) > 6 else '?', nums[-3] if len(nums) > 6 else '?'))
    print('%-22s kill %s s  raid %s k/s (%s)  |  %s' % (f.split('/')[-1], kill.group(1) if kill else '?', raid.group(1) if raid else '?', raid.group(3) if raid else '?', '  |  '.join(parts)))
