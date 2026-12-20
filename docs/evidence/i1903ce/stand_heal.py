#!/usr/bin/env python3
"""The Restoration Shaman at each party's first stand (the tank's `pull chain` row with result `stand`) over WINDOW_S:
per party the tank's and healer's death time, Surging Totem / Totemic Projection / Stormstream / Healing Stream casts,
Healing Rain pulses (a pulse = the rain heals of one rain within 0.25 s) with targets per pulse and hits per member,
the median interval between Stormstream Totem 1267745 and Healing Stream Totem 52042 heal volleys, Tidewaters 462425
heals; then pooled casts per minute while tank and healer live.

Usage: stand_heal.py DB RUN WINDOW_S SUFFIX [SUFFIX ...]
Reference (Rq8vjW6TXLaMwYPA#1, 32 s from the stand, ref_healer.py): Healing Rain 181 heals in about 30 pulses of 6
(5 players and a pet); Stormstream Totem every 1.53 s before Bloodlust, 1.13 s under it; casts per minute Chain Heal 16.9,
Healing Wave 11.3, Riptide 9.4, Healing Stream 3.8, Unleash Life 1.9, Surging Totem 1.9.
"""
import collections, json, sqlite3, statistics, sys

db = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True)
run, win = int(sys.argv[2]), float(sys.argv[3])
inv = {n: g for g, n in db.execute("SELECT guid, name FROM bot")}
N = {77472: 'HW', 1064: 'CH', 61295: 'RT', 73685: 'UL', 5394: 'HST', 1267068: 'SST', 444995: 'Surg', 378081: 'NS',
     108287: 'TP', 188443: 'CL', 470411: 'FS', 51505: 'LvB', 188196: 'LB', 77130: 'Purify', 57994: 'Kick', 108271: 'AS',
     98008: 'SLT', 108280: 'HTT'}
def member(base, suf):
    for cut in (len(base), 12 - len(suf)):
        g = inv.get((base[:cut] + suf)[:12])
        if g:
            return g
tot = collections.Counter(); alive = 0.0; pulses_all = collections.Counter(); ivs = collections.defaultdict(list)
for suf in sys.argv[4:]:
    tank, h = member('Viadok', suf), member('Kukokarn', suf)
    if not tank or not h:
        continue
    st = db.execute("SELECT t FROM event WHERE run_id=? AND guid=? AND feature='pull' AND type='chain' AND json_extract(payload,'$.result')='stand' ORDER BY t LIMIT 1", (run, tank)).fetchone()
    if not st:
        print(f"{suf} | no stand"); continue
    t0 = st[0]; tw = t0 + int(win * 1000)
    td = db.execute("SELECT min(t) FROM event WHERE run_id=? AND guid=? AND feature='death' AND type='died' AND t>=?", (run, tank, t0)).fetchone()[0]
    hd = db.execute("SELECT min(t) FROM event WHERE run_id=? AND guid=? AND feature='death' AND type='died' AND t>=?", (run, h, t0)).fetchone()[0]
    tl = min(tw, td or tw, hd or tw); alive += (tl - t0) / 1000
    casts = []; c = collections.Counter(); vol = []; stream = collections.defaultdict(list); tide = 0
    for t, f, ty, p in db.execute("SELECT t, feature, type, payload FROM event WHERE run_id=? AND guid=? AND t BETWEEN ? AND ? AND feature IN ('rotation','heal') ORDER BY t", (run, h, t0 - 30000, tw)):
        d = json.loads(p) if p.startswith('{') else {}
        r = (t - t0) / 1000
        if f == 'rotation' and ty in ('cast_verified', 'cast_unverified'):
            if d.get('why') == 'cancelled_by_core':
                continue
            if d.get('spell') in (444995, 108287, 1267068, 5394) and t >= t0 - 30000:
                casts.append(f"{N[d['spell']]}@{r:.1f}")
            if t0 <= t <= tl:
                c[N.get(d.get('spell'), d.get('spell'))] += 1
        elif f == 'heal' and ty == 'done' and t >= t0:
            s = d.get('spell'); who = (d.get('target') or '?')[:4]
            if s == 73921:
                if vol and r - vol[-1][0] < 0.25 and who not in vol[-1][1]:
                    vol[-1][1].append(who)
                else:
                    vol.append([r, [who]])
            elif s in (1267745, 52042):
                if not stream[s] or r - stream[s][-1] > 0.2:
                    stream[s].append(r)
            elif s == 462425:
                tide += 1
    tot += c
    npt = collections.Counter(len(v[1]) for v in vol); pulses_all += npt
    who = collections.Counter(x for v in vol for x in v[1])
    iv = {s: [round(b - a, 2) for a, b in zip(v, v[1:])] for s, v in stream.items()}
    for s, v in iv.items():
        ivs[s] += v
    f = lambda x: f"{(x - t0) / 1000:.1f}" if x else "-"
    print(f"{suf} | tank dies {f(td)} healer dies {f(hd)} | {' '.join(c2 for c2 in casts)}\n"
          f"     rain pulses {len(vol)} heals {sum(len(v[1]) for v in vol)} targets/pulse {dict(sorted(npt.items()))} by member {dict(who)} first {vol[0][0] if vol else '-'}\n"
          f"     Stormstream interval median {statistics.median(iv[1267745]) if iv.get(1267745) else '-'} Healing Stream {statistics.median(iv[52042]) if iv.get(52042) else '-'} | Tidewaters heals {tide}")
print(f"pooled rain targets/pulse {dict(sorted(pulses_all.items()))}; mean {sum(k * v for k, v in pulses_all.items()) / max(1, sum(pulses_all.values())):.2f}")
for s, v in ivs.items():
    print(f"{s} volley interval median {statistics.median(v):.2f} s (n {len(v)})")
print(f"casts per minute while tank and healer live ({alive:.0f} s): " + ", ".join(f"{k} {v * 60 / max(1, alive):.1f}" for k, v in tot.most_common()))
