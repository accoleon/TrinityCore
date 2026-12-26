#!/usr/bin/env python3
"""parties.py PARTIES.stage N > set.stage: each party of the file N times, a letter pair behind every name of it, the `cooldown` lines too."""
import re, sys
text = open(sys.argv[1]).read()
blocks = re.split(r'(?m)^(?=# stage-library from-report)', text)
head, parties = blocks[0], blocks[1:]
out, n = [head], 0
for _ in range(int(sys.argv[2])):
    for party in parties:
        suffix = 'a' + chr(ord('a') + n)
        for name in re.findall(r'^bot (\S+)', party, re.M):
            assert len(name + suffix) <= 12, name
            party = re.sub(r'\b' + name + r'\b', name + suffix, party)
        out.append(party.rstrip() + '\n\n')
        n += 1
sys.stdout.write(''.join(out))
