"""The creatures a whole party strikes each second, for the logs and for our parties."""
import collections as C
from abil import mpc


def party_ref(r, end):
    n = C.defaultdict(set)
    for v in mpc.ref_player_damage(r, 0, end).values():
        for x in v: n[int(x[0])].add(x[5])
    return n


def party_our(P):
    n = C.defaultdict(set)
    for t, _, d in P.db.rows(list(P.members), 'damage', 'done', P.start, P.last, P.run):
        if d.get('target_entry'): n[int((t - P.start) / 1000)].add(d.get('target_guid'))
    return n


def alive(n, t):
    t = int(t); return len(set().union(*[n.get(x, set()) for x in (t - 1, t, t + 1)]))
