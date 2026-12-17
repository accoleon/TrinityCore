#!/usr/bin/env python3
"""Den of Nalorakk Normal all-bot runs against a Mythic+ trash reference (wcl_trash.py's json), scaled to Normal.

Scaling (one formula, every number from the DB2 and the logs):
  f(entry)      = H_normal(entry) / H_keyed(entry)
  H_normal      = ExpectedStat(level 90).CreatureHealth x prod(ContentTuningXExpected mods of Normal's ContentTuning 3906)
                  x class mod x creature_template_difficulty.HealthModifier
  H_keyed       = the reference log's largest maxHitPoints of the entry (the keyed health the run met)
  D_ref'(e)     = D_ref(e) x f(e)                                   damage by target scaled to Normal
  T_ref'        = T_ref x (sum_e D_ref'(e) / sum_e D_ref(e)) x (DPS_ref / DPS_ours)
                  the pull's time scaled by its damage-weighted health factor and by the two groups' trash damage per second
  DPS_ref       = the reference's damage on trash enemies / the summed trash pull times (first hit to last death)
  DPS_ours      = the party's damage on trash enemies / its summed pack times (first hit to last death), per party

Pairing: each of our kills of a spawned creature is paired one to one with the nearest still-free reference enemy of the same
entry (shortest distances first; reference position: the target position of its first damage event, Warcraft Logs x = -game
Y x 100, y = game X x 100; ours: the creature spawn row). A reference enemy belongs to the pull where it died, else to the pull
of its first hit; boss pulls (encounterID) and boss entries are left out. Only pairs are compared, so a pack the reference
chained and one our route pulls alone compare the same enemies; a pair whose reference enemy did not die is left out. Per reference trash pull P and party, over P's pairs:
  damage    per entry, ours against D_ref' = sum D_ref(e) x f(e) (ratio ours / scaled)
  time      T_ref' = T_ref(P) x s_ref x f_w x DPS_ref / DPS_ours, with T_ref(P) the pull's first hit to last death, s_ref the
            pairs' share of the reference's damage in P and f_w the pairs' damage-weighted f; ours = sum over our packs holding
            a pair of (pack first hit to last death) x (the pairs' share of our damage in that pack)
  order     Spearman rank correlation of the pairs' death order, ours against the reference
  alive     per pair, our death on the pull's combat clock (our packs summed in order) against the reference's death after
            P's first hit x f_w x DPS_ref / DPS_ours; a pair past 1.33 of it is alive too long
            (route when our pack holding it was first hit after that time, else pack; a pack pair whose own first hit is
            already past that time was reached late inside the pull, the last summary line)
  left      creatures our party damaged in a pack and that never died (per entry)
Band 0.75-1.33.

Usage: den_ref.py <bots-events.sqlite> <since epoch ms> <ref.json> <spawns.tsv> [--json OUT]"""
import json, math, sqlite3, statistics, sys

LO, HI = 0.75, 1.33
db = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True)
since = int(sys.argv[2])
ref = json.load(open(sys.argv[3]))
spawn_pos = {}
for line in open(sys.argv[4]):
    a = line.split("\t")
    if a[0].isdigit():
        spawn_pos[int(a[0])] = (float(a[2]), float(a[3]))
out_json = sys.argv[sys.argv.index("--json") + 1] if "--json" in sys.argv else None

# ---------------------------------------------------------------- scaling
EXPECTED_90 = 141482.015625                  # ExpectedStat 475 (level 90, ExpansionID -2) CreatureHealth
NORMAL_CT = 1.100000023841858 * 1.5          # ContentTuning 3906: ExpectedStatMod 12 (1.1) and 431 (1.5)
MPLUS_CT = 1.8370000123977661 * 1.100000023841858 * 1.6160000562667847 * 1.25 * 1.0800000429153442 * 1.0399999618530273
# ContentTuning 1279 (MapDifficulty 5837, DifficultyID 8) mods for the active season: 280, 424, 448, 473, 474, 476
CLASS_MOD = {1: 1.0, 2: 1.0, 4: 1.0, 8: 0.800000011920929}   # ExpectedStatMod 4, 2, 3, 1 by unit_class
HEALTH_MOD = {  # creature_template_difficulty.HealthModifier (DifficultyID 0, the only row), creature_template.unit_class
    241808: (5.75, 1), 241809: (1.2, 1), 241812: (35, 4), 241813: (5, 1), 241814: (4.5, 2), 241816: (4.5, 1),
    241869: (10, 1), 241872: (5.5, 2), 241874: (4.3, 1), 241876: (4.75, 1), 241911: (4.5, 1), 244759: (1.25, 2),
    244889: (12, 2), 245139: (4.5, 2), 245143: (5, 1), 245145: (4.75, 1), 245146: (8.5, 1), 245190: (4, 1),
    245567: (0.65, 1), 245752: (4.5, 1), 245855: (7.5, 1), 246591: (0.25, 1), 248666: (0.01, 1), 250478: (5, 2),
    272074: (0.1, 1)}
