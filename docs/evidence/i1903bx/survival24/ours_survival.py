#!/usr/bin/env python3
"""Survival terms of our +24 parties in the first gather's stand window, from bot telemetry.

Usage: ours_survival.py DB RUN:SUFFIXES [RUN:SUFFIXES ...] [--before S] [--after S] [--chain N] [--json OUT]

Window per party: the tank's `Group.pull.chain` row result=stand of chain N (default 12) minus --before (3) to plus
--after (29) s - the reference's 28-60 s around its stand at 31 s. Rates are per second of the window the tank is alive
(cut at its first death), pooled over the parties (sum / sum of seconds), with the per-party median beside it.

Terms (all in the reference's units: after armor and damage-taken modifiers = Warcraft Logs amount + absorbed):
landed = `original`; avoided = dodge/parry/miss swings valued at the mean landed `original` of the same creature and
spell; absorbed per absorbing spell from `absorbs`; staggered = `staggered`; taken = `health_removed`; Stagger ticks
(124255) = deferred damage taken; armor share = clean / (original + clean) on landed non-crit melee.
"""
import json, sqlite3, statistics, sys
from collections import Counter, defaultdict

args = sys.argv[1:]
def opt(name, default):
    if name in args:
        i = args.index(name)
        v = args[i + 1]
        del args[i:i + 2]
        return v
    return default
BEFORE = float(opt("--before", 3))
AFTER = float(opt("--after", 29))
CHAIN = int(opt("--chain", 12))
OUT = opt("--json", None)
db = args[0]
specs = [(int(a.split(":")[0]), a.split(":")[1]) for a in args[1:]]
con = sqlite3.connect(f"file:{db}?mode=ro", uri=True)
NAMES = {"Viadok": "Brewmaster", "Kukokarn": "Restoration", "Tuflashor": "Feral", "Tretrarreis": "Arms", "Saedragliax": "Outlaw"}
SN = {int(k): v for k, v in json.load(open("/home/accoleon/wowmidnight-runtime/cache/telemetry/spell-names.json")).items()}
try:
    import wcl
    SN.update({k: v for k, v in wcl.master()[1].items() if k not in SN})
except Exception:
    pass
SN[0] = "Melee"
AVOID = ("dodge", "parry", "miss")


def sname(s):
    return SN.get(int(s), f"spell {s}")


