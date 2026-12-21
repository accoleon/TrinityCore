#!/usr/bin/env python3
"""i1903di reader: each +24 party's first Spirit of Hunger fight and its Feast of Misery casts.

Usage: spirit.py DB RUN [--level 24] [--json]

Per party (bot name suffix): the first Group.pull.engaged row of a Spirit of Hunger (245855) and its spawn, the fight's end
(the Group.pull.kill row of that spawn, a Group.wipe.wipe row, or 120 s), the Feast of Misery 1238687 casts in it
(Combat.timeline.enemy_cast_begin in the party's instance), and per Feast:
- measured: the 1238725 ticks on the party (Combat.damage.taken `original`, before absorbs) from the cast start to +7.5 s;
- projected at the cast bar: the first Combat.timeline.entry row of 1238687 from the cast bar for the party (`total`/`hits` a member);
- projected from the aura: the Combat.heal.projection `periodic` text `1238687>1238725 from 245855 <tick>x<n>` (the healer's line);
- the members' defensives cast (Combat.rotation.cast_verified and cast_unverified: a totem summon is unverified) from 1 s before the cast to 7 s after it;
- deaths whose killing blow is 1238725.
Per fight: the healer's casts per minute and effective healing per second (Combat.heal.done `effective`), wipes.
"""
import json
import re
import sqlite3
import statistics
import sys
from collections import defaultdict

SPIRIT = 245855
FEAST, LEECH = 1238687, 1238725
DEFENSIVE = {1966: "Feint", 22812: "Barkskin", 61336: "Survival Instincts", 118038: "Die by the Sword", 97462: "Rallying Cry",
             31224: "Cloak of Shadows", 5277: "Evasion", 108271: "Astral Shift", 98008: "Spirit Link Totem",
             108280: "Healing Tide Totem", 5394: "Healing Stream Totem", 115203: "Fortifying Brew", 1241059: "Celestial Infusion"}
HEALER_SPELLS = {1064: "Chain Heal", 77472: "Healing Wave", 8004: "Healing Surge", 61295: "Riptide", 188443: "Chain Lightning",
                 188196: "Lightning Bolt", 5394: "Healing Stream Totem", 73685: "Unleash Life", 444995: "Surging Totem",
                 98008: "Spirit Link Totem", 108280: "Healing Tide Totem", 378081: "Nature's Swiftness", 77130: "Purify Spirit",
                 108271: "Astral Shift"}
TICK_RE = re.compile(r"1238687>1238725 from 245855 (\d+)x(\d+)")
TARGET_RE = re.compile(r"(\S+) share [\d.]+ impact_ms \d+ hit \d+ total (\d+) hits ([\d.]+) duration_ms (\d+)")


def med(values):
    return statistics.median(values) if values else float("nan")


