"""Which creatures the seconds with one or two creatures fighting belong to, and how much of their health they had when they became the last ones.

usage: low_alive.py DB RUN      mean seconds per +24 party"""
import collections, statistics, sys
import clock
one = collections.Counter(); two = collections.Counter(); share = collections.defaultdict(list); N = 0
long_ = []
for sfx, end, why, F, dps in clock.ours(sys.argv[1], int(sys.argv[2])):
    N += 1; F = {k: v for k, v in F.items() if v[2] >= clock.FLOOR and v[3] != clock.BOSS}
    prev = None
    for b in range(int(end)):
        al = [(k, v) for k, v in F.items() if int(v[0]) <= b <= int(v[1])]
        if len(al) == 1: one[al[0][1][3]] += 1
        if len(al) == 2: two[tuple(sorted(v[3] for _, v in al))] += 1
        key = tuple(sorted(k for k, _ in al)) if len(al) in (1, 2) else None
        if key and key != prev: long_.append([sfx, b, 0, [v[3] for _, v in al]])
        if key: long_[-1][2] += 1
        prev = key
print('one creature fighting, s per party:', {k: round(v / N) for k, v in one.most_common(8)})
print('two creatures fighting, s per party:', {str(k): round(v / N) for k, v in two.most_common(10)})
L = [x[2] for x in long_]
print('stretches of the same one or two creatures: per party %.1f, median %.0f s; seconds in stretches of 10 s or more: %.0f per party' % (len(L) / N, statistics.median(L), sum(x for x in L if x >= 10) / N))