BOSSES = {241812, 244100, 246404}


def h_normal(entry):
    hm, cls = HEALTH_MOD.get(entry, (None, 1))
    return None if hm is None else EXPECTED_90 * NORMAL_CT * CLASS_MOD.get(cls, 1.0) * hm


keyed = {}
for p in ref["pulls"]:
    for e in p["enemies"]:
        keyed[e["entry"]] = max(keyed.get(e["entry"], 0), e["maxhp"] or 0)
names = {e["entry"]: e["name"] for p in ref["pulls"] for e in p["enemies"]}


def factor(entry):
    hn, hk = h_normal(entry), keyed.get(entry)
    return hn / hk if hn and hk else None


# ---------------------------------------------------------------- the reference's trash pulls
inst_home = {}   # (actor, instance) -> pull id
for p in ref["pulls"]:
    for e in p["enemies"]:
        k = (e["actor"], e["instance"])
        if e["death_s"] is not None:
            inst_home[k] = p["id"]
for p in ref["pulls"]:
    for e in p["enemies"]:
        inst_home.setdefault((e["actor"], e["instance"]), p["id"])
rpulls = {}
for p in ref["pulls"]:
    if p["boss"]:
        continue
    own = [e for e in p["enemies"] if inst_home[(e["actor"], e["instance"])] == p["id"] and e["entry"] not in BOSSES]
    if not own:
        continue
    starts = [e["first_hit_s"] for e in own if e["first_hit_s"] is not None]
    t0 = min(starts) if starts else 0.0
    deaths = [e["death_s"] for e in own if e["death_s"] is not None]
    rpulls[p["id"]] = dict(id=p["id"], name=p["name"], enemies=own, t0=t0, dur=(max(deaths) - t0) if deaths else 0.0)
ref_trash_dmg = sum(e["damage"] for p in rpulls.values() for e in p["enemies"])
ref_trash_time = sum(p["dur"] for p in rpulls.values())
dps_ref = ref_trash_dmg / ref_trash_time
ref_points = [(e["entry"], e["y"] / 100.0, -e["x"] / 100.0, pid, e)
              for pid, p in rpulls.items() for e in p["enemies"] if e["x"] is not None]
# Warcraft Logs x = -game Y x 100, y = game X x 100


def nearest_pull(entry, x, y):
    best = None
    for ent, gx, gy, pid, _ in ref_points:
        if entry is not None and ent != entry:
            continue
        d = math.hypot(gx - x, gy - y)
        if best is None or d < best[0]:
            best = (d, pid)
    if best is None:   # no reference enemy of the entry: the nearest of any entry
        for ent, gx, gy, pid, _ in ref_points:
            d = math.hypot(gx - x, gy - y)
            if best is None or d < best[0]:
                best = (d, pid)
    return best


# ---------------------------------------------------------------- ours
bot_name = dict(db.execute("select guid, name from bot"))
PARTY = ("Vorgufen", "Baehelk", "Flodim", "Brachorhou", "Kriadrar")


def suffix_of(name):
    for base in PARTY:
        if name.startswith(base) and len(name) == len(base) + 1:
            return name[-1]
    return None


ev = db.execute("select t, guid, feature, type, payload from event where t >= ? and ((subsystem='Group' and feature in "
                "('pull','controller','run')) or (subsystem='Combat' and feature='damage' and type='done')) order by t",
                (since,)).fetchall()
