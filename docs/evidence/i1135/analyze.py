"""Item 1135 read of a slice bots-events.sqlite: analyze.py <sqlite> <run_id> [hall_seconds=600] [server_log] [stack_samples|-] [healer_prefix=Mwhe] [tank_prefix=Mwt] [from_t_ms].
Per party (the group the Mistweaver Monk healer entered map 34 with), over the window first map 34 entry + hall_seconds:
(1) Group.wipe detected rows, deaths and the tank's fights; (2) healer mana at the end of the window and lowest (power_before of its casts);
(3) per spell from Combat.heal.done: rows, effective healing, overheal %; (4) Renewing Mist 119611 ticks (on the tank / others);
(5) Enveloping Mist 124682 direct rows (the area effect: 0 expected) and 274062 rows against the Thunder Focus Tea casts;
(6) Invigorating Mists 425804 rows: on party members, on non-party units, on a target without a 119611 tick of the same healer within 2.1 s;
(7) Thunder Focus Tea 116680 casts and the intervals between them (cooldown 30 s, ChargeCategory 2294), and its consumptions (Server.log);
(8) Mana Tea 115294 casts with the mana at the cast, and the ticks (Server.log `MonkMistweaver: Mana Tea 115294` lines: mana restored per
tick, stacks consumed per channel) and the stacks gained (`Mana Tea 115867` lines); the Combat.rotation.channel_cancel rows of 115294
(overflow cut: mana above max - one tick; else the 50% rule) and the ticks that restored less than a full tick because mana was full;
the 115867 stack samples (`.bots aura <healer> 115867` lines with an epoch second, run 6) give the time the stack sat at 20."""
import sqlite3, json, sys, collections, statistics, re

db = sqlite3.connect(f'file:{sys.argv[1]}?mode=ro', uri=True); RUN = int(sys.argv[2])
HALL = int(sys.argv[3]) * 1000 if len(sys.argv) > 3 else 600000
SLOG = sys.argv[4] if len(sys.argv) > 4 else None
SAMPLES = sys.argv[5] if len(sys.argv) > 5 and sys.argv[5] != '-' else None
HPRE = sys.argv[6] if len(sys.argv) > 6 else 'Mwhe'
TPRE = sys.argv[7] if len(sys.argv) > 7 else 'Mwt'
FROM = int(sys.argv[8]) if len(sys.argv) > 8 else 0   # only map 34 entries at or after this t (ms): a second queue in one run_id
samples = collections.defaultdict(list)   # healer -> [(t ms, stacks)]
if SAMPLES:
    for line in open(SAMPLES):
        m = re.match(r'(\d+\.\d+) (\w+) aura 115867 (?:Mana Tea: present stacks (\d+)|: absent)', line)
        if m: samples[m[2]].append((int(float(m[1]) * 1000), int(m[3]) if m[3] else 0))
rows = db.execute("select e.t, b.name, e.feature, e.type, e.payload, e.map, e.id from event e join bot b using(guid) "
                  "where run_id=? order by e.t, e.id", (RUN,)).fetchall()
_pc = {}
def P(r):
    k = r[6]
    if k not in _pc: _pc[k] = json.loads(r[4])
    return _pc[k]
SPELL = {115151: 'Renewing Mist', 119611: 'Renewing Mist HoT', 124682: 'Enveloping Mist', 274062: 'Enveloping Mist (TFT)',
         116670: 'Vivify', 425804: 'Invigorating Mists', 116680: 'Thunder Focus Tea', 115294: 'Mana Tea', 116849: 'Life Cocoon',
         115175: 'Soothing Mist', 100780: 'Tiger Palm', 100784: 'Blackout Kick', 107428: 'Rising Sun Kick', 101546: 'Spinning Crane Kick',
         322109: 'Touch of Death', 116705: 'Spear Hand Strike', 115310: 'Revival', 388615: 'Restoral'}