def main():
    db, run = sys.argv[1], int(sys.argv[2])
    level = int(sys.argv[sys.argv.index("--level") + 1]) if "--level" in sys.argv else 24
    con = sqlite3.connect(f"file:{db}?mode=ro", uri=True)
    bots = {g: (n, c) for g, n, c in con.execute("SELECT guid, name, class FROM bot")}
    sfx_of = lambda guid: bots[guid][0][-2:] if guid in bots else None
    start = {}
    for guid, t, payload in con.execute("SELECT guid, t, payload FROM event WHERE run_id=? AND subsystem='Group' AND feature='run' "
                                        "AND type='keystone' AND json_extract(payload,'$.result')='running'", (run,)):
        p = json.loads(payload)
        if p.get("level") == level and guid in bots:
            start.setdefault(sfx_of(guid), t)
    # The first Spirit of Hunger engagement per party; its instance and group.
    fight = {}
    for guid, t, payload in con.execute("SELECT guid, t, payload FROM event WHERE run_id=? AND subsystem='Group' AND feature='pull' "
                                        "AND type='engaged' AND json_extract(payload,'$.entry')=? ORDER BY t", (run, SPIRIT)):
        s = sfx_of(guid)
        if s not in start or s in fight or t < start[s]:
            continue
        p = json.loads(payload)
        fight[s] = {"t0": t, "spawn": p.get("spawn_id"), "instance": p.get("instance_id"), "group": p.get("group"),
                    "end": t + 120000, "how": "120 s"}
    for guid, t, feature, payload in con.execute("SELECT guid, t, feature, payload FROM event WHERE run_id=? AND subsystem='Group' AND "
                                                 "((feature='pull' AND type='kill' AND json_extract(payload,'$.entry')=?) OR feature='wipe') "
                                                 "ORDER BY t", (run, SPIRIT)):
        s = sfx_of(guid)
        f = fight.get(s)
        if not f or t < f["t0"] or f["how"] != "120 s":
            continue
        p = json.loads(payload)
        if feature == "pull" and p.get("spawn_id") != f["spawn"]:
            continue
        if t <= f["end"]:
            f["end"] = t
            f["how"] = "kill" if feature == "pull" else "wipe"
    inst = {f["instance"]: s for s, f in fight.items()}
    party_key = {int(f["group"].split("-")[-1], 16): s for s, f in fight.items() if f.get("group")}
    feasts = defaultdict(list)
    for t, payload in con.execute("SELECT t, payload FROM event WHERE run_id=? AND subsystem='Combat' AND feature='timeline' AND "
                                  "type='enemy_cast_begin' AND json_extract(payload,'$.spell')=? ORDER BY t", (run, FEAST)):
        p = json.loads(payload)
        s = inst.get(p.get("instance_id"))
        if s and fight[s]["t0"] - 5000 <= t <= fight[s]["end"]:
            feasts[s].append(t)
    # Cast-bar projections (first cast_bar entry row of 1238687 per party after each Feast's start).
    bar_rows = defaultdict(list)
    for t, payload in con.execute("SELECT t, payload FROM event WHERE run_id=? AND subsystem='Combat' AND feature='timeline' AND type='entry' "
                                  "AND json_extract(payload,'$.spell')=? AND json_extract(payload,'$.source')='cast_bar' "
                                  "AND json_extract(payload,'$.state')='added' ORDER BY t", (run, FEAST)):
        p = json.loads(payload)
        s = party_key.get(p.get("party"))
        if s:
            bar_rows[s].append((t, p))
    party_guids = defaultdict(set)
    for g, (n, c) in bots.items():
        party_guids[n[-2:]].add(g)

    rows = []
    feast_rows = []
    killers = defaultdict(int)
    defs_total = defaultdict(int)
    for s in sorted(fight):
        f = fight[s]
        lo, hi = f["t0"], f["end"]
        guids = party_guids[s]
        healer = next((g for g in guids if bots[g][1] == 7), None)
        q = ("SELECT guid, t, feature, type, payload FROM event WHERE run_id=? AND subsystem='Combat' AND t BETWEEN ? AND ? AND ("
             "(feature='rotation' AND type IN ('cast_verified','cast_unverified')) OR (feature='heal' AND type IN ('done','projection')) OR "
             "(feature='damage' AND type='taken' AND json_extract(payload,'$.spell')=?)) AND guid IN (%s)" % ",".join(map(str, guids)))
        ev = [(g, t, fe, ty, json.loads(pl)) for g, t, fe, ty, pl in con.execute(q, (run, lo - 5000, hi + 8000, LEECH))]
        secs = max(1.0, (hi - lo) / 1000.0)
        healer_casts = defaultdict(int)
        eff = 0.0
        for g, t, fe, ty, p in ev:
            if g == healer and lo <= t <= hi:
                if fe == "rotation":
                    healer_casts[p.get("spell")] += 1
                elif ty == "done":
                    eff += p.get("effective") or 0
        feast_deaths = sum(1 for g, t, fe, ty, p in ev if ty == "taken" and p.get("killed") and lo <= t <= hi + 7500)
        for (pl,) in con.execute("SELECT payload FROM event WHERE run_id=? AND subsystem='Combat' AND feature='damage' AND type='taken' AND "
                                 "t BETWEEN ? AND ? AND json_extract(payload,'$.killed') AND guid IN (%s)" % ",".join(map(str, guids)), (run, lo, hi)):
            p = json.loads(pl)
            killers[(p.get("source"), p.get("spell"))] += 1
        rows.append((s, f, secs, healer_casts, eff / secs, feast_deaths, len(feasts[s])))
        for t0 in feasts[s]:
            ticks = [(g, t, p) for g, t, fe, ty, p in ev if ty == "taken" and t0 <= t <= t0 + 7500]
            measured = defaultdict(list)
            for g, t, p in ticks:
                measured[bots[g][0]].append(p.get("original") or 0)
            projected_aura = defaultdict(list)
            for g, t, fe, ty, p in ev:
                if ty == "projection" and g == healer and t0 <= t <= t0 + 7500:
                    m = TICK_RE.search(p.get("periodic") or "")
                    if m:
                        projected_aura[p["member"]].append(int(m.group(1)))
            bar = next((p for t, p in bar_rows[s] if t0 - 200 <= t <= t0 + 2000), None)
            bar_total = {}
            if bar:
                for name, total, hits, dur in TARGET_RE.findall(bar.get("targets") or ""):
                    bar_total[name] = (float(total), float(hits))
            defs = defaultdict(int)
            for g, t, fe, ty, p in ev:
                if fe == "rotation" and t0 - 1000 <= t <= t0 + 7000 and p.get("spell") in DEFENSIVE:
                    defs[DEFENSIVE[p["spell"]]] += 1
            hcasts = defaultdict(int)
            for g, t, fe, ty, p in ev:
                if fe == "rotation" and g == healer and t0 - 1000 <= t <= t0 + 7000:
                    hcasts[HEALER_SPELLS.get(p.get("spell"), str(p.get("spell")))] += 1
            deaths = sum(1 for g, t, p in ticks if p.get("killed"))
            for k, v in defs.items():
                defs_total[k] += v
            feast_rows.append((s, (t0 - f["t0"]) / 1000.0, measured, projected_aura, bar_total, defs, hcasts, deaths))

    out = {"run": run, "parties": [], "feasts": []}
    print(f"run {run}, +{level}: {len(rows)} parties with a Spirit of Hunger fight ({','.join(r[0] for r in rows)}); "
          f"{len(start)} parties keyed")
    print()
    print("## First Spirit of Hunger fight per party")
    print()
    print("| party | spawn | from key start s | length s | end | Feasts | Feast kills | healer effective /s | CH/min | HW/min | HS/min | CL/min | Riptide/min | HST | HTT | SLT |")
    print("|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|")
    for s, f, secs, hc, hps, fd, nf in rows:
        pm = lambda sp: hc.get(sp, 0) / secs * 60.0
        print(f"| {s} | {f['spawn']} | {(f['t0'] - start[s]) / 1000:.0f} | {secs:.0f} | {f['how']} | {nf} | {fd} | {hps / 1000:.1f}k | "
              f"{pm(1064):.1f} | {pm(77472):.1f} | {pm(8004):.1f} | {pm(188443):.1f} | {pm(61295):.1f} | {hc.get(5394, 0)} | {hc.get(108280, 0)} | {hc.get(98008, 0)} |")
        out["parties"].append({"party": s, "spawn": f["spawn"], "length_s": secs, "end": f["how"], "feasts": nf, "feast_deaths": fd,
                               "healer_eff_per_s": hps, "healer_casts": {str(k): v for k, v in hc.items()}})
    if rows:
        secs_all = [r[2] for r in rows]
        pm_med = lambda sp: med([r[3].get(sp, 0) / r[2] * 60.0 for r in rows])
        print(f"| median | | | {med(secs_all):.0f} | {sum(1 for r in rows if r[1]['how'] == 'wipe')} wipes | {sum(r[6] for r in rows)} | "
              f"{sum(r[5] for r in rows)} | {med([r[4] for r in rows]) / 1000:.1f}k | {pm_med(1064):.1f} | {pm_med(77472):.1f} | {pm_med(8004):.1f} | "
              f"{pm_med(188443):.1f} | {pm_med(61295):.1f} | | | |")
    print()
    print("## Per Feast of Misery: measured against projected per tick (member medians), defensives, healer casts, deaths")
    print()
    print("| party | at s | ticks | measured /tick | measured Feast /member | projected at cast bar /member (hits) | projected from aura /tick | defensives | healer casts | deaths |")
    print("|---|---|---|---|---|---|---|---|---|---|")
    ratio_bar, ratio_aura, ratio_total = [], [], []
    for s, at, measured, paura, bar, defs, hcasts, deaths in feast_rows:
        meas = [v for vals in measured.values() for v in vals if v > 0]
        mmed = med(meas)
        bar_ticks = [tot / max(1.0, hits) for tot, hits in bar.values()]
        bmed = med(bar_ticks)
        amed = med([v for vals in paura.values() for v in vals])
        if meas and bar_ticks:
            ratio_bar.append(bmed / mmed)
        if meas and paura:
            ratio_aura.append(amed / mmed)
        mtotal = med([sum(vals) for vals in measured.values() if sum(vals) > 0])
        btotal = med([t for t, h in bar.values()])
        if meas and bar:
            ratio_total.append(btotal / mtotal)
        bar_txt = f"{btotal / 1000:.0f}k ({med([h for t, h in bar.values()]):.1f})" if bar else "-"
        print(f"| {s} | {at:.0f} | {len(meas)} | {mmed / 1000:.0f}k | {mtotal / 1000:.0f}k | {bar_txt} | "
              f"{(f'{amed / 1000:.0f}k') if paura else '-'} | {', '.join(f'{k} {v}' for k, v in sorted(defs.items())) or '-'} | "
              f"{', '.join(f'{k} {v}' for k, v in sorted(hcasts.items(), key=lambda kv: -kv[1]))} | {deaths} |")
        out["feasts"].append({"party": s, "at_s": at, "measured_median": mmed if meas else None, "ticks": len(meas),
                              "bar_per_tick": bmed if bar else None, "aura_per_tick": amed if paura else None,
                              "defensives": defs, "healer_casts": hcasts, "deaths": deaths})
    print()
    print(f"Feasts {len(feast_rows)}; projected/measured, median: cast bar Feast total a member {med(ratio_total):.2f} (n {len(ratio_total)}), "
          f"cast bar per tick {med(ratio_bar):.2f}, "
          f"aura {med(ratio_aura):.2f} (n {len(ratio_aura)}); deaths to 1238725 in Feast windows {sum(r[7] for r in feast_rows)}; "
          f"defensives per Feast {sum(sum(r[5].values()) for r in feast_rows) / max(1, len(feast_rows)):.2f}")
    print()
    print("## Defensives per Feast of Misery (cast from 1 s before the cast to 7 s after it)")
    print()
    print("| spell | per Feast |")
    print("|---|---|")
    for k, v in sorted(defs_total.items(), key=lambda kv: -kv[1]):
        print(f"| {k} | {v / max(1, len(feast_rows)):.2f} |")
    print()
    print("## Killing blows on the party in its first Spirit of Hunger fight (Combat.damage.taken killed)")
    print()
    print("| source | spell | deaths |")
    print("|---|---|---|")
    for (src, sp), v in sorted(killers.items(), key=lambda kv: -kv[1]):
        print(f"| {src} | {sp} | {v} |")
    if "--json" in sys.argv:
        print(json.dumps(out, default=str))


if __name__ == "__main__":
    main()