packs, open_ = [], {}
dmg_by_guid, first_by_guid = {}, {}
for t, guid, feat, typ, payload in ev:
    s = suffix_of(bot_name.get(guid, ""))
    if not s:
        continue
    p = json.loads(payload)
    if feat == "pull" and typ == "pull":
        if p.get("result") == "pulling":
            open_[s] = dict(party=s, start=t, entry=p.get("entry"), name=p.get("name"), pull_n=p.get("pull_n"), kills=[],
                            tx=p.get("target_x"), ty=p.get("target_y"), guids=set())
        elif p.get("result") == "cleared" and s in open_:
            pk = open_.pop(s)
            pk.update(end=t, deaths=p.get("deaths") or 0)
            packs.append(pk)
    elif feat == "pull" and typ == "kill" and s in open_:
        k = open_[s]["kills"]
        same = [x for x in k if x["guid"] == p.get("guid")]
        if same:   # the killing blow's damage row came first: the kill row adds the spawn
            same[0]["spawn"] = same[0]["spawn"] or p.get("spawn_id") or 0
        else:
            k.append(dict(guid=p.get("guid"), entry=p.get("entry"), spawn=p.get("spawn_id") or 0, t=t))
    elif feat == "damage":
        g = p.get("target_guid")
        key = (s, g)
        dmg_by_guid[key] = dmg_by_guid.get(key, 0) + (p.get("amount") or 0)
        first_by_guid.setdefault(key, t)
        if s in open_:
            open_[s]["guids"].add(g)
            # a killing blow on a creature the pull does not book (a summon: totem, tomb, effigy) is a kill of the pack
            if p.get("killed") and g and g.startswith("Creature") and not any(x["guid"] == g for x in open_[s]["kills"]):
                open_[s]["kills"].append(dict(guid=g, entry=p.get("target_entry"), spawn=0, t=t))

results = {}
for s in sorted({pk["party"] for pk in packs}):
    mine = [pk for pk in packs if pk["party"] == s and pk["kills"] and not any(k["entry"] in BOSSES for k in pk["kills"])]
    killed = {k["guid"] for pk in mine for k in pk["kills"]}
    cand = []
    for pk in mine:
        hits = [first_by_guid[(s, g)] for g in pk["guids"] if (s, g) in first_by_guid and first_by_guid[(s, g)] >= pk["start"]]
        pk["first"] = min(hits) if hits else pk["start"]
        pk["last"] = max(k["t"] for k in pk["kills"])
        pk["dur"] = max(pk["last"] - pk["first"], 0) / 1000.0
        pk["dmg"] = sum(dmg_by_guid.get((s, g), 0) for g in pk["guids"])
        for k in pk["kills"]:
            k["damage"] = dmg_by_guid.get((s, k["guid"]), 0)
            k["pack"] = pk
            if k["spawn"] and k["spawn"] in spawn_pos:
                x, y = spawn_pos[k["spawn"]]
                for i, (ent, gx, gy, pid, re) in enumerate(ref_points):
                    if ent == k["entry"]:
                        cand.append((math.hypot(gx - x, gy - y), id(k), i, k, pid, re))
    used, done, pairs = set(), set(), []
    for d, kid, i, k, pid, re in sorted(cand, key=lambda c: c[0]):
        if kid in done or i in used:
            continue
        used.add(i); done.add(kid)
        pairs.append(dict(k=k, r=re, pull=pid, yd=d))
    left = {}
    for pk in mine:
        for g in pk["guids"]:
            if g and g.startswith("Creature") and g not in killed:
                ent = int(g.split("-")[5])
                left[ent] = left.get(ent, 0) + 1
    dps_ours = sum(pk["dmg"] for pk in mine) / max(sum(pk["dur"] for pk in mine), 1e-9)
    results[s] = dict(packs=mine, dps=dps_ours, pairs=pairs, left=left,
                      unpaired=[k for pk in mine for k in pk["kills"] if id(k) not in done])

def verdict(r):
    if r is None:
        return "n/a"
    return "pass" if LO <= r <= HI else ("low" if r < LO else "high")


def ratio(a, b):
    return a / b if a is not None and b else None


print(f"Reference {ref['report']}#{ref['fight']}: Mythic+ keystone {ref['keystone']}, affixes {ref['affixes']}, "
      f"timed (+{ref['keystone_bonus']}), {ref['duration_s']:.0f} s, rank {ref['rank_in_keystone']} of the keystone-{ref['keystone']} dps ranking")