CAST = ('cast_verified', 'cast_unverified')
BASE = {'deaths': 4, 'low': 1, 'end': 50, 'viv_casts': 112, 'viv_eff': 87000, 'em_direct': 149}   # slice-i1126 run_id 2 party 4 (Zmwmka)
def fmt(v, d=0): return '-' if v is None else f'{v:.{d}f}'

first_enter = {}; members = collections.defaultdict(set); group_of = {}
for r in rows:
    if r[2] == 'run' and r[3] == 'enter' and P(r).get('group') and r[5] == 34 and r[0] >= FROM:
        g = P(r)['group']; first_enter.setdefault(g, r[0])
        if P(r).get('what') == 'member':
            members[g].add(r[1]); group_of.setdefault(r[1], g)
HEALERS = sorted(n for n in group_of if n.startswith(HPRE))
tank_of = {h: next((m for m in sorted(members[group_of[h]]) if m.startswith(TPRE)), None) for h in HEALERS}
spec_of = {}
for r in rows:
    if r[2] == 'spec' and r[3] == 'spec_set': spec_of[r[1]] = P(r).get('to')

# Server.log lines (no timestamps in the file: counted over the whole log, which starts at the boot of this run)
tea_ticks = collections.defaultdict(list); tea_gain = collections.Counter(); tea_gain_lines = collections.Counter()
tft_used = collections.defaultdict(collections.Counter); rm_jumps = collections.Counter(); per_stack = set()
if SLOG:
    for line in open(SLOG, errors='replace'):
        m = re.search(r'Mana Tea 115294 of (\w+) restores (\d+) mana \((\d+) -> (\d+) of (\d+)\), (\d+) stacks left', line)
        if m: tea_ticks[m[1]].append((int(m[2]), int(m[3]), int(m[5]), int(m[6]))); continue
        m = re.search(r'Mana Tea 115867 of (\w+) \+(\d+) \(per (\d+) mana spent\)', line)
        if m: tea_gain[m[1]] += int(m[2]); tea_gain_lines[m[1]] += 1; per_stack.add(int(m[3])); continue
        m = re.search(r'Thunder Focus Tea 116680 of (\w+) consumed by (\d+)', line)
        if m: tft_used[m[1]][int(m[2])] += 1; continue
        m = re.search(r'Renewing Mist 119611 of (\w+) jumps', line)
        if m: rm_jumps[m[1]] += 1

print(f'== the Server.log Mana Tea tick lines give maximum mana {sorted({t[2] for v in tea_ticks.values() for t in v})}')
print('== parties (healer, group, tank and its spec, members, first map 34 entry t)')
for h in HEALERS:
    g = group_of[h]
    print(f'  {h} (spec {spec_of.get(h)}) {g} tank {tank_of[h]} (spec {spec_of.get(tank_of[h])}) {sorted(members[g])} {first_enter[g]}')

