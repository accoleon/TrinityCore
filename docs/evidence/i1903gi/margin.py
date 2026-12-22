"""margin.py PICKLE LEVEL...: fights of six creatures and more, everybody alive, nothing joining within 30 s: the least share of the healing and of the members' health with which the
projection still lets every member live, against whether a member died within 30 s."""
import collections, sys, beside as B, state as S

def seconds(parties, lvl, least=6):
    for n, q in parties.items():
        if q.p["level"] != lvl: continue
        ds = [s for s, *_ in q.p["deaths"]]
        for t in range(2, int(q.end), 5):
            F = q.fighting(t, False)
            if len(F) < least or any(a <= t < b for a, b, g in q.dead) or any(a <= t < b for a, b in q.walks): continue
            if any(t < c["a"] <= t + 30 and c["entry"] not in S.SUMMONS for c in q.cr.values()): continue
            yield n, q, t, F, any(t < s <= t + 30 for s in ds)
if __name__ == "__main__":
    parties = S.parties(sys.argv[1])
    for lvl in map(int, sys.argv[2:]):
        A = collections.defaultdict(lambda: [0, 0]); Z = collections.defaultdict(lambda: [0, 0])
        for n, q, t, F, d in seconds(parties, lvl):
            k = "never"
            for h in (.4, .55, .7, .85, 1.0):
                r = B.project(q, t, F, [], heal=h)
                if r[0] is not None and r[1] is None: k = f"heal x{h}"; break
            a = A[k]; a[0] += 1; a[1] += d; z = Z[min(len(F), 18) // 3 * 3]; z[0] += 1; z[1] += d
        print(f"+{lvl}", {k: f"{v[1]}/{v[0]}" for k, v in sorted(A.items())}, "by creatures", {k: f"{v[1]}/{v[0]}" for k, v in sorted(Z.items())})