print(f"  trash pulls {len(rpulls)}; trash damage {ref_trash_dmg/1e6:.1f} M over {ref_trash_time:.1f} s; DPS_ref {dps_ref/1e3:.1f} k/s")
for s, r in results.items():
    print(f"  party {s}: packs {len(r['packs'])}, DPS_ours {r['dps']/1e3:.1f} k/s, DPS_ref/DPS_ours {dps_ref/r['dps']:.2f}")
print()
print("Scaling per entry: H_normal = 141482.0 x 1.65 x class mod x HealthModifier; H_keyed = reference max health; "
      "implied key multiplier = H_keyed / (141482.0 x 4.5847 x class mod x HealthModifier)")
print(f"{'entry':>7s} {'name':26s} {'HM':>6s} {'H_normal':>10s} {'H_keyed':>10s} {'f':>7s} {'key x':>6s}")
scal = {}
for e in sorted(keyed):
    hn, hk = h_normal(e), keyed[e]
    hm, cls = HEALTH_MOD.get(e, (None, 1))
    m0 = EXPECTED_90 * MPLUS_CT * CLASS_MOD.get(cls, 1.0) * hm if hm else None
    scal[e] = dict(name=names[e], hm=hm, h_normal=hn, h_keyed=hk, f=factor(e), key_mult=hk / m0 if m0 and hk else None)
    print(f"{e:7d} {names[e][:26]:26s} {hm if hm else 0:6.2f} {hn or 0:10.0f} {hk:10.0f} {factor(e) or 0:7.4f} "
          f"{(hk / m0) if m0 and hk else 0:6.3f}")
print()

def spearman(xs, ys):
    n = len(xs)
    if n < 3:
        return None
    rx = {v: i for i, v in enumerate(sorted(range(n), key=lambda i: xs[i]))}
    ry = {v: i for i, v in enumerate(sorted(range(n), key=lambda i: ys[i]))}
    return 1 - 6 * sum((rx[i] - ry[i]) ** 2 for i in range(n)) / (n * (n * n - 1))


rows, replay_rows = [], []
for pid, rp in sorted(rpulls.items()):
    d_ref_all = sum(e["damage"] for e in rp["enemies"])
    for s, res in results.items():
        # pairs whose reference enemy died: an enemy the reference left alive has no kill to compare
        pp = [q for q in res["pairs"] if q["pull"] == pid and q["r"]["death_s"] is not None]
        if not pp:
            continue
        d_ref_m = sum(q["r"]["damage"] for q in pp)
        f_w = sum(q["r"]["damage"] * (factor(q["r"]["entry"]) or 0) for q in pp) / d_ref_m if d_ref_m else 0
        s_ref = d_ref_m / d_ref_all if d_ref_all else 0
        t_scale = f_w * dps_ref / res["dps"]
        t_ref_s = rp["dur"] * s_ref * t_scale
        pk_ids = []
        for q in pp:
            if id(q["k"]["pack"]) not in pk_ids:
                pk_ids.append(id(q["k"]["pack"]))
        packs_p = sorted({id(q["k"]["pack"]): q["k"]["pack"] for q in pp}.values(), key=lambda q: q["first"])
        t_ours, clock, at, engaged, hit_at = 0.0, 0.0, {}, {}, {}
        for pk in packs_p:
            m = [q for q in pp if q["k"]["pack"] is pk]
            dm = sum(q["k"]["damage"] for q in m)
            t_ours += pk["dur"] * (dm / pk["dmg"] if pk["dmg"] else 0)
            for q in m:
                at[id(q["k"])] = clock + max(q["k"]["t"] - pk["first"], 0) / 1000.0
                engaged[id(q["k"])] = clock
                hit_at[id(q["k"])] = clock + max(first_by_guid.get((s, q["k"]["guid"]), pk["first"]) - pk["first"], 0) / 1000.0
            clock += pk["dur"]
        ents = {}
        for q in pp:
            e = q["r"]["entry"]
            x = ents.setdefault(e, dict(name=names.get(e, str(e)), n=0, ours=0, ref=0.0, ref_s=0.0))
            x["n"] += 1
            x["ours"] += q["k"]["damage"]
            x["ref"] += q["r"]["damage"]
            x["ref_s"] += q["r"]["damage"] * (factor(e) or 0)
        for x in ents.values():
            x["ratio"] = ratio(x["ours"], x["ref_s"])
        dead = [q for q in pp if q["r"]["death_s"] is not None]
        rho = spearman([q["r"]["death_s"] for q in dead], [at[id(q["k"])] for q in dead])
        alive = []
        for q in dead:
            ref_at = (q["r"]["death_s"] - rp["t0"]) * t_scale
            late = at[id(q["k"])] > HI * ref_at + 1.0
            replay_rows.append((q, engaged[id(q["k"])], HI * ref_at + 1.0, at[id(q["k"])]))
            # route: our pack holding it was first hit after the latest allowed death (the reference chained it into an
            # earlier pull than our route reaches it); pack: it was in a pack under way in time and died late in it
            alive.append(dict(entry=q["r"]["entry"], spawn=q["k"]["spawn"], ours=at[id(q["k"])], ref_s=ref_at, late=late, pack_start=engaged[id(q["k"])],
                              first_hit=hit_at[id(q["k"])], hit_late=late and hit_at[id(q["k"])] > HI * ref_at + 1.0,
                              cause=None if not late else ("route" if engaged[id(q["k"])] > HI * ref_at + 1.0 else "pack")))
        rows.append(dict(pull=pid, name=rp["name"], party=s, pairs=len(pp), ref_enemies=len(rp["enemies"]),
                         ref_dur=rp["dur"], s_ref=s_ref, f_w=f_w, t_scale=t_scale, ref_dur_scaled=t_ref_s, ours_dur=t_ours,
                         packs=[pk["pull_n"] for pk in packs_p], time_ratio=ratio(t_ours, t_ref_s), rho=rho, entries=ents,
                         alive=alive))

