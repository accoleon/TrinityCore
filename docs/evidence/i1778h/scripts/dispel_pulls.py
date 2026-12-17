#!/usr/bin/env python3
"""Dispel measure of raid finder Nek'zali pulls from a stack's bots-events.sqlite (one side), with the per-debuff table
(applications, dispelled, doubled, median and worst landing to dispel, who dispelled) beside the reference's
(ref_dispels.py). Extends docs/evidence/i1778a/scripts/dispel_pulls.py.

usage: dispel_pulls.py <bots-events.sqlite> <label> --since-ms MS [--until-ms MS] [--json out.json]

A pull is an `encounter` row (3470) opened inside the window. Per pull:
  * every `Combat.dispel.applied` row on a pull player inside the pull (+ 30 s after it) is one application (`app`, keyed
    with the run id: the sequence restarts with the server); its `Combat.dispel.ended` row says why it ended (dispel /
    expire / death / other) and `age_ms` after landing; the `Combat.dispel.cast` rows with its `app` are the casts that
    reached it.
  * doubled = applications two or more dispel casts reached, plus the `nothing` casts whose target lost an application
    to a dispel within LATE_MS (`last_end_why` dispel): a cast that found nothing because another bot removed the aura.
  * `Group.controller.order` rows of kind dispel (the order board): issued / refused by reason / landed / missed / expired /
    cancelled by reason / reassigned (an order with `replaces`), and the applications that ended with an open order on
    them (an order whose last state at the end time is issued, accepted or fired).
  * lowest tank health (damage-taken hp / max_hp of the tanks), deaths with the killing ability (encounter_death), kills,
    kill time, Latent Cultist burst 1292899 hits on players.
"""
import argparse
import json
import sqlite3
import statistics
import sys
from collections import Counter, defaultdict

REND, POISON_BOLT, BURST = 1287434, 1290147, 1292899
LATE_MS = 3000
# Casts of the before arm carry no `triggered` field; its one passive removal is Soul Cleanse, which Immolation Aura triggers.
PASSIVE_PROCS = {1266617}
SAME_CAST_MS = 5    # a multi-effect dispel (Nature's Cure has three) closes its order with its last effect, a few ms after the first removed the aura
OPEN = {"issued", "accepted", "fired"}
SPECS = {65: "Paladin-Holy", 105: "Druid-Restoration", 256: "Priest-Discipline", 257: "Priest-Holy", 264: "Shaman-Restoration",
         270: "Monk-Mistweaver", 1468: "Evoker-Preservation", 66: "Paladin-Protection", 70: "Paladin-Retribution",
         104: "Druid-Guardian", 102: "Druid-Balance", 103: "Druid-Feral", 262: "Shaman-Elemental", 263: "Shaman-Enhancement",
         258: "Priest-Shadow", 62: "Mage-Arcane", 63: "Mage-Fire", 64: "Mage-Frost", 71: "Warrior-Arms", 72: "Warrior-Fury",
         250: "DeathKnight-Blood", 577: "DemonHunter-Havoc", 581: "DemonHunter-Vengeance", 1480: "DemonHunter-Devourer"}


def med(values):
    return round(statistics.median(values)) if values else None


def span(values):
    return f"{min(values)}-{max(values)}" if values else "-"


def pull_rows(db, since_ms, until_ms):
    q = "select id, run_id, instance_id, opened_ms, ended_ms, result from encounter where encounter_id=3470 and opened_ms>=?"
    args = [since_ms]
    if until_ms:
        q += " and opened_ms<=?"
        args.append(until_ms)
    return db.execute(q + " order by id", args).fetchall()


