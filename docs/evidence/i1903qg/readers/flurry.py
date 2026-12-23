"""flurry.py S.pkl: Subtlety on trash with five or more alive: auto attacks that hit, a minute; the share of them a Nimble Flurry follows within 0.12 s with two or more creatures about (Flawless Form up); the longest stretch and the count of
stretches without; Unseen Blade and Secret Technique (the two that give Flawless Form) a minute; what preceded each loss: seconds since the last of the two."""
import sys, statistics as st, bisect, collections as C; import lib
S = lib.load(sys.argv[1])
for g, ss in lib.groups(S).items():
    a = f = sec = u = s = 0; gap = []; since = []
    for x in ss:
        ok = {i for i in x.trash if len(x.alive[i]) >= 5}; sec += len(ok); d = sorted(h for h in x.s["d"] if h[1] == "Subtlety"); fl = sorted(h[0] for h in d if h[2] == 459497)
        ub = sorted({round(h[0], 2) for h in d if h[2] == 441144}); se = sorted({round(h[0], 1) for h in d if h[2] == 280720}); u += sum(int(t) in ok for t in ub); s += sum(int(t) in ok for t in se); give = sorted(ub + se); off = []
        for h in d:
            if h[2] == 0 and h[3] > 1000 and int(h[0]) in ok:
                a += 1; i = bisect.bisect_left(fl, h[0] - .01)
                if i < len(fl) and fl[i] <= h[0] + .12: f += 1
                else:
                    off.append(h[0]); j = bisect.bisect_right(give, h[0]) - 1; since.append(h[0] - give[j] if j >= 0 else 99)
        gap += [q - p for p, q in lib.spans(off, 1.5)]
    print(f"{g:8} auto hits {60 * a / sec:.0f}/min, followed by Flurry {100 * f / a:.0f}%, Unseen Blade {60 * u / sec:.1f}/min, Secret Technique {60 * s / sec:.1f}/min; without: {60 * len(gap) / sec:.2f} stretches a min, median {st.median(gap):.1f} s; since the last giver: under 8 s {100 * sum(v < 8 for v in since) / len(since):.0f}%, 8-12 {100 * sum(8 <= v < 12 for v in since) / len(since):.0f}%, 12-20 {100 * sum(12 <= v < 20 for v in since) / len(since):.0f}%, over {100 * sum(v >= 20 for v in since) / len(since):.0f}%")