print("Per reference trash pull and party, over the paired enemies: time against T_ref', damage by target against D_ref' (M), "
      "kill-order rank correlation, pairs alive past 1.33 of the scaled reference death")
for row in rows:
    late = sum(a["late"] for a in row["alive"])
    print(f"pull {row['pull']:2d} {row['name'][:22]:22s} party {row['party']}: pairs {row['pairs']:2d}/{row['ref_enemies']:<2d} packs {len(row['packs']):2d}  "
          f"ours {row['ours_dur']:5.1f} s  ref {row['ref_dur']:5.1f} x share {row['s_ref']:.2f} x {row['t_scale']:.3f} = {row['ref_dur_scaled']:5.1f} s  "
          f"ratio {row['time_ratio'] or 0:4.2f} {verdict(row['time_ratio']):4s}  order rho {row['rho'] if row['rho'] is None else round(row['rho'], 2)}  "
          f"late {late}/{len(row['alive'])}")
    for e, x in sorted(row["entries"].items()):
        print(f"    {e:7d} {x['name'][:24]:24s} n {x['n']:2d}  ours {x['ours']/1e6:6.2f}  ref {x['ref']/1e6:6.2f} x f = {x['ref_s']/1e6:6.2f}  "
              f"ratio {x['ratio'] or 0:4.2f} {verdict(x['ratio'])}")
    for a in row["alive"]:
        if a["late"]:
            print(f"      late ({a['cause']}): {a['entry']} {names.get(a['entry'], '')} died {a['ours']:.1f} s against {a['ref_s']:.1f} s "
                  f"(its pack first hit at {a['pack_start']:.1f} s, itself first hit at {a['first_hit']:.1f} s; spawn {a['spawn']})")
print()
for s, res in results.items():
    up = {}
    for k in res["unpaired"]:
        up[k["entry"]] = up.get(k["entry"], 0) + 1
    print(f"party {s}: pairs {len(res['pairs'])}, our kills unpaired {len(res['unpaired'])} "
          f"({', '.join(f'{e} {names.get(e, e)} x{n}' for e, n in sorted(up.items()))})")
    print(f"party {s}: creatures damaged in a pack and never killed: "
          f"{', '.join(f'{e} {names.get(e, e)} x{n}' for e, n in sorted(res['left'].items())) or 'none'}")
print()
print("Kill order inside our packs: per pack of 2+ paired enemies that the reference killed, the share of enemy pairs our party "
      "killed in the reference's order (concordant), and the first kill against the reference's first kill among them")