pool = defaultdict(Counter)   # term -> Counter
parties = []
for run, sufs in specs:
    for suf in (sufs.split(",") if "," in sufs else sufs):
        bots = {}
        for g, n in con.execute("select guid,name from bot"):
            for base, spec in NAMES.items():
                if n == base[:12 - len(suf)] + suf:
                    bots[g] = spec
        if len(bots) != 5:
            print(f"skip {run}:{suf} {bots}", file=sys.stderr)
            continue
        tank = next(g for g, s in bots.items() if s == "Brewmaster")
        st = None
        inst = None
        for t, p in con.execute("select t,payload from event where run_id=? and guid=? and feature='pull' and type='chain' order by t",
                                (run, tank)):
            d = json.loads(p)
            if d.get("chain") == CHAIN and d.get("result") == "stand" and st is None:
                st, inst = t, d.get("instance_id")
            if d.get("chain") == CHAIN and inst is None:
                inst = d.get("instance_id")
        if st is None:
            continue
        w0, w1 = st - BEFORE * 1000, st + AFTER * 1000
        death = con.execute("select min(t) from event where run_id=? and guid=? and feature='death' and type='died' and t>=?",
                            (run, tank, w0)).fetchone()[0]
        end = min(w1, death) if death else w1
        alive = (end - w0) / 1000
        P = {"run": run, "suffix": suf, "alive_s": alive, "tank_died_s_after_stand": (death - st) / 1000 if death and death <= w1 else None}
        q = lambda sql, *a: con.execute(sql, a)
        ph = ",".join(map(str, bots))
        # ---- 1. tank damage taken ----
        rows = []
        for t, p in q("select t,payload from event where run_id=? and guid=? and feature='damage' and type='taken' and t between ? and ?",
                      run, tank, w0, end):
            rows.append((t, json.loads(p)))
        landed = defaultdict(list)
        for t, d in rows:
            if d["outcome"] not in AVOID and d.get("source_entry"):
                landed[(d["source"], d["spell"])].append(d["original"])
        allmelee = [v for (s, sp), l in landed.items() if sp == 0 for v in l]
        tot = Counter()
        src = defaultdict(Counter)
        absb = Counter()
        sw = defaultdict(Counter)
        armor = []
        for t, d in rows:
            sname_ = "Stagger (self)" if not d.get("source_entry") and d["spell"] == 124255 else d["source"]
            k = (sname_, sname(d["spell"]))
            r = src[k]
            if d["outcome"] in AVOID:
                l = landed.get((d["source"], d["spell"])) or allmelee
                est = sum(l) / len(l) if l else 0
                r["avoided"] += est; r["incoming"] += est; r["avoid_n"] += 1
                tot["avoided"] += est; tot["incoming"] += est; tot[d["outcome"] + "_n"] += 1
                if d["spell"] == 0:
                    sw[d["source"]]["n"] += 1; sw[d["source"]]["avoided"] += 1
                continue
            if d["spell"] == 124255 and not d.get("source_entry"):
                r["taken"] += d["health_removed"]; r["n"] += 1
                tot["stagger_tick"] += d["health_removed"]; tot["taken"] += d["health_removed"]
                continue
            r["incoming"] += d["original"]; r["n"] += 1
            r["absorbed"] += d["absorbed"]; r["taken"] += d["health_removed"]
            r["staggered"] += d.get("staggered", 0)
            r["after_absorb_mult"] += (d["original"] - d["absorbed"]) - d["damage"]
            tot["incoming"] += d["original"]; tot["absorbed"] += d["absorbed"]; tot["taken"] += d["health_removed"]
            tot["hits"] += 1
            tot["damage_mult_cut"] += max(0, (d["original"] - d["absorbed"] - d.get("blocked", 0)) - d["damage"])
            for part in (d.get("absorbs") or "").split(","):
                if ":" in part:
                    s, a = part.split(":")
                    absb[sname(s)] += int(a)
            if d["spell"] == 0:
                sw[d["source"]]["n"] += 1; sw[d["source"]]["landed"] += 1; sw[d["source"]]["after"] += d["original"]
                sw[d["source"]]["pre_armor"] += d["original"] + d.get("clean", 0)
                if d["outcome"] == "normal" and d.get("clean") is not None:
                    armor.append(d["clean"] / max(1, d["original"] + d["clean"]))
                    P.setdefault("vers_dr", []).append(d.get("vers_dr", 0))
                    P.setdefault("armor_val", []).append(d.get("armor", 0))
                    P.setdefault("dodge_pct", []).append(d.get("dodge_pct", 0))
            if d["outcome"] == "crit":
                r["crit"] += 1
        P["tank_taken"] = {k: v / alive for k, v in tot.items() if not k.endswith("_n") and k != "hits"}
        P["counts"] = {k: v for k, v in tot.items() if k.endswith("_n") or k == "hits"}
        P["absorb_by"] = {k: v / alive for k, v in absb.items()}
        P["rows"] = {f"{s}|{a}": dict(r) for (s, a), r in src.items()}
        P["melee"] = {s: dict(c) for s, c in sw.items()}
        P["armor_share"] = statistics.mean(armor) if armor else None
        for k in ("vers_dr", "armor_val", "dodge_pct"):
            if k in P:
                P[k] = statistics.median(P[k])
        # health trace
        mins = defaultdict(lambda: 101.0)
        for t, d in rows:
            if d.get("max_hp"):
                b = int((t - w0) // 5000)
                mins[b] = min(mins[b], 100.0 * d["hp"] / d["max_hp"])
        P["tank_min_hp_5s"] = [round(mins[i]) if i in mins else None for i in range(int((BEFORE + AFTER) // 5) + 1)]
        P["max_hp"] = max((d.get("max_hp", 0) for t, d in rows), default=0)
        # stagger purified
        pur = q("select sum(json_extract(payload,'$.amount')), count(*) from event where run_id=? and guid=? and feature='damage' and type='stagger_cleared' and t between ? and ? and json_extract(payload,'$.spell')=119582",
                run, tank, w0, end).fetchone()
        P["purified"] = (pur[0] or 0) / alive
        P["purify_n"] = pur[1]
        # ---- 2. healing received ----
        hr = Counter()
        for g, p in q(f"select guid,payload from event where run_id=? and guid in ({ph}) and feature='heal' and type='done' and t between ? and ?",
                      run, w0, end):
            d = json.loads(p)
            hr_t = d.get("target")
            if hr_t and hr_t.startswith("Viadok"):
                caster = bots[g] + (f"'s {d['source']}" if d.get("source") else "")
                hr[(sname(d["spell"]), caster)] += d.get("effective", 0)
        P["heal"] = {f"{s} ({c})": v / alive for (s, c), v in hr.items()}
        P["heal_total"] = sum(hr.values()) / alive
        # ---- 3. auras ----
        up = Counter()
        state = {}
        for g, t, p in q(f"select guid,t,payload from event where run_id=? and guid in ({ph}) and feature='metrics' and type='aura' and t between ? and ? order by t",
                         run, w0 - 120000, end):
            d = json.loads(p)
            if not d.get("tracked"):
                continue
            k = (bots[g], d["spell"])
            if d["what"] == "apply":
                state.setdefault(k, t)
            elif d["what"] == "remove":
                s = state.pop(k, None)
                if s is not None:
                    a, b = max(s, w0), min(t, end)
                    if b > a:
                        up[k] += b - a
        for k, s in state.items():
            a, b = max(s, w0), end
            if b > a:
                up[k] += b - a
        P["uptime"] = {f"{s}|{sname(sp)}": v / (alive * 10) for (s, sp), v in up.items()}
        # casts (verified + cooldown) per bot
        cc = Counter()
        for g, ty, p in q(f"select guid,type,payload from event where run_id=? and guid in ({ph}) and feature='rotation' and type in ('cast_verified','cast_unverified') and t between ? and ?",
                          run, w0, end):
            d = json.loads(p)
            if ty == "cast_unverified" and d.get("why") in ("cancelled_by_core", "dropped_unchecked_bot_stopped", "dropped_unchecked_queue_full", "failed_cast_end", "target_gone"):
                continue
            cc[(bots[g], sname(d["spell"]))] += 1
        for g, p in q(f"select guid,payload from event where run_id=? and guid in ({ph}) and feature='cooldown' and type='cast' and t between ? and ?",
                      run, w0, end):
            d = json.loads(p)
            cc[(bots[g], sname(d["spell"]) + " [cooldown]")] += 1
        for g, p in q(f"select guid,payload from event where run_id=? and guid in ({ph}) and feature='consumable' and type='used' and t between ? and ?",
                      run, w0, end):
            d = json.loads(p)
            cc[(bots[g], d.get("name", "?") + " [consumable]")] += 1
        P["casts"] = {f"{s}|{a}": n for (s, a), n in cc.items()}
        # ---- 4. pack ----
        first, dead = {}, {}
        dmg = 0
        for t, p in q(f"select t,payload from event where run_id=? and guid in ({ph}) and feature='damage' and type='done' and t between ? and ?",
                      run, st - 60000, w1 + 120000):
            d = json.loads(p)
            if not d.get("target_entry"):
                continue
            k = (d["target"], d["target_guid"])
            first.setdefault(k, t)
            if d.get("killed"):
                dead[k] = t
            if w0 <= t <= end:
                dmg += d["amount"]
        inwin = [k for k in first if first[k] <= end and dead.get(k, 10 ** 15) >= w0]
        P["pack_units"] = len(inwin)
        P["alive_per_s"] = [sum(1 for k in inwin if first[k] <= w0 + i * 1000 < dead.get(k, 10 ** 15)) for i in range(int(alive) + 1)]
        P["deaths_in_window"] = sum(1 for k in inwin if w0 <= dead.get(k, 0) <= end)
        P["party_dps"] = dmg / alive
        P["unit_ttd"] = {f"{k[0]} {k[1][-4:]}": ((first[k] - st) / 1000, ((dead[k] - st) / 1000) if k in dead else None) for k in inwin}
        # ---- 5. enemy casts and interrupts ----
        ec = Counter()
        for ty, p in q("select type,payload from event where run_id=? and feature='timeline' and type in ('enemy_cast_begin','enemy_cast') and t between ? and ?",
                       run, w0, end):
            d = json.loads(p)
            if d.get("instance_id") != inst:
                continue
            ec[(d["caster_entry"], sname(d["spell"]), ty)] += 1
        P["enemy_casts"] = {f"{e}|{s}|{t}": n for (e, s, t), n in ec.items()}
        io = Counter()
        for g, p in q(f"select guid,payload from event where run_id=? and guid in ({ph}) and feature='rotation' and type='interrupt_outcome' and t between ? and ?",
                      run, w0, end):
            d = json.loads(p)
            io[(sname(d["spell"]), d["result"])] += 1
        P["interrupts"] = {f"{s}|{r}": n for (s, r), n in io.items()}
        # ---- 7. party damage taken, deaths, healer ----
        pt = defaultdict(Counter)
        for g, p in q(f"select guid,payload from event where run_id=? and guid in ({ph}) and guid<>? and feature='damage' and type='taken' and t between ? and ?",
                      run, tank, w0, end):
            d = json.loads(p)
            pt[bots[g]][f"{sname(d['spell'])} ({d['source']})"] += d.get("original", 0)
        P["party_taken"] = {s: sum(c.values()) / alive for s, c in pt.items()}
        P["party_taken_top"] = {s: {a: v / alive for a, v in c.most_common(4)} for s, c in pt.items()}
        P["deaths"] = [(bots[g], round((t - st) / 1000, 1)) for g, t in q(
            f"select guid,t from event where run_id=? and guid in ({ph}) and feature='death' and type='died' and t between ? and ?",
            run, w0, w1)]
        healer = next(g for g, s in bots.items() if s == "Restoration")
        P["healer_hps"] = (q("select sum(json_extract(payload,'$.effective')) from event where run_id=? and guid=? and feature='heal' and type='done' and t between ? and ?",
                             run, healer, w0, end).fetchone()[0] or 0) / alive
        mana = [json.loads(p).get("power_before") for (p,) in q(
            "select payload from event where run_id=? and guid=? and feature='rotation' and type='cast_verified' and t between ? and ? order by t", run, healer, w0, end)]
        P["healer_mana_first_last"] = (mana[0], mana[-1]) if mana else None
        parties.append(P)

# ---- print ----
def pooled(key):
    agg = Counter()
    secs = sum(p["alive_s"] for p in parties)
    for p in parties:
        for k, v in p[key].items():
            agg[k] += v * p["alive_s"]
    return {k: v / secs for k, v in agg.items()}


def med(f):
    vals = [f(p) for p in parties]
    vals = [v for v in vals if v is not None]
    return statistics.median(vals) if vals else None


print(f"# ours: {len(parties)} parties; window stand-{BEFORE:.0f}..stand+{AFTER:.0f} s, cut at the tank's death")
print("party | alive s | tank dies after stand | min hp per 5 s | incoming k/s | avoided | absorbed | taken | stagger tick | heal in | party dps | units | deaths in window")
for p in parties:
    tt = p["tank_taken"]
    print(f"{p['run']}:{p['suffix']} | {p['alive_s']:.1f} | {p['tank_died_s_after_stand']} | {p['tank_min_hp_5s']} | "
          f"{tt.get('incoming', 0) / 1e3:.0f} | {tt.get('avoided', 0) / 1e3:.0f} | {tt.get('absorbed', 0) / 1e3:.0f} | "
          f"{tt.get('taken', 0) / 1e3:.0f} | {tt.get('stagger_tick', 0) / 1e3:.0f} | {p['heal_total'] / 1e3:.0f} | "
          f"{p['party_dps'] / 1e6:.2f}M | {p['pack_units']} | {p['deaths_in_window']}")
secs = sum(p["alive_s"] for p in parties)
print(f"\n## 1. pooled tank damage taken per alive second ({secs:.0f} s)")
tt = pooled("tank_taken")
print(" | ".join(f"{k} {v / 1e3:.0f}k" for k, v in tt.items()))
cnt = Counter()
for p in parties:
    cnt.update(p["counts"])
print("counts:", dict(cnt))
print("absorbed by spell k/s:", {k: round(v / 1e3) for k, v in sorted(pooled("absorb_by").items(), key=lambda x: -x[1])})
print(f"purified k/s {sum(p['purified'] * p['alive_s'] for p in parties) / secs / 1e3:.0f}, Purifying Brew clears {sum(p['purify_n'] for p in parties)} over {secs:.0f} s")
print(f"median armor share of a landed normal swing {med(lambda p: p['armor_share']):.3f}, versatility DR {med(lambda p: p.get('vers_dr')):.1f}%, armor {med(lambda p: p.get('armor_val'))}, max hp {med(lambda p: p['max_hp'])}")
rows = defaultdict(Counter)
for p in parties:
    for k, r in p["rows"].items():
        rows[k].update(r)
print("source | ability | n (avoided) | incoming k/s | avoided | absorbed | taken k/s | per landed")
for k, r in sorted(rows.items(), key=lambda x: -x[1]["incoming"] - x[1]["taken"]):
    s, a = k.split("|")
    print(f"{s} | {a} | {r['n']} ({r['avoid_n']}) | {r['incoming'] / secs / 1e3:.0f} | {r['avoided'] / secs / 1e3:.0f} | "
          f"{r['absorbed'] / secs / 1e3:.0f} | {r['taken'] / secs / 1e3:.0f} | {(r['incoming'] - r['avoided']) / max(1, r['n']) / 1e3:.0f}k")
mel = defaultdict(Counter)
for p in parties:
    for s, c in p["melee"].items():
        mel[s].update(c)
print("melee: creature | swings per alive s | avoided % | after-armor per landed | pre-armor per landed")
for s, c in sorted(mel.items(), key=lambda x: -x[1]["n"]):
    print(f"  {s} | {c['n'] / secs:.2f} | {100 * c['avoided'] / max(1, c['n']):.0f} | {c['after'] / max(1, c['landed']) / 1e3:.0f}k | {c['pre_armor'] / max(1, c['landed']) / 1e3:.0f}k")
print(f"\n## 2. pooled healing received k/s: {sum(p['heal_total'] * p['alive_s'] for p in parties) / secs / 1e3:.0f}")
for k, v in sorted(pooled("heal").items(), key=lambda x: -x[1])[:20]:
    print(f"  {k} | {v / 1e3:.1f}k/s")
print("\n## 3. pooled uptime % (tracked auras)")
up = pooled("uptime")
for spec in NAMES.values():
    print(f"  {spec}: " + ", ".join(f"{k.split('|')[1]} {v:.0f}" for k, v in sorted(up.items(), key=lambda x: -x[1]) if k.startswith(spec) and v >= 1))
cc = Counter()
for p in parties:
    cc.update(p["casts"])
print(f"\ncasts in window per party (sum / {len(parties)}):")
for spec in NAMES.values():
    print(f"  {spec}: " + ", ".join(f"{k.split('|')[1]} {v / len(parties):.1f}" for k, v in cc.most_common() if k.startswith(spec + "|")))
print("\n## 4. pack")
print(f"  units in window median {med(lambda p: p['pack_units'])}, deaths in window median {med(lambda p: p['deaths_in_window'])}, party dps median {med(lambda p: p['party_dps']) / 1e6:.2f}M (pooled {sum(p['party_dps'] * p['alive_s'] for p in parties) / secs / 1e6:.2f}M)")
for p in parties[:3]:
    print(f"  {p['run']}:{p['suffix']} alive per s: {' '.join(map(str, p['alive_per_s']))}")
ec = Counter()
for p in parties:
    ec.update(p["enemy_casts"])
print("\n## 5. enemy casts per party (entry|spell|type: sum/parties)")
for k, v in sorted(ec.items()):
    print(f"  {k}: {v / len(parties):.1f}")
io = Counter()
for p in parties:
    io.update(p["interrupts"])
print("  interrupts:", {k: round(v / len(parties), 1) for k, v in io.items()})
print("\n## 7. party damage taken per alive second (after armor), and deaths")
pt = pooled("party_taken")
for s, v in pt.items():
    tops = Counter()
    for p in parties:
        for a, x in p["party_taken_top"].get(s, {}).items():
            tops[a] += x * p["alive_s"]
    print(f"  {s}: {v / 1e3:.0f}k/s; " + ", ".join(f"{a} {x / secs / 1e3:.0f}k" for a, x in tops.most_common(4)))
print("  healer hps pooled", round(sum(p['healer_hps'] * p['alive_s'] for p in parties) / secs / 1e3), "k; mana first/last", [p["healer_mana_first_last"] for p in parties])
print("  deaths:", [(f"{p['run']}:{p['suffix']}", p["deaths"]) for p in parties])
if OUT:
    json.dump(parties, open(OUT, "w"), indent=1, default=str)
