"""saturation.py: healing from other members over 20 s windows in which nobody was dead and the healer lived, against the need of the same window: the loss
less the members' own healing (what the model asks of the capacity). If the healing follows the need, the fight did not show a limit. The fall is the health the party
lost over the window. Then the same for windows by mean missing health."""
import collections, pickle, statistics as st
import ours_need as O
F = [f for k in O.SETS for f in pickle.load(open(f"/tmp/fi/g_{k}.pkl", "rb"))]
tk, hl, role, al = O.reference()
G = [dict(taken=tk, heals=hl, role=role, deaths=[], o={"fight_s": 199}, key=("ref",))] + F
for w in (10, 20, 40):
    A = collections.defaultdict(list); D = collections.defaultdict(list)
    for f in G:
        n = int(f["o"]["fight_s"]) + 1; S = O.series(f["taken"], f["heals"], f["role"], n); end = int(min([d[1] for d in f["deaths"]] or [n])); who = "ref" if f["key"][0] == "ref" else "ours"
        for i in range(0, end - w, w if who == "ours" else 5):
            x = S[i:i + w]; need = sum(y["tank"] + y["others"] - y["self tank"] - y["self others"] for y in x) / w; ext = sum(y["ext tank"] + y["ext others"] for y in x) / w; raw = sum(y["raw"] for y in x) / w; df = st.mean(y["deficit"] for y in x)
            A[who, min(int(max(need, 0) // 1e5), 6)].append((need, ext, raw, df)); D[who, min(int(df // 4e5), 6)].append((need, ext, raw, df))
    print(f"windows of {w} s, by need (100k steps): windows; need, healing from others mean / 90th percentile, healer with overhealing, missing health M")
    for T, tag in ((A, "need"), (D, "missing health, 0.4M steps")):
        print(" by", tag)
        for k, v in sorted(T.items()):
            e = sorted(z[1] for z in v); print("  ", *k, len(v), f"{st.mean(z[0] for z in v) / 1e3:5.0f} {st.mean(e) / 1e3:5.0f} / {e[int(.9 * (len(e) - 1))] / 1e3:4.0f}  {st.mean(z[2] for z in v) / 1e3:5.0f}  {st.mean(z[3] for z in v) / 1e6:.2f}")
