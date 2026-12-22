"""levels.py's +24 party (../i1903fq) with every half second recorded: (part, seconds, creatures alive, damage dealt, state, route pulls fought).

States: walk (nobody alive, on the way), draw (nobody alive, the creatures brought), fight, held (nobody alive, waiting for the wind).
SWAPS1/SWAPS2 let a variant change the two simulations' text before it runs; ARGS changes its call."""
import os, pathlib, sys
HERE = pathlib.Path(__file__).resolve().parent; EV = HERE.parent; sys.path.insert(0, str(EV / 'i1903fq'))
import levels as L
REC = []; X, S = L.X, L.S


def rec(part, fight, dmg, coming, extra=None): REC.append((part, .5, len(fight), dmg, ('fight+draw' if coming else 'fight') if fight else ('way' if coming else 'wait'), extra))


def patch(M, name, src, pairs):
    src = L.swap(src, *pairs); exec(compile(src, name, 'exec'), M.__dict__)


def install(extra1=(), extra2=()):
    """The simulations again with the recorder, then the variant's own swaps."""
    X.rec = S.rec = rec
    import re
    s1 = (EV / 'i1903ex/overlap_sim.py').read_text(); s1 = s1[s1.index('def play('):s1.index("if __name__ == '__main__':")]
    patch(X, 'overlap_sim', s1, [('[list(c[:2]) + [0] for c in fighting]', '[list(c[:2]) + [0, 1] for c in fighting]'), ("[[c[0], HP[c[0]], m['draw']] for u in group", '[[c[0], HP[c[0]], 0] for u in group'),
          ('hit(fighting, rate(fighting, m) * .5)', "_d = rate(fighting, m) * boost(t, first and first + m['draw'], 1) * .5; rec('route pulls 1-12', fighting, _d, coming, None); hit(fighting, _d)"),
          ("else: idle += .5;", "else: rec('route pulls 1-12', [], 0, coming, None); idle += .5;"), ("log.append((round(t),", "LOG.append(('first', t, coming[0], '+'.join(map(str, sorted({u[0] for u in take}))), sum(len(IDS[u]) for u in take), len(fighting), d)); log.append((round(t),")] + list(extra1))
    s2 = (EV / 'i1903fl/second_sim.py').read_text(); s2 = s2[s2.index('def play('):s2.index("if __name__ == '__main__':")]
    patch(S, 'second_sim', s2, [("hit(fight, rate(len(fight), m) * .5); low", "_d = rate(len(fight), m) * boost(t, stand20, 0) * .5; rec(PART[pulls[0]], fight, _d, coming); hit(fight, _d); low"),
          ("for u in take: left.remove(u)", "for u in take: left.remove(u)\n                if stand20 is None and any(u['n'] == 20 for u in take): stand20 = t + walk + 7"), ("coming = None; since = 0.0;", "coming = None; since = 0.0; stand20 = None;"),
          ("else: idle += .5;", "else: rec(PART[pulls[0]], [], 0, coming, 'held' if left and not coming else None); idle += .5;"),
          ('log.append(f"{t:.0f}: "', "LOG.append((PART[pulls[0]], t, coming[0], '+'.join(map(str, sorted({u['n'] for u in take}))), sum(len(u['ids']) for u in take), len(fight), walk)); log.append(f\"{t:.0f}: \"")] + list(extra2))
    X.LOG = S.LOG = LOG; S.PART = {16: 'route pulls 16-21', 23: 'route pulls 23-27'}


OLDHIT = (X.hit, S.hit)
def strike(al, dmg):
    """The merged rule (BotGatherProjection.h StruckBefore, BotAI::PackFocusPick): 30% on a Spirit of Hunger, else on the most health; the simulations' own `hit` still strikes the least."""
    top = max(al, key=lambda c: (c[0] == 245855, c[1]))
    for c in al: c[1] -= dmg * .7 / len(al)
    top[1] -= dmg * .3
def strikes(merged=True): X.hit, S.hit = (strike, strike) if merged else OLDHIT


# The guide the simulations read leaves these out (packs_out): the route before is restored, so that every reader here starts from the 768 forces.
OUT = {16: [12195014], 18: [12195047, 12195049, 12195048], 20: [12195091, 12195092]}
def packs_out(out):
    for p, ids in OUT.items():
        have = [i for i in S.ROUTE[p] if i not in ids]; S.ROUTE[p] = have if out else ids + have if p == 16 else have + ids
packs_out(False)

LOG = []; install()
import json
WALKS = json.loads((EV / 'i1903fq/walks.json').read_text())
def party(i, level=24, **kw):
    REC.clear(); LOG.clear(); r = L.party(level, i, bosses=True, walks=WALKS, **kw); return r, list(REC), list(LOG)
def central(n=400, share=.1, level=24, **kw):
    """The draws round the median: their mean is the ledger's party, and its rows add up."""
    R = [(party(i, level, **kw)) for i in range(n)]; R.sort(key=lambda x: sum(x[0].values())); a = int(n * (.5 - share / 2)); return R, R[a:a + max(1, int(n * share))]