pooled = []
for h in HEALERS:
    g = group_of[h]; mem = members[g]; tank = tank_of[h]; t0 = first_enter[g]; t1 = t0 + HALL
    win = [r for r in rows if t0 <= r[0] <= t1]
    print(f'\n== party of {h} {g} tank {tank} (spec {spec_of.get(tank)}) (window {HALL // 1000} s from the first map 34 entry)')
    fights = []; cur = None
    for r in win:
        if r[1] != tank or r[5] != 34: continue
        if r[2] == 'rotation' and r[3] == 'engage' and cur is None: cur = {'t0': r[0]}
        elif cur is not None and r[2] == 'rotation' and r[3] == 'fight_end':
            cur.update(t1=r[0], result=P(r).get('result')); fights.append(cur); cur = None
    if cur is not None: cur.update(t1=min(t1, rows[-1][0]), result='open'); fights.append(cur)
    # (1)
    wipes = [r for r in win if r[2] == 'wipe' and r[3] == 'wipe' and P(r).get('group') == g and P(r).get('result') == 'detected']
    deaths = [r for r in win if r[3] == 'died' and r[1] in mem and r[5] == 34]
    print(f'  (1) Group.wipe detected: {len(wipes)}; deaths: {len(deaths)} ({", ".join(f"{d[1]}@{(d[0]-t0)/1000:.0f}s" for d in deaths)}); '
          f'tank fights: {len(fights)} ({sum(1 for f in fights if f["result"] == "won")} won)')
    # (2) mana
    casts = [r for r in win if r[1] == h and r[3] in CAST and r[5] == 34]
    mx = max((P(r)['power_before'] for r in rows if r[1] == h and r[3] in CAST and P(r).get('power_before') is not None), default=0)
    mx = max([mx] + [t[2] for ticks_ in tea_ticks.values() for t in ticks_])   # maximum mana from the tick lines (level 22: 2250)
    mana = [(r[0], P(r)['power_before']) for r in casts if P(r).get('power_before') is not None]
    pc = lambda v: round(100 * v / mx) if mx else None
    end = pc(mana[-1][1]) if mana else None; low = pc(min(m for _, m in mana)) if mana else None
    print(f'  (2) healer mana: end of window {mana[-1][1] if mana else "-"}/{mx} ({end}%), lowest {min(m for _, m in mana) if mana else "-"} ({low}%)')
    # (3) per spell
    done = [r for r in win if r[1] == h and r[2] == 'heal' and r[3] == 'done' and r[5] == 34]
    per = collections.defaultdict(collections.Counter)
    for r in done:
        p = P(r); k = (p['spell'], 'tick' if p['periodic'] else 'direct')
        per[k]['n'] += 1; per[k]['amount'] += p['amount']; per[k]['eff'] += p['effective']; per[k]['over'] += p['overheal']
    ncast = collections.Counter(P(r).get('spell') for r in casts)
    print('  (3) casts by the healer (cast_verified + cast_unverified): ' + ', '.join(f'{SPELL.get(s, s)} {n}' for s, n in ncast.most_common()))
    print('      Combat.heal.done by the healer (spell, kind, rows, effective, overheal %):')
    for k, c in sorted(per.items(), key=lambda kv: -kv[1]['eff']):
        print(f'      {SPELL.get(k[0], k[0])} {k[0]} {k[1]}: {c["n"]}, effective {c["eff"]}, overheal {100 * c["over"] / c["amount"] if c["amount"] else 0:.0f}%')
    # (4) Renewing Mist
    rmt = [r for r in done if P(r)['spell'] == 119611 and P(r)['periodic']]
    rm_tank = sum(1 for r in rmt if P(r)['target'] == tank)
    print(f'  (4) Renewing Mist 119611 ticks {len(rmt)} (on the tank {rm_tank}, on others {len(rmt) - rm_tank}), effective {sum(P(r)["effective"] for r in rmt)}; '
          f'115151 casts {ncast.get(115151, 0)}; jumps (Server.log, whole run) {rm_jumps.get(h, 0)}')
    # (5) Enveloping Mist
    em_direct = [r for r in done if P(r)['spell'] == 124682 and not P(r)['periodic']]
    tft_casts = [r[0] for r in casts if P(r).get('spell') == 116680]
    em_casts = [r for r in casts if P(r).get('spell') == 124682]
    tft_heal = [r for r in done if P(r)['spell'] == 274062]
    em_direct_off_tft = [r for r in em_direct if not any(0 <= r[0] - t <= 30000 for t in tft_casts)]
    print(f'  (5) Enveloping Mist casts {len(em_casts)}; 124682 direct rows {len(em_direct)} (outside a Thunder Focus Tea window {len(em_direct_off_tft)}), '
          f'124682 ticks {per[(124682, "tick")]["n"]}; 274062 rows {len(tft_heal)} effective {sum(P(r)["effective"] for r in tft_heal)} on '
          f'{dict(collections.Counter(P(r)["target"] for r in tft_heal))}')
    # (6) Invigorating Mists
    im = [r for r in done if P(r)['spell'] == 425804]
    nonparty = [r for r in im if P(r).get('target_entry') != 0 or P(r)['target'] not in mem]
    def had_rm(r):
        return any(P(x)['target'] == P(r)['target'] and abs(x[0] - r[0]) <= 2100 for x in rmt)
    no_rm = [r for r in im if not had_rm(r)]
    viv = per[(116670, 'direct')]
    print(f'  (6) Vivify casts {ncast.get(116670, 0)}, rows {viv["n"]} effective {viv["eff"]}; Invigorating Mists 425804 rows {len(im)} effective '
          f'{sum(P(r)["effective"] for r in im)}: on non-party units {len(nonparty)}, without a 119611 tick of the healer within 2.1 s {len(no_rm)}'
          + (f' ({", ".join(sorted({P(r)["target"] for r in no_rm}))})' if no_rm else ''))
    # (7) Thunder Focus Tea
    iv = [round((b - a) / 1000) for a, b in zip(tft_casts, tft_casts[1:])]
    print(f'  (7) Thunder Focus Tea casts {len(tft_casts)}, intervals s {iv}; consumed (Server.log, whole run) {dict(tft_used.get(h, {}))}')
    # (8) Mana Tea
    tea = [r for r in casts if P(r).get('spell') == 115294]
    tea_pct = [pc(P(r)['power_before']) for r in tea if P(r).get('power_before') is not None]
    ticks = tea_ticks.get(h, [])
    # channels: consecutive ticks whose stack count drops by one and whose mana continues from the previous tick (a cut channel
    # leaves stacks, so the end of a channel is the next line that does not continue it)
    chan = []; prev = None
    for amount, before, mxm, left in ticks:
        after = min(before + amount, mxm)
        if prev and left == prev[1] - 1 and 0 <= before - prev[0] <= 60:
            chan[-1] += 1
        else:
            chan.append(1)
        prev = (after, left)
    cancels = [r for r in win if r[1] == h and r[2] == 'rotation' and r[3] == 'channel_cancel' and P(r).get('spell') == 115294]
    full_pct = 100 * (mx - 202) / mx if mx else 100
    cut_overflow = sum(1 for r in cancels if P(r).get('mana', 0) > full_pct); cut_hp = len(cancels) - cut_overflow
    short = [t for t in ticks if t[1] + t[0] > t[2]]
    smp = [(t, n) for t, n in samples.get(h, []) if t0 <= t <= t1]
    at20 = sum(b[0] - a[0] for a, b in zip(smp, smp[1:]) if a[1] >= 20) / 1000
    span = (smp[-1][0] - smp[0][0]) / 1000 if len(smp) > 1 else 0
    chan_s = len(ticks) * 0.5
    print(f'      Mana Tea channels cut (Combat.rotation.channel_cancel 115294): {len(cancels)} (overflow, mana above {full_pct:.0f}%: {cut_overflow}; '
          f'50% rule: {cut_hp}); ticks restoring less than a full tick (mana full): {len(short)}; global cooldowns spent on Mana Tea casts '
          f'{len(tea)}, channel time {chan_s:.1f} s; 115867 at 20 stacks {at20:.0f} s of {span:.0f} s sampled ({len(smp)} samples, stacks '
          f'min/median/max {min((n for _, n in smp), default="-")}/{statistics.median([n for _, n in smp]) if smp else "-"}/{max((n for _, n in smp), default="-")})')
    pooled_extra = dict(cuts=len(cancels), cut_overflow=cut_overflow, cut_hp=cut_hp, short=len(short), at20=at20 if smp else None, chan_s=chan_s)
    print(f'  (8) Mana Tea 115294 casts {len(tea)} (mana at the cast % {tea_pct}); Server.log (whole run): ticks {len(ticks)} restoring '
          f'{sorted({t[0] for t in ticks})} each, {sum(t[0] for t in ticks)} total; stacks consumed per channel {chan}; stacks gained {tea_gain.get(h, 0)} '
          f'({tea_gain_lines.get(h, 0)} grants)')
    # (9) fatal pulls: the tank's damage taken and healing received per second over each fight with a party death
    # (heal rows on the tank from every source + the tank's health change from fight_end hp_from/hp_to); the Done-when counts
    # a Group.wipe detected row only from a pull whose tank damage taken stays at or below 850/s.
    tank_heals = [r for r in win if r[2] == 'heal' and r[3] == 'done' and P(r).get('target') == tank and r[5] == 34]
    tmax = max((P(r)['target_max_hp'] for r in tank_heals), default=None)
    fatal = []
    for f in fights:
        fd = [d for d in deaths if f['t0'] <= d[0] <= f['t1'] + 2000]
        if not fd: continue
        dur = max(1, (f['t1'] - f['t0']) / 1000)
        hin = sum(P(r)['effective'] for r in tank_heals if f['t0'] <= r[0] <= f['t1'])
        fe = next((r for r in win if r[1] == tank and r[2] == 'rotation' and r[3] == 'fight_end' and r[0] == f['t1']), None)
        hpf = P(fe).get('hp_from') if fe else None; hpt = P(fe).get('hp_to') if fe else None
        dmg = hin + ((hpf - hpt) / 100 * tmax if hpf is not None and hpt is not None and tmax else 0)
        att = max([int(P(r)['attackers']) for r in win if r[1] == tank and f['t0'] <= r[0] <= f['t1'] and isinstance(P(r).get('attackers'), int)] or [0])
        fatal.append((f, dur, dmg / dur, hin / dur, fd, att))
        print(f'  (9) fatal pull {(f["t0"]-t0)/1000:.0f}-{(f["t1"]-t0)/1000:.0f}s ({f["result"]}): tank damage taken {dmg / dur:.0f}/s, healing received '
              f'{hin / dur:.0f}/s ({"above" if dmg / dur > 850 else "at or below"} 850/s), attackers on the tank up to {att}; deaths '
              + ', '.join(f'{d[1]}@{(d[0]-t0)/1000:.0f}s' for d in fd))
    if not fatal: print('  (9) no fatal pull')
    wipes_counted = sum(1 for w in wipes if not any(f['t0'] <= w[0] <= f['t1'] + 60000 and dps > 850 for f, _, dps, *_ in fatal))
    # (10) the healer's posture, its distance to the tank at its casts on the tank (cast_distance), and the healing it received
    pos = collections.Counter((P(r).get('what'), P(r).get('posture')) for r in win if r[1] == h and r[2] == 'spacing' and r[3] == 'posture')
    dist = [P(r)['cast_distance'] for r in casts if P(r).get('target') == tank and P(r).get('cast_distance') is not None and r[3] == 'cast_verified']
    recv = [r for r in win if r[2] == 'heal' and r[3] == 'done' and P(r).get('target') == h and r[5] == 34]
    print(f'  (10) healer posture events {dict(pos)}; distance to the tank at its casts on the tank: median '
          f'{statistics.median(dist) if dist else "-":.1f} yd, max {max(dist) if dist else "-":.1f} yd ({len(dist)} casts); healing received by the healer '
          f'{sum(P(r)["effective"] for r in recv)} effective ({sum(P(r)["effective"] for r in recv if r[1] == h)} from itself)' if dist else
          f'  (10) healer posture events {dict(pos)}; no verified cast on the tank with a distance')
    # (11) Renewing Mist share of the global cooldowns; Invigorating Mists on the tank / the others
    rm_casts = ncast.get(115151, 0); all_casts = sum(ncast.values())
    imt = [r for r in im if P(r)['target'] == tank]; imo = [r for r in im if P(r)['target'] != tank]
    print(f'  (11) Renewing Mist casts {rm_casts} of {all_casts} casts ({100 * rm_casts / all_casts if all_casts else 0:.0f}%); Invigorating Mists on the tank '
          f'{sum(P(r)["effective"] for r in imt)} effective / {sum(P(r)["overheal"] for r in imt)} overheal, on the others '
          f'{sum(P(r)["effective"] for r in imo)} / {sum(P(r)["overheal"] for r in imo)}')
    # (12) Life Cocoon: each cast's target and its projected health (Combat.heal.cast rows)
    lc = [r for r in win if r[1] == h and r[2] == 'heal' and r[3] == 'cast' and P(r).get('spell') == 116849]
    print(f'  (12) Life Cocoon: ' + ('; '.join(f'{(r[0]-t0)/1000:.0f}s on {P(r)["target"]}{" (tank)" if P(r)["target"] == tank else ""} projected '
          f'{P(r).get("projected_pct", 0):.0f}% (now {P(r).get("now_pct", 0):.0f}%, band {P(r).get("band_pct")})' for r in lc) or 'none'))
    pooled_extra.update(wipes_counted=wipes_counted, rm_share=100 * rm_casts / all_casts if all_casts else None,
                        im_tank_eff=sum(P(r)['effective'] for r in imt), im_tank_over=sum(P(r)['overheal'] for r in imt),
                        im_other_eff=sum(P(r)['effective'] for r in imo), im_other_over=sum(P(r)['overheal'] for r in imo),
                        dist=statistics.median(dist) if dist else None, recv=sum(P(r)['effective'] for r in recv))
    pooled.append(dict(h=h, tank=tank, spec=spec_of.get(tank), wipes=len(wipes), deaths=len(deaths), end=end, low=low, rm=len(rmt),
                       em_direct=len(em_direct), tft_heal=len(tft_heal), im=len(im), im_bad=len(nonparty) + len(no_rm), tft=len(tft_casts),
                       tft_min_iv=min(iv) if iv else None, tea=len(tea), tea_ticks=len(ticks), viv_casts=ncast.get(116670, 0), viv_eff=viv['eff'],
                       **pooled_extra))

