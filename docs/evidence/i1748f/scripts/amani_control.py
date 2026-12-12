#!/usr/bin/env python3
"""Per Nek'zali pull: the Restless Amani (261509) that reached the Soulcoil Well, the share of each Amani's walk under a
stun, root or slow a player put on it, the stuns and roots that landed on an Amani already held, the immune results,
and the tactic orders by verb and state.

Sources: the boss script's lines in Server.log ("[3470 t=..s iN] Restless Amani <guid> rises / steps onto the arena floor /
reached the Soulcoil Well", "Restless Amani dies (<killer>)") and the slice's bots-events.sqlite (Combat.encounter.control
apply/remove/hit/miss, Combat.damage.done killed=true on 261509, Group.run.enter for the bot -> instance map,
Group.controller.order kind=tactic). The script's pull clock (t=) is placed on the event clock by the kills: each
"dies (<killer>)" line is paired with that killer's killed=true damage row on an Amani; the median offset per instance.

Usage: amani_control.py <Server.log> <bots-events.sqlite> [--since-ms MS] [--json out.json]
"""
import argparse
import json
import re
import sqlite3
import statistics
from collections import defaultdict

AMANI = 261509
# the stun and root auras the tactic step's abilities apply (BotEncounter's tactic table): Hammer of Justice, Storm Bolt's
# stun, Mighty Bash, Asphyxiate, Chaos Nova, Intimidation's pet stun, Leg Sweep, Mass Entanglement, Entangling Roots, Frost Nova
# the aura an order's spell applies when it is not the spell itself (Storm Bolt, Intimidation)
ORDER_AURA = {107570: 132169, 19577: 24394}
TACTIC_SPELLS = {853, 132169, 5211, 221562, 179057, 24394, 119381, 102359, 339, 122}
LINE = re.compile(r"\[3470 t=([\d.]+)s i(\d+)\] (.*)$")
GUID = re.compile(r"Restless Amani (Creature-\S+-261509-([0-9A-F]+))")


def union(intervals):
    total, end = 0, None
    for a, b in sorted(intervals):
        if end is None or a > end:
            total += b - a
            end = b
        elif b > end:
            total += b - end
            end = b
    return total


