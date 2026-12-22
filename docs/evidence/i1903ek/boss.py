#!/usr/bin/env python3
"""Damage per boss of the Den of Nalorakk: the reference's players and our bots, ability by ability.

  boss.py ref REF BOSS                     every player of a stored mplus-ref run (id) on the boss
  boss.py cmp BOSS LEVEL DB:RUN[,RUN] ...  each of our five specs against reference 26582959 (time-matched)
  boss.py one BOSS LEVEL DB:RUN[,RUN] ...  the same against the reference's seconds with the boss as the party's only target,
                                           all three bosses pooled (the reference pulls trash into each boss)

BOSS = hoard | sentinel | nalorakk. Damage = health removed plus absorbed on hostile creatures, pets on the owner.
Ours: one player's window is its pull start to its first death or the pull's end. Time-matched reference: for each of our
windows of T seconds the reference player's damage in the first T seconds of the same boss, summed over the windows, so both
sides hold the same share of opener cooldowns. Run with: uv run --with 'click>=8.5,<9' python boss.py ...
"""
import collections, importlib.machinery, importlib.util, json, sys
from pathlib import Path

ROOT = Path("/home/accoleon/wowmidnight")
l = importlib.machinery.SourceFileLoader("mc", str(ROOT / "tools/mplus-compare/mplus-compare"))
mc = importlib.util.module_from_spec(importlib.util.spec_from_loader("mc", l)); l.exec_module(mc)
ENC = {"hoard": 3207, "sentinel": 3208, "nalorakk": 3209}
cache = mc.WclCache(mc.runtime_root() / "cache" / "warcraftlogs")


def load_ref(rid, boss):
    ref = mc.resolve_ref(rid, cache)
    p = next(p for p in ref.record["pulls"] if p.get("wow_encounter_id") == ENC[boss])
    lo, hi = p["fight_start_s"], p["fight_end_s"]
    dmg = mc.ref_player_damage(ref, lo, hi)
    cast = mc.ref_player_casts(ref, lo, hi, 100)
    act, ab = ref.master()
    out = {}
    for a, pl in ref.players().items():
        out[pl["spec"]] = dict(
            dmg=[(t - lo, s, amt, pet, crit, act[int(tg.split(".")[0])]["name"]) for t, s, amt, pet, crit, tg in dmg.get(a, [])],
            cast=[(t - lo, s) for t, s, _, _ in cast.get(a, [])])
    return ref, hi - lo, out, ab


