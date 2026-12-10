"""Per spec vs_ref (mean over its bots) and the raid dps lost, (ref_dps - bot dps) x count, from encounter reports.
usage: python3 -I spec_table.py <pull-encounter.txt> [...]"""
import sys, collections
for path in sys.argv[1:]:
    rows = []
    for line in open(path):
        if line.strip() == 'Healing done':
            break
        p = line.split()
        if len(p) >= 13 and p[3].replace('.', '').isdigit() and p[4] == 'bot':
            rows.append((p[1], p[2], int(p[6]), int(p[11]), float(p[12])))  # spec role dps ref_dps vs_ref
    by = collections.defaultdict(list)
    for spec, role, dps, ref, vs in rows:
        by[(spec, role)].append((dps, ref, vs))
    print(path)
    out = []
    for (spec, role), v in by.items():
        n = len(v)
        out.append((sum(x[2] for x in v) / n, spec, role, n, sum(x[0] for x in v) / n, v[0][1], sum(x[1] - x[0] for x in v)))
    out.sort()
    print(f"{'spec':24}{'role':8}{'n':>3}{'mean dps':>10}{'ref dps':>9}{'vs_ref':>8}{'dps lost':>10}")
    for vs, spec, role, n, dps, ref, lost in out:
        print(f"{spec:24}{role:8}{n:>3}{dps:>10.0f}{ref:>9}{vs:>8.2f}{lost:>10.0f}")
    print('top 3 lost (damage dealers):', [(s, round(l)) for _, s, r, _, _, _, l in sorted(out, key=lambda o: -o[6]) if r == 'dps'][:3])
    print()
