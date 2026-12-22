"""after_bellow.py ours DB RUN | ref CODE...: the healer's casts in 1 s steps from -5 to +5 s round each bellow from the 2nd on, health potions and
Healthstones by member against the last bellow, healing a member receives in the 3 s after the hit."""
import collections, json, math, sqlite3, statistics as st, sys
B = (1234681, 1235125); steps = collections.defaultdict(collections.Counter); pots = []; got = collections.defaultdict(list); nb = 0; by = collections.Counter(); mb = 0
def fold(name, bells, casts, potions, heals, end):
    """casts [(t, spell)], potions [(t, who, spell)], heals [(t, member, amount)], bells [t]"""
    global nb, mb
    for i, b in enumerate(bells, 1):
        if i < 2 or b + 5 > end: continue
        nb += 1
        for t, s in casts:
            if -5 <= t - b < 5: steps[s][math.floor(t - b)] += 1
        mem = {h[1] for h in heals}; mb += len(mem)
        for t, k, a, w in heals:
            if 0 <= t - b < 3: by[w] += a / 1e3
        for m in mem: got[i].append(sum(a for t, k, a, w in heals if k == m and 0 <= t - b < 3) / 1e3)
    for t, w, s in potions:
        k = [(i, t - b) for i, b in enumerate(bells, 1) if b <= t + 1.5]
        pots.append(f"{name}:{w} {'bellow %d%+.1f' % k[-1] if k else 'before'}")
if sys.argv[1] == "ours":
    c = sqlite3.connect(f"file:{sys.argv[2]}?mode=ro", uri=True); run = int(sys.argv[3]); nm = dict(c.execute("select guid,name from bot")); seen = set()
    N = {1064: "Chain Heal", 61295: "Riptide", 77472: "Healing Wave", 73685: "Unleash Life", 5394: "Healing Stream", 157153: "Healing Stream", 1267068: "Stormstream", 108280: "Healing Tide", 98008: "Spirit Link", 378081: "Nature's Swiftness", 188196: "Lightning Bolt", 188443: "Chain Lightning", 51505: "Lava Burst", 188389: "Flame Shock", 470411: "Flame Shock", 73920: "Healing Rain", 114052: "Ascendance", 197995: "Wellspring", 8004: "Healing Surge", 444995: "Surging Totem"}
    for e, o, z in c.execute("select id,opened_ms,ended_ms from encounter where run_id=? and encounter_id=3207 order by opened_ms", (run,)).fetchall():
        g = [x for x, in c.execute("select guid from encounter_player where encounter=?", (e,))]; k = nm[g[0]][-2:]
        if k in seen: continue
        seen.add(k); q = ",".join(map(str, g)); b = []
        for t, in c.execute(f"select t from event where run_id=? and guid in({q}) and t between ? and ? and type='taken' and (payload like '%\"spell\":1235125,%' or payload like '%\"spell\":1234681,%') order by t", (run, o, z)):
            if not b or t / 1e3 - b[-1] > 15: b.append(t / 1e3)
        h = next(x for x in g if nm[x].startswith("Kuko")); end = min([t for t, in c.execute(f"select t from event where run_id=? and guid in({q}) and type='died' and t between ? and ?", (run, o, z))] or [z]) / 1e3
        cs = [(t / 1e3, N.get(s, s)) for t, p in c.execute("select t,payload from event where run_id=? and guid=? and type in('cast_verified','cast_unverified') and t between ? and ?", (run, h, o, z)) for s in [json.loads(p)["spell"]]]
        po = [(t / 1e3, nm[x][:4], "") for t, x, p in c.execute(f"select t,guid,payload from event where run_id=? and guid in({q}) and type='used' and t between ? and ? and (payload like '%271884%' or payload like '%ealth%')", (run, o, z))]
        hl = [(t / 1e3, p["target"], p["effective"] + p["absorbed"], (("healer " if x == h else "tank " if nm[x].startswith("Viad") else "dealer ") + str(p.get("spell_name") or N.get(p["spell"], p["spell"])))) for t, x, p in ((t, x, json.loads(p)) for t, x, p in c.execute(f"select t,guid,payload from event where run_id=? and guid in({q}) and feature='heal' and type='done' and t between ? and ?", (run, o, z))) if p["target"] in {nm[y] for y in g if not nm[y].startswith("Viad")}]
        fold(k[-1], b, cs, po, hl, end)
else:
    sys.path.insert(0, "/home/accoleon/.claude-personal/jobs/807c6d2c/tmp/sp"); from lib import *
    for x in sys.argv[2:]:
        r = ref(x); act, ab = r.master(); pl = r.players(); rec = json.loads((ROOT / f"docs/reference/mplus/den-of-nalorakk/{x}.json").read_text()); p = next(p for p in rec["pulls"] if p["wow_encounter_id"] == 3207); lo, hi = p["fight_start_s"], p["fight_end_s"]
        ev = lambda k, w: r.events(k, w, lo - 5, hi, check=False); b = []
        for e in ev("DamageTaken", "Friendlies"):
            t = r.fs(e["timestamp"])
            if e.get("abilityGameID") in B and not e.get("tick") and (not b or t - b[-1] > 15): b.append(t)
        ca = [e for e in ev("Casts", "Friendlies") if e.get("type") == "cast" and e.get("sourceID") in pl]; hl = [e for e in ev("Healing", "Friendlies") if e.get("targetID") in pl and e["type"] == "heal"]
        h = [a for a, v in pl.items() if v["role"] == "healer"]; nmz = lambda e: ab.get(e["abilityGameID"], "?")
        fold(f"+{RUNS[x]}", b, [(r.fs(e["timestamp"]), nmz(e)) for e in ca if e["sourceID"] in h], [(r.fs(e["timestamp"]), pl[e["sourceID"]]["spec"].split("-")[-1][:6], nmz(e)) for e in ca if ("ealth" in nmz(e) and ("otion" in nmz(e) or "stone" in nmz(e)))], [(r.fs(e["timestamp"]), e["targetID"], e.get("amount", 0) + e.get("absorbed", 0), ("healer " if e.get("sourceID") in h else "tank " if pl.get(e.get("sourceID"), {}).get("role") == "tank" else "dealer ") + nmz(e)) for e in hl if pl[e["targetID"]]["role"] != "tank"], hi)
print("bellows from the 2nd on:", nb); print("step        " + " ".join(f"{s:+3d}" for s in range(-5, 5)))
for s, v in sorted(steps.items(), key=lambda q: -sum(q[1].values()))[:16]: print(f"{str(s)[:20]:20s}", " ".join(f"{v[k]:3d}" for k in range(-5, 5)), f"  a bellow {sum(v.values()) / max(1, nb):.2f}, from -1 to +2 {sum(v[k] for k in (-1, 0, 1)) / max(1, nb):.2f}")
print("healing a member receives in 3 s:", {k: round(st.median(v)) for k, v in got.items() if v}); print("in the 3 s after a bellow, k a member (no tank):", round(sum(by.values()) / max(1, mb)), {k: round(v / max(1, mb)) for k, v in by.most_common(16)}); print("health potions:", len(pots), pots)
