#!/usr/bin/env python3
"""Item 1266: where the Echo of Nalorakk behind each Spectral Slash 1255577 line came from (scripts.nalorakk lines).

    slash-origin.py Server.log

before_any_fury_*: the Echo a mark dropped, not yet charged (own_bearer: it slashes the player whose mark dropped it);
after_intercept_*: an Echo that stopped on the first player in its charge path (Echoing Fury 1243408) and stayed there;
after_fury_reached_zuljarra_or_stopped: an Echo that charged and was not intercepted."""
import re, sys, collections
# Run 2: also per instance (the i<N> field of the script lines).
owner, charged, intercepted, stats = {}, set(), {}, collections.Counter()
per = collections.defaultdict(collections.Counter)
for l in open(sys.argv[1], errors='replace'):
    if m := re.search(r'mark expires on (\S+) at .*Echo of Nalorakk (Creature\S+)', l):
        owner[m[2]] = m[1]
    elif m := re.search(r'Echo of Nalorakk (Creature\S+) charges', l):
        charged.add(m[1])
    elif m := re.search(r'Echo of Nalorakk (Creature\S+): Echoing Fury \d+ on (\S+)', l):
        intercepted[m[1]] = m[2]
    elif m := re.search(r'Echo of Nalorakk (Creature\S+): Spectral Slash \d+ on (\S+)', l):
        e, t = m[1], m[2]
        if e not in charged:
            k = 'before_any_fury_own_bearer' if owner.get(e) == t else 'before_any_fury_other'
        elif e in intercepted:
            k = 'after_intercept_on_' + ('interceptor' if intercepted[e] == t else 'other')
        else:
            k = 'after_fury_reached_zuljarra_or_stopped'
        stats[k] += 1
        if i := re.search(r'\] i(\d+) ', l):
            per[i[1]][k] += 1
for k, v in stats.most_common():
    print(f'{k} {v}')
print('total', sum(stats.values()))
for i, c in sorted(per.items(), key=lambda kv: int(kv[0])):
    print(f'i{i}', sum(c.values()), dict(c.most_common()))
