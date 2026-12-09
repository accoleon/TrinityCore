"""Per-spec damage vs_ref of The Coiled Altar pulls (telemetry encounter --wcl --json files), median per spec:
spec-compare.py <label=file.json> ..."""
import json, statistics as st, sys, collections
cols = []
for arg in sys.argv[1:]:
    label, path = arg.split("=", 1)
    by = collections.defaultdict(list)
    for r in json.load(open(path))["damage"]:
        if r.get("role") == "dps" and r.get("vs_ref") is not None:
            by[r["spec"]].append(r["vs_ref"])
    cols.append((label, by))
specs = sorted({s for _, by in cols for s in by})
print("spec|" + "|".join(l for l, _ in cols))
for s in specs:
    print(s + "|" + "|".join(("%.2f" % st.median(by[s])) if by.get(s) else "-" for _, by in cols))
