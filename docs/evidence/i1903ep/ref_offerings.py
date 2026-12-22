"""The offerings of the stored +N runs before The Hoardmonger (Warcraft Logs, mplus-ref records): who uses which spawn, when, in or
out of combat, and where the others are.

usage: uv run --with click ref_offerings.py RUN_ID [...]     (no id: every stored den-of-nalorakk run)

Berries (1239001), Apples (1239300), Placing Offering (1239490) and Burn Incense (1271538) are read from the cast rows: the log has
no cast row for an open-lock spell's end (Apples) and no row at all for Fishing (1239040, 1239227), so a fishing member is one that
stands within 14 yd of a Salmon Pool with 3 s or more under 1.5 yd of movement and no position outside it (`fish?`).
A second is a fight for a member that dealt or took creature damage in the 3 s before the use or during it. Distances are 2D yards at
the use's start; `-` where no logged position is within 3 s."""
import glob, importlib.machinery, importlib.util, json, math, os, sys
ROOT = os.environ.get("WOW_ROOT", "/home/accoleon/wowmidnight")
L = importlib.machinery.SourceFileLoader("mpc", f"{ROOT}/tools/mplus-compare/mplus-compare")
mpc = importlib.util.module_from_spec(importlib.util.spec_from_loader("mpc", L)); sys.modules["mpc"] = mpc; L.exec_module(mpc)
C = mpc.WclCache(mpc.runtime_root() / "cache" / "warcraftlogs")
USES = {1239001: ("berries", 3.0), 1239300: ("apples", 3.0), 1239490: ("place", 2.0), 1271538: ("incense", 4.0)}
SPAWNS = {11000478: ("berries", 4297.0, -4982.3), 11000480: ("berries", 4166.2, -4972.0), 11000453: ("apples", 4309.0, -5178.6),
          11000479: ("apples", 4348.3, -5170.2), 11000469: ("apples", 4115.5, -5127.0), 11000492: ("apples", 4124.0, -5115.1),
          11000458: ("fish", 4219.1, -5087.8), 11000498: ("fish", 4248.1, -5169.5), 11000454: ("incense", 4330.2, -5025.9),
          11000612: ("incense", 4188.2, -5175.6)}


def game(p):   # Warcraft Logs x, y -> game x, y
    return p[2], -p[1]


