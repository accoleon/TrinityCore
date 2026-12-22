"""How many offerings a logged run had gathered when each urn was filled: usage uv run --with click ref_urns.py
Known gathers: Gather Berries completed, Gather Apples begun 3 s earlier and not begun again by the same member within 6 s (a broken
cast). Fishing is not logged, so at most two more (`+2`) can be there."""
import io, contextlib, sys, glob, os
sys.argv = sys.argv[:1] + ["none"]
with contextlib.redirect_stdout(io.StringIO()):
    exec(open(os.path.join(os.path.dirname(os.path.abspath(__file__)), "ref_offerings.py")).read())
print("| run | key | urns filled at s | gathers known at each | gathers known in all |\n|---|---|---|---|---|")
for p in sorted(glob.glob(f"{ROOT}/docs/reference/mplus/den-of-nalorakk/*.json"), key=lambda p: json.load(open(p))["mythic_level"]):
    rid = os.path.basename(p)[:-5]
    try: r = mpc.resolve_ref(rid, C)
    except mpc.Fail: continue
    ev = [(r.fs(e["timestamp"]), e["type"], e.get("abilityGameID"), e["sourceID"]) for e in r.events("Casts", "Friendlies", check=False)]
    place = [t for t, y, s, _ in ev if s == 1239490 and y == "cast"]
    got = [t for t, y, s, _ in ev if s == 1239001 and y == "cast"]
    ap = [(t, a) for t, y, s, a in ev if s == 1239300 and y == "begincast"]
    got += [t + 3 for i, (t, a) in enumerate(ap) if not any(b == a and 0 < u - t < 3 for u, b in ap)]
    print(f"| {rid} | +{r.record['mythic_level']} | {' '.join(f'{t:.0f}' for t in place)} | {' '.join(str(sum(g <= t + .3 for g in got)) for t in place)} | {len(got)} |")
