"""The check: damage a second outside the bursts at the same places, one number a key. A key's rate at each place (and at each place and count of
creatures struck) is weighted by the seconds the earlier keys spend there, over the places both sides have; median of the keys. cmp.py DB_BEFORE DB_AFTER"""
from out import *
import statistics as st
def table(S, spec, key):
    r = []
    for s in S:
        N, D = C.Counter(), C.Counter(); n, d = dps(s, spec, seconds(s, spec))
        for k, v in n.items(): N[key(k)] += v
        for k, v in d.items(): D[key(k)] += v
        r.append((s.name, N, D))
    return r
def main():
    B, A = ours(sys.argv[1]), ours(sys.argv[2])
    print('keys before', len(B), 'after', len(A))
    for spec in BIG:
        for lab, key in (('place', lambda k: k[0]), ('place and creatures', lambda k: k), ('creatures', lambda k: k[1])):
            tb, ta = table(B, spec, key), table(A, spec, key); w = C.Counter()
            for _, N, _d in tb: w.update(N)
            def one(N, D):
                ks = [k for k in w if N[k] >= 5]; return sum(w[k] * D[k] / N[k] for k in ks) / sum(w[k] for k in ks) / 1e3
            b, a = [one(N, D) for _, N, D in tb], [one(N, D) for _, N, D in ta]
            print(f'{spec:18} {lab:20} k/s median before {st.median(b):5.0f} after {st.median(a):5.0f}  {100 * (st.median(a) / st.median(b) - 1):+5.1f} %   keys before', *(f'{x:.0f}' for x in sorted(b)), '| after', *(f'{x:.0f}' for x in sorted(a)))
if __name__ == '__main__': main()