def boss_only(rid):
    """The reference's 5 s stretches in which nobody of the party damaged anything but the boss, the three bosses pooled:
    {spec: (dmg, cast)}, seconds."""
    nm = {"hoard": "The Hoardmonger", "sentinel": "Sentinel of Winter", "nalorakk": "Nalorakk"}
    out, T, names = collections.defaultdict(lambda: ([], [])), 0, {}
    for b in nm:
        ref, RT, pl, ab = load_ref(rid, b); names.update(ab)
        bad = {int(d[0] // 5) for x in pl.values() for d in x["dmg"] if d[5] != nm[b]}
        ok = {i for i in range(int(RT // 5)) if i not in bad}
        T += 5 * len(ok)
        for s, x in pl.items():
            out[s][0].extend(d for d in x["dmg"] if int(d[0] // 5) in ok)
            out[s][1].extend(c for c in x["cast"] if int(c[0] // 5) in ok)
    return out, T, names


def table(d, c, T, names, scale=1.0):
    r = collections.defaultdict(lambda: [0, 0, 0, 0])   # amount hits crits casts
    for t, s, a, pet, cr, tg in d:
        x = r[names(s) + (" (pet)" if pet else "")]
        x[0] += a; x[1] += 1; x[2] += bool(cr)
    for t, s in c:
        r[names(s)][3] += 1
    return {k: dict(dps=v[0] / T, hpm=v[1] / T * 60, hit=v[0] / v[1] if v[1] else 0, crit=100 * v[2] / v[1] if v[1] else 0,
                    cpm=v[3] / T * 60) for k, v in r.items()}


def ours(boss, level, specs):
    """[(spec, T, dmg, cast, party, dur, result, died)]"""
    out = []
    for sp in specs:
        o = mc.Ours(sp)
        runs = o.runs or {r for (r,) in o.q("select run_id from run")}
        for run in sorted(runs):
            lv = {json.loads(p).get("instance_id"): json.loads(p).get("level") for (p,) in o.q(
                "select payload from event where run_id=? and subsystem='Group' and feature='run' and type='keystone'", run)}
            for e, inst, a, b, res in o.q("select id,instance_id,opened_ms,ended_ms,result from encounter where run_id=? and "
                                          "encounter_id=? order by id", run, ENC[boss]):
                if level and lv.get(inst) != level:
                    continue
                for g, name, spec in o.q("select guid,name,spec from encounter_player where encounter=?", e):
                    dt = o.q("select min(t_ms) from encounter_death where encounter=? and guid=?", e, g)[0][0]
                    dt = dt - a if dt is not None else None
                    hi = min(b, a + dt if dt is not None else b)
                    if hi - a < 8000:
                        continue
                    P = type("P", (), dict(db=o, run=run))()
                    d = [((t - a) / 1000, x.get("spell") or 0, x.get("amount") or 0, x.get("source_entry") or 0, x.get("crit"),
                          x.get("target")) for t, _, x in o.rows([g], "damage", "done", a, hi, run) if x.get("target_entry")]
                    c = [((t - a) / 1000, s) for t, s, src, _ in mc.our_casts(P, g, a, hi)]
                    out.append((mc.SPEC_NAMES.get(spec), (hi - a) / 1000, d, c, f"{o.label}:{run}:{name}", (b - a) / 1000, res, dt))
    return out


def main():
    names = lambda ab: (lambda s: ab.get(s) or SP.name(s))
    global SP
    SP = mc.Spells(db2=True)
    if sys.argv[1] == "ref":
        ref, T, pl, ab = load_ref(sys.argv[2], sys.argv[3])
        SP.names.update(ab)
        print(f"# {sys.argv[2]} +{ref.record['mythic_level']} {sys.argv[3]} kill {T:.0f} s")
        tot = 0
        for spec, x in pl.items():
            by = collections.Counter()
            for t, s, a, pet, cr, tg in x["dmg"]:
                by[tg] += a
            s_ = sum(by.values()); tot += s_
            sec = len({int(d[0]) for d in x["dmg"]})
            print(f"\n## {spec}: {s_ / T / 1e3:.0f}k/s; seconds with damage {100 * sec / T:.0f}%; " +
                  ", ".join(f"{k} {v / T / 1e3:.0f}k/s" for k, v in by.most_common(5)))
            tb = table(x["dmg"], x["cast"], T, SP.name)
            print(f"{'ability':34s} {'k/s':>6s} {'cast/m':>6s} {'hit/m':>6s} {'k/hit':>7s} {'crit':>4s}")
            for k, v in sorted(tb.items(), key=lambda q: -q[1]["dps"]):
                if v["dps"] > 500 or v["cpm"] > 0.3:
                    print(f"{k[:34]:34s} {v['dps'] / 1e3:6.1f} {v['cpm']:6.1f} {v['hpm']:6.1f} {v['hit'] / 1e3:7.1f} {v['crit']:4.0f}")
        print(f"\nparty {tot / T / 1e3:.0f}k/s, total {tot / 1e6:.0f}M")
        return
    boss, level, specs = sys.argv[2], int(sys.argv[3]), sys.argv[4:]
    ref, RT, pl, ab = load_ref("26582959", boss)
    SP.names.update(ab)
    one = sys.argv[1] == "one"
    if one:
        bo, BT, ab = boss_only("26582959"); SP.names.update(ab)
        print(f"reference: {BT} s with the boss as the only target")
    O = ours(boss, level, specs)
    print(f"# {boss} +{level} ours {' '.join(specs)} against 26582959 (kill {RT:.0f} s)")
    for spec in pl:
        w = [x for x in O if x[0] == spec]
        if not w:
            print(spec, "none"); continue
        T = sum(x[1] for x in w)
        d = [y for x in w for y in x[2]]; c = [y for x in w for y in x[3]]
        rd, rc = [], []
        for x in w:
            rd += [y for y in pl[spec]["dmg"] if y[0] <= x[1]]
            rc += [y for y in pl[spec]["cast"] if y[0] <= x[1]]
        if one:
            k = T / BT
            rd = [(y[0], y[1], y[2] * k, *y[3:]) for y in bo[spec][0]]; rc = bo[spec][1]
        o, r = table(d, c, T, SP.name), table(rd, rc, T, SP.name)
        if one:
            for v in r.values():
                v["hpm"] *= k; v["cpm"] *= k; v["hit"] /= k
        S = lambda q: sum(y[2] for y in q) / T / 1e3
        full = sum(y[2] for y in pl[spec]["dmg"]) / RT / 1e3
        by = collections.Counter(); byr = collections.Counter()
        for y in d: by[y[5]] += y[2]
        for y in rd: byr[y[5]] += y[2]
        sec = sum(len({int(y[0]) for y in x[2]}) for x in w)
        rsec = sum(len({int(y[0]) for y in pl[spec]["dmg"] if y[0] <= x[1]}) for x in w)
        med = sorted(x[1] for x in w)[len(w) // 2]
        print(f"\n## {spec}: ours {S(d):.0f}k/s, reference {S(rd):.0f}k/s over the same seconds ({full:.0f}k/s whole kill), ratio "
              f"{S(d) / S(rd):.2f}; {len(w)} windows, median {med:.0f} s, {sum(x[7] is not None for x in w)} ended by death; "
              f"seconds with damage ours {100 * sec / T:.0f}% reference {100 * rsec / T:.0f}%")
        print("targets ours: " + ", ".join(f"{k} {v / T / 1e3:.0f}k/s" for k, v in by.most_common(4)) +
              " | reference: " + ", ".join(f"{k} {v / T / 1e3:.0f}k/s" for k, v in byr.most_common(4)))
        print(f"{'ability':32s} {'lost':>6s} | {'k/s':>6s} {'cast/m':>6s} {'hit/m':>6s} {'k/hit':>7s} {'crit':>4s} | {'ours':>6s} {'cast/m':>6s} {'hit/m':>6s} {'k/hit':>7s} {'crit':>4s}")
        z = dict(dps=0, hpm=0, hit=0, crit=0, cpm=0)
        for k in sorted(set(o) | set(r), key=lambda k: -(r.get(k, z)["dps"] - o.get(k, z)["dps"])):
            a, b = r.get(k, z), o.get(k, z)
            if max(a["dps"], b["dps"]) < 700 and max(a["cpm"], b["cpm"]) < 0.4:
                continue
            print(f"{k[:32]:32s} {(a['dps'] - b['dps']) / 1e3:6.1f} | {a['dps'] / 1e3:6.1f} {a['cpm']:6.1f} {a['hpm']:6.1f} {a['hit'] / 1e3:7.1f} {a['crit']:4.0f} | "
                  f"{b['dps'] / 1e3:6.1f} {b['cpm']:6.1f} {b['hpm']:6.1f} {b['hit'] / 1e3:7.1f} {b['crit']:4.0f}")


if __name__ == "__main__":
    main()