def analyse_pull(db, enc, run_id, inst, opened, ended, result):
    players = {g: (n, (role or "").lower()) for g, n, role in db.execute(
        "select guid, name, role from encounter_player where encounter=?", (enc,))}
    q = ",".join(str(g) for g in players)
    end = (ended or opened) + 30000
    out = {"encounter": enc, "instance": inst, "result": result, "duration_s": round(((ended or opened) - opened) / 1000.0, 1)}

    apps, ends, casts = {}, {}, defaultdict(list)
    late = []
    all_casts = 0
    nothing = Counter()     # (rotation|triggered, result) -> casts
    for t, typ, p in db.execute(
            "select t, type, payload from event where run_id=? and subsystem='Combat' and feature='dispel' and t between ? and ? order by id",
            (run_id, opened - 5000, end)):
        d = json.loads(p)
        if typ == "applied" and d["target_guid"] in players:
            apps[d["app"]] = dict(d, t=t)
        elif typ == "ended" and d["app"] in apps:
            ends[d["app"]] = dict(d, t=t)
        elif typ == "cast" and d["target_guid"] in players:
            triggered = bool(d["triggered"]) if "triggered" in d else d["spell"] in PASSIVE_PROCS
            nothing[("triggered" if triggered else "rotation", d["result"])] += 1
            if triggered:
                continue
            all_casts += 1
            if d["app"]:
                casts[d["app"]].append(dict(d, t=t))
            elif d.get("last_end_why") == "dispel" and d.get("last_end_ago_ms", 1 << 30) <= LATE_MS:
                late.append(dict(d, t=t))
    out["dispel_casts_all"] = all_casts      # rotation casts: triggered ones are counted apart
    out["rotation_casts_nothing"] = nothing[("rotation", "nothing")]
    out["triggered_casts_nothing"] = nothing[("triggered", "nothing")]
    out["triggered_casts"] = sum(v for (k, _), v in nothing.items() if k == "triggered")

    def aura_stats(aura):
        mine = [a for a, d in apps.items() if d["aura"] == aura]
        why = Counter(ends[a]["why"] if a in ends else "open" for a in mine)
        removed_ages = [ends[a]["age_ms"] for a in mine if a in ends and ends[a]["why"] == "dispel"]
        reaching = sum(len(casts.get(a, [])) for a in mine)
        removed = why["dispel"]
        multi = [a for a in mine if len(casts.get(a, [])) >= 2]
        late_aura = [c for c in late if c.get("last_end_aura") == aura]
        return {"apps": len(mine), "dispel": removed, "expire": why["expire"], "death": why["death"], "other": why["other"],
                "open": why["open"], "ages_ms": removed_ages, "age_median_ms": med(removed_ages), "age_range_ms": span(removed_ages),
                "casts_reaching": reaching, "casts_per_removed": round(reaching / removed, 2) if removed else None,
                "multi_cast_apps": len(multi), "late_nothing": len(late_aura), "doubled": len(multi) + len(late_aura)}

    spec_of = {g: s for g, s in db.execute("select guid, spec from encounter_player where encounter=?", (enc,))}
    remover = {}
    for a, cl in casts.items():
        for c in cl:
            if c["result"] == "removed" and a not in remover:
                remover[a] = (c["dispeller_guid"], c["spell"])
    out["per_aura"] = {}
    for aura in sorted({d["aura"] for d in apps.values()}):
        st = aura_stats(aura)
        st["name"] = next(d.get("aura_name", "") for d in apps.values() if d["aura"] == aura)
        st["dispel_type"] = next(d.get("dispel_type") for d in apps.values() if d["aura"] == aura)
        st["by"] = dict(Counter(f"{SPECS.get(spec_of.get(remover[a][0]), spec_of.get(remover[a][0]))} {remover[a][1]}"
                                for a, d in apps.items() if d["aura"] == aura and a in remover and a in ends
                                and ends[a]["why"] == "dispel"))
        out["per_aura"][str(aura)] = st
    out["rend"] = aura_stats(REND)
    out["poison_bolt"] = aura_stats(POISON_BOLT)
    all_auras = {d["aura"] for d in apps.values()}
    out["all_apps"] = len(apps)
    out["all_multi_cast_apps"] = sum(1 for a in apps if len(casts.get(a, [])) >= 2)
    out["all_late_nothing"] = len(late)
    out["all_doubled"] = out["all_multi_cast_apps"] + len(late)
    out["all_removed_by_dispel"] = sum(1 for a in apps if a in ends and ends[a]["why"] == "dispel")
    out["all_casts_reaching"] = sum(len(v) for v in casts.values())

    # the order board
    states = defaultdict(list)      # (party, order_id) -> [(t, state, reason, row)]
    for t, p in db.execute("select t, payload from event where run_id=? and subsystem='Group' and feature='controller' and type='order' "
                           "and t between ? and ? order by id", (run_id, opened - 5000, end)):
        d = json.loads(p)
        if d.get("kind") != "dispel" or d["target_guid"] not in players:
            continue
        states[(d["party"], d["order_id"])].append((t, d["state"], d["reason"], d))
    orders = {"issued": 0, "refused": Counter(), "landed": 0, "missed": Counter(), "expired": Counter(), "cancelled": Counter(),
              "reassigned": 0, "own": 0, "own_landed": 0, "own_missed": 0, "no_outcome": 0, "tiers": Counter()}
    for key, rows in states.items():
        first = rows[0][3]
        if first["reason"] == "own":
            orders["own"] += 1
            last = rows[-1][1]
            orders["own_landed" if last == "landed" else "own_missed" if last == "missed" else "no_outcome"] += 1
            continue
        orders["issued"] += 1
        orders["tiers"][first.get("tier")] += 1
        if first.get("replaces"):
            orders["reassigned"] += 1
        last_state, last_reason = rows[-1][1], rows[-1][2]
        if last_state == "refused":
            orders["refused"][last_reason] += 1
        elif last_state == "landed":
            orders["landed"] += 1
        elif last_state == "missed":
            orders["missed"][last_reason] += 1
        elif last_state == "expired":
            orders["expired"][last_reason] += 1
        elif last_state == "cancelled":
            orders["cancelled"][last_reason] += 1
        else:
            orders["no_outcome"] += 1
    out["orders"] = {k: (dict(v) if isinstance(v, Counter) else v) for k, v in orders.items()}

    # applications that ended with an open order on them: strict (the order's state at the end row's own millisecond) and
    # with the same cast's later effects counted (SAME_CAST_MS)
    open_strict = open_at_end = 0
    for a, e in ends.items():
        d = apps[a]
        for key, rows in states.items():
            first = rows[0][3]
            if first["reason"] == "own" or first["target_guid"] != d["target_guid"] or first.get("aura") != d["aura"]:
                continue
            if rows[0][0] > e["t"]:
                continue
            if [s for tt, s, _, _ in rows if tt <= e["t"]][-1] in OPEN:
                open_strict += 1
                if [s for tt, s, _, _ in rows if tt <= e["t"] + SAME_CAST_MS][-1] in OPEN:
                    open_at_end += 1
    out["open_orders_at_app_end"] = open_at_end
    out["open_orders_at_app_end_strict"] = open_strict

    # a cast with no order on a bearer another bot's open order holds
    violations = 0
    for a, cl in casts.items():
        for c in cl:
            for key, rows in states.items():
                first = rows[0][3]
                if first["reason"] == "own" or first["target_guid"] != c["target_guid"] or first["bot"] == c["dispeller"]:
                    continue
                before = [s for tt, s, _, _ in rows if tt <= c["t"]]
                if before and before[-1] in OPEN:
                    violations += 1
    out["casts_on_other_bots_open_order"] = violations

    # tanks, deaths, bursts
    tanks = {g for g, (_, role) in players.items() if role == "tank"}
    low = {}
    for g in tanks:
        vals = []
        for p, in db.execute("select payload from event where run_id=? and guid=? and subsystem='Combat' and feature='damage' "
                             "and type='taken' and t between ? and ?", (run_id, g, opened, ended or opened)):
            d = json.loads(p)
            if d.get("max_hp"):
                vals.append(100.0 * d["hp"] / d["max_hp"])
        low[players[g][0]] = round(min(vals), 1) if vals else None
    out["tank_low_pct"] = low
    known = [v for v in low.values() if v is not None]
    out["tank_low_min_pct"] = min(known) if known else None
    deaths = db.execute("select e.guid, e.t_ms, e.spell, e.killer_name from encounter_death e where encounter=?", (enc,)).fetchall()
    out["deaths"] = [{"player": players.get(g, ("?", ""))[0], "t_ms": t, "spell": s, "killer": k} for g, t, s, k in deaths]
    bursts = db.execute(
        f"select count(*) from event where run_id=? and subsystem='Combat' and feature='damage' and type='taken' and guid in ({q}) "
        "and t between ? and ? and json_extract(payload,'$.spell')=?", (run_id, opened, ended or opened, BURST)).fetchone()[0]
    out["burst_hits_on_players"] = bursts
    return out