print(f'\n== Mana Tea per-stack spend (Server.log): {sorted(per_stack)} mana')
print('\n== per party (Done when: no Group.wipe detected row from a pull whose tank damage taken stays at or below 850/s (section 9), healer mana at the end above 20%, lowest above 10%)')
print('  healer  tank(spec)        wipes deaths mana end/low  pass  119611 ticks  124682 direct  274062  425804/bad  TFT casts/min interval  Mana Tea casts/ticks  Vivify casts/eff')
for p in pooled:
    ok = p['wipes_counted'] == 0 and (p['end'] or 0) > 20 and (p['low'] or 0) > 10
    print(f'  {p["h"]:7} {p["tank"]}({p["spec"]}) {p["wipes"]:5} {p["deaths"]:6} {fmt(p["end"])}%/{fmt(p["low"])}%   {"PASS" if ok else "FAIL"}  '
          f'{p["rm"]:12} {p["em_direct"]:14} {p["tft_heal"]:7} {p["im"]}/{p["im_bad"]}   {p["tft"]}/{fmt(p["tft_min_iv"])}s   {p["tea"]}/{p["tea_ticks"]}   '
          f'{p["viv_casts"]}/{p["viv_eff"]}')
print('\n== pooled (median, worst) vs baseline slice-i1126 run 2 party 4')
for k, worst, base in (('wipes', max, None), ('wipes_counted', max, None), ('rm_share', max, None), ('dist', max, None), ('recv', max, None),
                       ('im_tank_eff', min, None), ('im_tank_over', max, None), ('im_other_eff', min, None), ('im_other_over', max, None), ('deaths', max, 'deaths'), ('end', min, 'end'), ('low', min, 'low'), ('rm', min, None),
                       ('em_direct', max, 'em_direct'), ('tft_heal', min, None), ('im_bad', max, None), ('tft_min_iv', min, None),
                       ('tea', min, None), ('tea_ticks', min, None), ('chan_s', max, None), ('cuts', max, None), ('cut_overflow', max, None),
                       ('cut_hp', max, None), ('short', max, None), ('at20', max, None), ('viv_casts', max, 'viv_casts'), ('viv_eff', min, 'viv_eff')):
    v = [p[k] for p in pooled if p[k] is not None]
    if v: print(f'  {k}: {[round(x) for x in v]} median {statistics.median(v):.0f} worst {worst(v):.0f}' + (f' (baseline {BASE[base]})' if base else ''))