def clip(intervals, lo, hi):
    return [(max(a, lo), min(b, hi)) for a, b in intervals if min(b, hi) > max(a, lo)]


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("serverlog")
    ap.add_argument("sqlite")
    ap.add_argument("--since-ms", type=int, default=0)
    ap.add_argument("--json")
    ap.add_argument("--instances", help="comma list: only the pulls of these instance ids (the ones that ended in a kill or wipe)")
    args = ap.parse_args()

    # ---- the boss script's lines, per instance; a new pull starts when t goes back
    pulls = []          # each: dict(instance, amani{guid: {...}}, deaths[(t, killer)])
    current = {}
    for raw in open(args.serverlog, errors="replace"):
        m = LINE.search(raw)
        if not m:
            continue
        t, inst, text = float(m.group(1)), int(m.group(2)), m.group(3)
        p = current.get(inst)
        if p is None or t + 5 < p["last_t"]:
            p = {"instance": inst, "amani": {}, "deaths": [], "last_t": t, "first_t": t, "rites_amani": 0}
            pulls.append(p)
            current[inst] = p
        p["last_t"] = t
        g = GUID.search(text)
        if g:
            guid, counter = g.group(1), int(g.group(2), 16)
            a = p["amani"].setdefault(guid, {"counter": counter, "rise": None, "floor": None, "end": None, "how": None})
            if " rises" in text and a["rise"] is None:
                a["rise"] = t
            elif "steps onto the arena floor" in text:
                a["floor"] = t
            elif "reached the Soulcoil Well" in text:
                a["end"], a["how"] = t, "well"
        elif "Restless Amani dies (" in text:
            killer = re.search(r"Restless Amani dies \(([^)]*)\)", text).group(1)
            p["deaths"].append((t, killer))
        if "Soulcoil Rite" in text and "from Restless Amani at the well" in text:
            p["rites_amani"] += 1

    db = sqlite3.connect(args.sqlite)
    names = dict(db.execute("select guid, name from bot"))
    # bot -> [(t, instance)]
    enters = defaultdict(list)
    for guid, t, payload in db.execute("select guid, t, payload from event where subsystem='Group' and feature='run' "
                                       "and type='enter' and t >= ?", (args.since_ms,)):
        enters[guid].append((t, json.loads(payload).get("instance_id")))
    for v in enters.values():
        v.sort()

    def inst_of(bot, t):
        best = None
        for te, inst in enters.get(bot, []):
            if te <= t:
                best = inst
        return best

    kills = defaultdict(list)   # (instance, killer name) -> [(t, guid string)]
    for guid, t, payload in db.execute("select guid, t, payload from event where subsystem='Combat' and feature='damage' "
                                       "and type='done' and payload like '%\"killed\":true%' and payload like '%261509%' and t >= ?",
                                       (args.since_ms,)):
        d = json.loads(payload)
        if d.get("target_entry") != AMANI:
            continue
        kills[(inst_of(guid, t), names.get(guid))].append((t, d["target_guid"]))

    control = defaultdict(list)  # (instance, counter) -> [(t, what, verb, spell, bot, payload)]
    for guid, t, payload in db.execute("select guid, t, payload from event where subsystem='Combat' and feature='encounter' "
                                       "and type='control' and t >= ?", (args.since_ms,)):
        d = json.loads(payload)
        if d.get("target_entry") != AMANI:
            continue
        control[(inst_of(guid, t), d["target_guid"])].append((t, d["what"], d["verb"], d["spell"], guid, d))

    orders = defaultdict(list)   # instance -> rows
    for guid, t, payload in db.execute("select guid, t, payload from event where subsystem='Group' and feature='controller' "
                                       "and type='order' and payload like '%\"kind\":\"tactic\"%' and t >= ?", (args.since_ms,)):
        orders[inst_of(guid, t)].append((t, json.loads(payload)))

    out = []
    used_instances = defaultdict(int)
    keep = {int(x) for x in args.instances.split(",")} if args.instances else None
    for p in pulls:
        if not p["amani"] or (keep is not None and p["instance"] not in keep):
            continue
        inst = p["instance"]
        # the pull's origin on the event clock: the median of (kill row t - script t) over the paired deaths
        # every (death line, same killer's kill row) pair gives an offset; the densest cluster is the origin
        pairs = [c[0] - t * 1000 for t, killer in p["deaths"] for c in kills.get((inst, killer), [])]
        if not pairs:
            continue
        best = max(pairs, key=lambda o: sum(1 for x in pairs if abs(x - o) <= 1500))
        origin = statistics.median([x for x in pairs if abs(x - best) <= 1500])
        res_pairs = sum(1 for x in pairs if abs(x - best) <= 1500)
        # Amani deaths on the event clock (their own guid)
        death_t = {}
        for (i, _), rows in kills.items():
            if i != inst:
                continue
            for t, g in rows:
                if origin + p["first_t"] * 1000 - 5000 <= t <= origin + p["last_t"] * 1000 + 5000:
                    death_t.setdefault(g, t)
        res = {"instance": inst, "origin_pairs": res_pairs, "deaths_logged": len(p["deaths"]), "pull_seconds": round(p["last_t"] - p["first_t"], 1), "amani": 0, "floor": 0, "well": 0,
               "died": 0, "rites_amani": p["rites_amani"], "rise_ms": 0, "rise_covered_ms": 0, "floor_ms": 0,
               "floor_covered_ms": 0, "by_verb_floor_ms": defaultdict(int), "displace_hits": defaultdict(int),
               "applies": defaultdict(int), "overlap_hold": 0, "overlaps": [], "overlap_250": 0, "overlap_250_by": defaultdict(int), "overlap_stun": 0, "immune": 0, "dr_immune": 0, "miss_other": defaultdict(int),
               "per_amani": []}
        for guid, a in p["amani"].items():
            if a["rise"] is None:
                continue
            res["amani"] += 1
            rise = origin + a["rise"] * 1000
            floor = origin + a["floor"] * 1000 if a["floor"] is not None else None
            if a["how"] == "well":
                end, how = origin + a["end"] * 1000, "well"
                res["well"] += 1
            elif guid in death_t:
                end, how = death_t[guid], "died"
                res["died"] += 1
            else:
                end, how = origin + p["last_t"] * 1000, "pull_end"
            rows = sorted(control.get((inst, a["counter"]), []), key=lambda r: r[0])
            rows = [r for r in rows if rise - 1000 <= r[0] <= end + 1000]
            open_ = {}
            ivs = defaultdict(list)
            for t, what, verb, spell, bot, d in rows:
                key = (spell, bot)
                if what == "apply":
                    res["applies"][verb] += 1
                    if verb in ("stun", "root"):
                        held = [k for k, (t0, v0) in open_.items() if v0 in ("stun", "root")]
                        if held:
                            res["overlap_hold"] += 1
                        if verb == "stun" and any(v0 == "stun" for (t0, v0) in open_.values()):
                            res["overlap_stun"] += 1
                    open_[key] = (t, verb)
                elif what == "remove" and key in open_:
                    t0, v0 = open_.pop(key)
                    ivs[v0].append((t0, t))
                elif what == "hit" and verb in ("knockback", "grip"):
                    res["displace_hits"][verb] += 1
                elif what == "miss":
                    if d.get("dr_immune"):
                        res["dr_immune"] += 1
                    elif d.get("miss") in (7, 8):   # SPELL_MISS_IMMUNE, SPELL_MISS_IMMUNE2
                        res["immune"] += 1
                    else:                           # miss, resist, dodge, parry, block, evade, ...
                        res["miss_other"][str(d.get("miss"))] += 1
            for key, (t0, v0) in open_.items():
                ivs[v0].append((t0, end))
            # a hold (stun or root) that starts while another still runs: how long the two overlap, and whose spell it was
            holds = []
            for t, what, verb, spell, bot, d in rows:
                if what == "apply" and verb in ("stun", "root"):
                    stop = next((r[0] for r in rows if r[0] >= t and r[1] == "remove" and r[3] == spell and r[4] == bot), end)
                    holds.append((t, stop, spell, bot))
            for i, (t0, t1, spell, bot) in enumerate(holds):
                prior = [(b, s) for (a, b, s, _) in holds[:i] if a <= t0 < b]
                if prior:
                    pend, pspell = max(prior)
                    ov = min(t1, pend) - t0
                    kind = "tactic" if spell in TACTIC_SPELLS else "rotation"
                    res["overlaps"].append(int(ov))
                    if ov >= 250:
                        res["overlap_250"] += 1
                        res["overlap_250_by"][kind] += 1
                        # fired by a tactic order: the bot's order of this aura's spell on this Amani fired within 3 s before the aura
                        name = names.get(bot, bot)
                        by_order = any(o.get("state") == "fired" and o.get("bot") == name and o.get("target_guid") == a["counter"]
                                       and ORDER_AURA.get(o.get("spell"), o.get("spell")) == spell
                                       and t0 - 3000 <= ot <= t0 for ot, o in orders.get(inst, []))
                        res.setdefault("overlap_250_detail", []).append(
                            {"ms": int(ov), "spell": spell, "on": pspell, "kind": kind, "order": by_order, "bot": name, "amani": a["counter"]})
            allv = [iv for v in ivs.values() for iv in v]
            rc = union(clip(allv, rise, end))
            res["rise_ms"] += max(0, end - rise)
            res["rise_covered_ms"] += rc
            fc = 0
            if floor is not None and end > floor:
                res["floor"] += 1
                fc = union(clip(allv, floor, end))
                res["floor_ms"] += end - floor
                res["floor_covered_ms"] += fc
                for v, l in ivs.items():
                    res["by_verb_floor_ms"][v] += union(clip(l, floor, end))
            res["per_amani"].append({"guid": guid, "how": how, "rise_s": a["rise"], "floor_s": a["floor"],
                                     "end_s": round((end - origin) / 1000, 1), "walk_s": round((end - rise) / 1000, 1),
                                     "floor_walk_s": round((end - floor) / 1000, 1) if floor else None,
                                     "covered_rise": round(rc / max(1, end - rise), 3),
                                     "covered_floor": round(fc / max(1, end - floor), 3) if floor and end > floor else None})
        res["covered_rise"] = round(res["rise_covered_ms"] / max(1, res["rise_ms"]), 3)
        res["covered_floor"] = round(res["floor_covered_ms"] / max(1, res["floor_ms"]), 3)
        lo, hi = origin + p["first_t"] * 1000 - 2000, origin + p["last_t"] * 1000 + 5000
        st = defaultdict(lambda: defaultdict(int))
        reasons = defaultdict(int)
        for t, d in orders.get(inst, []):
            if lo <= t <= hi:
                st[d["verb"]][d["state"]] += 1
                if d["state"] in ("refused", "missed", "expired", "cancelled") and d.get("reason"):
                    reasons[f'{d["verb"]}:{d["state"]}:{d["reason"]}'] += 1
        res["orders"] = {v: dict(s) for v, s in st.items()}
        res["order_reasons"] = dict(reasons)
        res["by_verb_floor_ms"] = dict(res["by_verb_floor_ms"])
        res["displace_hits"] = dict(res["displace_hits"])
        res["applies"] = dict(res["applies"])
        res["overlap_250_by"] = dict(res["overlap_250_by"])
        res["miss_other"] = dict(res["miss_other"])
        out.append(res)

    for r in out:
        print(f'pull i{r["instance"]} ({r["pull_seconds"]}s): amani {r["amani"]} floor {r["floor"]} well {r["well"]} died {r["died"]} '
              f'rites_from_amani {r["rites_amani"]} | covered rise->end {r["covered_rise"]} floor->end {r["covered_floor"]} '
              f'| by verb on floor (s) {{{", ".join(f"{k}: {v/1000:.1f}" for k, v in r["by_verb_floor_ms"].items())}}} '
              f'| applies {r["applies"]} displace hits {r["displace_hits"]} | overlap hold {r["overlap_hold"]} (stun on stun {r["overlap_stun"]}; '
              f'overlap ms {sorted(r["overlaps"])}; >=250 ms {r["overlap_250"]} {r["overlap_250_by"]}) '
              f'immune {r["immune"]} dr_immune {r["dr_immune"]} other misses by code {r["miss_other"]}')
        for o in r.get("overlap_250_detail", []):
            print(f'   overlap>=250 {o}')
        if r["orders"]:
            print(f'   orders {r["orders"]}')
            print(f'   reasons {r["order_reasons"]}')
    if out:
        tot = lambda k: sum(r[k] for r in out)
        print(f'TOTAL pulls {len(out)}: amani {tot("amani")} floor {tot("floor")} well {tot("well")} died {tot("died")} | '
              f'covered rise->end {tot("rise_covered_ms")/max(1,tot("rise_ms")):.3f} floor->end {tot("floor_covered_ms")/max(1,tot("floor_ms")):.3f} '
              f'| overlap hold {tot("overlap_hold")} (>=250 ms {tot("overlap_250")}) immune {tot("immune")} dr_immune {tot("dr_immune")} '
              f'other misses {sum(sum(r["miss_other"].values()) for r in out)} | overlaps >=250 by order '
              f'{sum(1 for r in out for o in r.get("overlap_250_detail", []) if o["order"])}, by rotation '
              f'{sum(1 for r in out for o in r.get("overlap_250_detail", []) if not o["order"])}')
    if out:
        agg = defaultdict(lambda: defaultdict(int))
        rs = defaultdict(int)
        for r in out:
            for v, st in r["orders"].items():
                for k, n in st.items():
                    agg[v][k] += n
            for k, n in r["order_reasons"].items():
                rs[k] += n
        if agg:
            print("TOTAL orders " + "; ".join(f"{v}: " + ", ".join(f"{k} {agg[v][k]}" for k in
                  ("issued", "accepted", "refused", "fired", "landed", "missed", "expired", "cancelled") if agg[v][k]) for v in sorted(agg)))
            print("TOTAL reasons " + ", ".join(f"{k} {n}" for k, n in sorted(rs.items())))
    if args.json:
        json.dump(out, open(args.json, "w"), indent=1)


if __name__ == "__main__":
    main()