conc_all = disc_all = first_same = first_n = 0
for s, res in results.items():
    byp = {}
    for q in res["pairs"]:
        if q["r"]["death_s"] is not None:
            byp.setdefault(id(q["k"]["pack"]), []).append(q)
    conc = disc = fs = fn = 0
    for qs in byp.values():
        if len(qs) < 2:
            continue
        for i in range(len(qs)):
            for j in range(i + 1, len(qs)):
                a, b = qs[i], qs[j]
                if a["r"]["entry"] == b["r"]["entry"]:
                    continue
                o = (a["k"]["t"] - b["k"]["t"]) * (a["r"]["death_s"] - b["r"]["death_s"])
                if o > 0:
                    conc += 1
                elif o < 0:
                    disc += 1
        ents = {q["r"]["entry"] for q in qs}
        if len(ents) > 1:
            fn += 1
            fs += min(qs, key=lambda q: q["k"]["t"])["r"]["entry"] == min(qs, key=lambda q: q["r"]["death_s"])["r"]["entry"]
    print(f"  party {s}: entry pairs concordant {conc}, discordant {disc} ({100.0*conc/max(conc+disc,1):.0f}% concordant); "
          f"packs of 2+ entries {fn}, first kill the reference's first entry {fs}")
    res.update(concordant=conc, discordant=disc, first_same=fs, first_n=fn)
print()
print("Replay of a lowest-health-first kill order (offline): in each of our packs, every enemy killed in ascending Normal "
      "health at the pack's measured damage per second (its damage over its first-hit-to-last-death time); a pair's death "
      "= its pack's first hit on the pull clock + the summed health of the enemies before it and its own / that rate")
was = now = fixed = broke = 0
for q, start, limit, ours in replay_rows:
    pk = q["k"]["pack"]
    rate = pk["dmg"] / pk["dur"] if pk["dur"] else 0
    if not rate:
        continue
    hs = sorted((h_normal(k["entry"]) or k["damage"], k["t"], id(k)) for k in pk["kills"])
    acc = 0.0
    for h, _, kid in hs:
        acc += h
        if kid == id(q["k"]):
            break
    t_new = start + acc / rate
    a, b = ours > limit, t_new > limit
    was += a; now += b; fixed += a and not b; broke += b and not a
print(f"  pairs late as measured {was}, late under the replay {now} (fixed {fixed}, newly late {broke})")
tr = [r["time_ratio"] for r in rows if r["time_ratio"] is not None]
dr = [x["ratio"] for r in rows for x in r["entries"].values() if x["ratio"] is not None]
rh = [r["rho"] for r in rows if r["rho"] is not None]
al = [a for r in rows for a in r["alive"]]
print(f"time ratios: {len(tr)} pull-party rows, median {statistics.median(tr):.2f}, in band {sum(LO <= q <= HI for q in tr)}/{len(tr)}, "
      f"range {min(tr):.2f}-{max(tr):.2f}")
print(f"damage-by-target ratios: {len(dr)} pull-party-entry rows, median {statistics.median(dr):.2f}, in band "
      f"{sum(LO <= q <= HI for q in dr)}/{len(dr)}, range {min(dr):.2f}-{max(dr):.2f}")
print(f"kill-order rank correlation: {len(rh)} rows, median {statistics.median(rh):.2f}, range {min(rh):.2f}-{max(rh):.2f}")
print(f"pairs dead later than 1.33 x the scaled reference death (+1 s): {sum(a['late'] for a in al)}/{len(al)}; its pack first hit "
      f"already past that time (route) {sum(a['cause'] == 'route' for a in al)}, inside its pack (pack) {sum(a['cause'] == 'pack' for a in al)}")
if out_json:
    json.dump(dict(dps_ref=dps_ref, parties={s: dict(dps=r["dps"], left=r["left"]) for s, r in results.items()}, scaling=scal,
                   rows=rows, pairs=[dict(party=s, spawn=q["k"]["spawn"], entry=q["k"]["entry"], pull=q["pull"], yd=round(q["yd"], 1),
                                          ref_first_s=q["r"]["first_hit_s"], ref_death_s=q["r"]["death_s"],
                                          ref_actor=q["r"]["actor"], ref_instance=q["r"]["instance"])
                                     for s, r in results.items() for q in r["pairs"]]),
              open(out_json, "w"), indent=1, default=str)
_late = [a for row in rows for a in row["alive"] if a["late"] and a["cause"] == "pack"]
print(f"pack-late pairs first hit after their allowed death (reached late inside the pull): {sum(a['hit_late'] for a in _late)}/{len(_late)}")
