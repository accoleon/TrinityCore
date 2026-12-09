"""Per spec: our DPS on The Coiled Altar and on Ula'tek, the Warcraft Logs reference of each, and both ratios.
spec-compare.py <altar encounter json> <ulatek encounter json> [stage-three start s] (telemetry encounter --wcl --json).
Altar `attackable` divides the damage by the pull minus the 38 s Intermission, when no boss can be attacked here."""
import json, statistics as st, sys
a, u = (json.load(open(p)) for p in sys.argv[1:3])
inter = 38.0
def by_spec(d):
    out = {}
    for r in d["damage"]:
        if r["role"] != "healer":
            out.setdefault(r["spec"], []).append(r["dps"])
    return out
A, U = by_spec(a), by_spec(u)
ra, ru = a["reference"]["damage"], u["reference"]["damage"]
dur = a["encounter"]["duration_s"]
print(f"Altar {dur:.1f} s, Ula'tek {u['encounter']['duration_s']:.1f} s")
print("spec|our Altar dps|our Ula'tek dps|ours A/U|ref Altar|ref Ula'tek|ref A/U|vs_ref Altar|vs_ref Altar attackable|vs_ref Ula'tek")
for s in sorted(A, key=lambda s: -st.median(A[s])):
    oa = st.median(A[s]); ou = st.median(U.get(s, [0])) or None
    fa = ra.get(s, {}).get("rate"); fu = ru.get(s, {}).get("rate")
    f = lambda x: "-" if x is None else f"{x:.2f}"
    print(f"{s}|{oa:.0f}|{ou or 0:.0f}|{f(oa / ou if ou else None)}|{fa or 0:.0f}|{fu or 0:.0f}|{f(fa / fu if fa and fu else None)}|"
          f"{f(oa / fa if fa else None)}|{f(oa * dur / (dur - inter) / fa if fa else None)}|{f(ou / fu if ou and fu else None)}")
sa = sum(r["dps"] for r in a["damage"]); su = sum(r["dps"] for r in u["damage"])
print(f"raid dps: Altar {sa / 1e6:.3f} M (attackable {sa * dur / (dur - inter) / 1e6:.3f} M), Ula'tek {su / 1e6:.3f} M")