def one(rid):
    r = mpc.resolve_ref(rid, C); pl = r.players()
    rec = r.record
    boss = next((x["fight_start_s"] for x in rec["pulls"] if x["boss"] == "The Hoardmonger"), None)
    casts = r.events("Casts", "Friendlies", check=False)
    placed = [r.fs(e["timestamp"]) for e in casts if e.get("abilityGameID") == 1239490 and e["type"] == "cast"]
    end = boss or (max(placed) + 15 if placed else 300.0)
    short = {a: p["spec"].split("-")[-1] for a, p in pl.items()}
    tank = r.by_role("tank")[0]
    owner = r.owner(); fights = {a: [] for a in pl}
    for e in r.events("DamageDone", "Friendlies", 0, end, check=False):
        a = e.get("sourceID"); a = owner.get(a, a)
        if a in fights and e.get("targetID") not in pl: fights[a].append(r.fs(e["timestamp"]))
    for e in r.events("DamageTaken", "Friendlies", 0, end, check=False):
        if e.get("targetID") in fights and e.get("sourceID") not in pl: fights[e["targetID"]].append(r.fs(e["timestamp"]))
    fighting = lambda a, t0, t1: any(t0 - 3 <= t <= t1 for t in fights[a])
    def at(a, t):
        p = r.near(f"{a}.0", t, 3.0)
        return game(p) if p else None
    print(f"\n### {rid} +{rec['mythic_level']} {r.label}, The Hoardmonger's pull " + (f"{boss:.1f} s" if boss else "not stored"))
    print("| t s | use | by | cast s | user fights | party fighting | user to tank yd | others to user yd | spawn |\n|---|---|---|---|---|---|---|---|---|")
    rows = []
    begins = [e for e in casts if e.get("abilityGameID") in USES and e["type"] == "begincast" and r.fs(e["timestamp"]) < end + 1]
    for e in begins:
        t, a, sid = r.fs(e["timestamp"]), e["sourceID"], e["abilityGameID"]
        kind, base = USES[sid]
        done = next((r.fs(x["timestamp"]) - t for x in casts if x["type"] == "cast" and x.get("abilityGameID") == sid and x["sourceID"] == a
                     and 0 < r.fs(x["timestamp"]) - t < base + 1), None)
        nxt = next((r.fs(x["timestamp"]) - t for x in casts if x["sourceID"] == a and r.fs(x["timestamp"]) > t + .05 and x["type"] in ("begincast", "cast")
                    and x.get("abilityGameID") not in mpc.NOT_A_CAST), None)
        cast = f"{done:.1f}" if done else ("not logged" if kind == "apples" else "broken")
        if kind == "apples" and nxt and nxt < 2.9: cast = f"next cast at +{nxt:.1f}"
        rows.append((t, kind, a, cast, base))
    for sid, (k, sx, sy) in SPAWNS.items():
        if k != "fish": continue
        for a in pl:
            P = [(p[0], *game(p)) for p in r.positions().get(f"{a}.0", []) if 0 <= p[0] <= end]
            i = 0
            while i < len(P):
                if math.dist(P[i][1:], (sx, sy)) > 14: i += 1; continue
                j = i
                while j + 1 < len(P) and math.dist(P[j + 1][1:], P[i][1:]) < 1.5 and P[j + 1][0] - P[j][0] < 12: j += 1
                if P[j][0] - P[i][0] >= 3: rows.append((P[i][0], "fish?", a, f"stands {P[j][0] - P[i][0]:.0f}", P[j][0] - P[i][0])); i = j + 1
                else: i += 1
    rows.sort()
    for t, kind, a, cast, dur in rows:
        me, tk = at(a, t + (0 if kind == "fish?" else 1)), at(tank, t)
        near = "-"
        if me:
            cands = [(math.dist(me, v[1:]), s) for s, v in SPAWNS.items() if v[0] == kind.rstrip("?")]
            if cands: near = f"{min(cands)[1]} ({min(cands)[0]:.0f})"
        dist = lambda q: f"{math.dist(me, q):.0f}" if me and q else "-"
        others = ", ".join(f"{short[b]} {dist(at(b, t))}" for b in pl if b not in (a, tank))
        print(f"| {t:.1f} | {kind} | {short[a]} | {cast} | {'yes' if fighting(a, t, t + dur) else 'no'} | "
              f"{sum(fighting(b, t, t + dur) for b in pl)}/{len(pl)} | {'tank' if a == tank else dist(tk)} | {others} | {near} |")
    if placed:
        pb = [r.fs(e["timestamp"]) for e in begins if e.get("abilityGameID") == 1239490]
        ap = [x[0] for x in rows if x[1] == "apples"]
        print(f"\nsix urns: first cast begun {min(pb):.1f}, last placed {max(placed):.1f} = {max(placed) - min(pb):.1f} s by {len({e['sourceID'] for e in begins if e.get('abilityGameID') == 1239490})} members"
              + (f"; boss pull {boss - max(placed):.1f} s after" if boss else ""))
        busy = sum(any(fighting(a, s, s + 1) for a in pl) for s in range(int(min(ap)) if ap else int(min(pb)), int(end)))
        a0 = int(min(ap)) if ap else int(min(pb))
        print(f"from the first Apples cast to the boss's pull: {end - a0:.0f} s, a member fighting in {busy} of them")


for rid in sys.argv[1:] or sorted(os.path.basename(p)[:-5] for p in glob.glob(f"{ROOT}/docs/reference/mplus/den-of-nalorakk/*.json")):
    try: one(rid)
    except mpc.Fail as x: print(f"\n### {rid}: {x}")