def render(label, pulls):
    lines = [f"# {label}: {len(pulls)} pull(s)", ""]
    lines.append("| pull | inst | result | s | deaths | tank low % | Rend apps | dispel | expire | death | median ms | range ms | casts/removed | doubled | burst hits |")
    lines.append("|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|")
    for p in pulls:
        r = p["rend"]
        lines.append(f"| {p['encounter']} | {p['instance']} | {p['result']} | {p['duration_s']} | {len(p['deaths'])} | {p['tank_low_min_pct']} | "
                     f"{r['apps']} | {r['dispel']} | {r['expire']} | {r['death']} | {r['age_median_ms']} | {r['age_range_ms']} | "
                     f"{r['casts_per_removed']} | {r['doubled']} | {p['burst_hits_on_players']} |")
    ages = [a for p in pulls for a in p["rend"]["ages_ms"]]
    tot = lambda k: sum(p["rend"][k] for p in pulls)
    lines += ["", f"Essence Rend {REND}: applications {tot('apps')}, removed by dispel {tot('dispel')} "
              f"({round(tot('dispel') / tot('apps'), 3) if tot('apps') else None}), expired {tot('expire')}, death {tot('death')}, other {tot('other')}, open {tot('open')}; "
              f"landing to removal median {med(ages)} ms, range {span(ages)} ms (n={len(ages)}); casts reaching {tot('casts_reaching')}, "
              f"per removed {round(tot('casts_reaching') / tot('dispel'), 2) if tot('dispel') else None}; doubled {tot('doubled')} "
              f"(apps hit by 2+ casts {tot('multi_cast_apps')}, late nothing {tot('late_nothing')})"]
    pb = lambda k: sum(p["poison_bolt"][k] for p in pulls)
    pages = [a for p in pulls for a in p["poison_bolt"]["ages_ms"]]
    lines.append(f"Poison Bolt {POISON_BOLT}: applications {pb('apps')}, dispel {pb('dispel')}, expire {pb('expire')}, death {pb('death')}, other {pb('other')}; "
                 f"median {med(pages)} ms range {span(pages)}; casts per removed {round(pb('casts_reaching') / pb('dispel'), 2) if pb('dispel') else None}; doubled {pb('doubled')}")
    lines.append(f"All dispellable applications: {sum(p['all_apps'] for p in pulls)}, removed by dispel {sum(p['all_removed_by_dispel'] for p in pulls)}, "
                 f"casts reaching {sum(p['all_casts_reaching'] for p in pulls)}, doubled {sum(p['all_doubled'] for p in pulls)}; "
                 f"rotation dispel casts on a pull player {sum(p['dispel_casts_all'] for p in pulls)}, of which removed nothing "
                 f"{sum(p['rotation_casts_nothing'] for p in pulls)}; triggered dispels {sum(p['triggered_casts'] for p in pulls)}, "
                 f"of which removed nothing {sum(p['triggered_casts_nothing'] for p in pulls)}")
    lines += ["", "Per dispellable debuff (pooled):", "",
              "| aura | name | type | apps | dispelled | expired | death | other | open | doubled | median ms | worst ms | casts/removed | who dispelled |",
              "|---|---|---|---|---|---|---|---|---|---|---|---|---|---|"]
    for aura in sorted({a for p in pulls for a in p["per_aura"]}, key=int):
        rows = [p["per_aura"][aura] for p in pulls if aura in p["per_aura"]]
        t = lambda k: sum(r[k] for r in rows)
        ag = [x for r in rows for x in r["ages_ms"]]
        who = Counter()
        for r in rows:
            who.update(r["by"])
        lines.append(f"| {aura} | {rows[0]['name']} | {rows[0]['dispel_type']} | {t('apps')} | {t('dispel')} | {t('expire')} | {t('death')} | "
                     f"{t('other')} | {t('open')} | {t('doubled')} | {med(ag)} | {max(ag) if ag else '-'} | "
                     f"{round(t('casts_reaching') / t('dispel'), 2) if t('dispel') else '-'} | "
                     f"{', '.join(f'{k} {v}' for k, v in who.most_common())} |")
    lines.append("")
    o = Counter()
    for p in pulls:
        for k, v in p["orders"].items():
            if isinstance(v, dict):
                for kk, vv in v.items():
                    o[f"{k}:{kk}"] += vv
            else:
                o[k] += v
    lines.append("Dispel orders: " + ", ".join(f"{k} {v}" for k, v in sorted(o.items())) if o else "Dispel orders: none")
    lines.append(f"Applications ended with an open order: {sum(p['open_orders_at_app_end'] for p in pulls)} "
                 f"(strict, no same-cast allowance: {sum(p['open_orders_at_app_end_strict'] for p in pulls)}); casts on a bearer another bot's open order held: "
                 f"{sum(p['casts_on_other_bots_open_order'] for p in pulls)}")
    lows = [p["tank_low_min_pct"] for p in pulls if p["tank_low_min_pct"] is not None]
    lines.append(f"Lowest tank health per pull: {lows}; median {med(lows)}; deaths {sum(len(p['deaths']) for p in pulls)} "
                 f"{[(d['player'], d['spell'], d['killer']) for p in pulls for d in p['deaths']]}; kills "
                 f"{sum(1 for p in pulls if p['result'] == 'kill')}/{len(pulls)}; kill time s {[p['duration_s'] for p in pulls if p['result'] == 'kill']}; "
                 f"burst hits on players {[p['burst_hits_on_players'] for p in pulls]}")
    return "\n".join(lines)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("db")
    ap.add_argument("label")
    ap.add_argument("--since-ms", type=int, required=True)
    ap.add_argument("--until-ms", type=int, default=0)
    ap.add_argument("--json")
    a = ap.parse_args()
    db = sqlite3.connect(f"file:{a.db}?mode=ro", uri=True)
    pulls = [analyse_pull(db, *row) for row in pull_rows(db, a.since_ms, a.until_ms)]
    print(render(a.label, pulls))
    if a.json:
        json.dump(pulls, open(a.json, "w"), indent=1, default=str)


if __name__ == "__main__":
    sys.exit(main())
