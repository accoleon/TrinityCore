"""Item 1140 read of a slice run: analyze.py <sqlite> <run_id> <server_log_segment> [hall_seconds=600] [from_t_ms=0] [aura_samples|-] [start_t_ms].
Per party (the group the Mistweaver healer Mwhe* entered map 34 with), over the first map 34 entry + hall_seconds (sqlite rows) and the
whole Server.log segment given (its `MonkMistweaver:` lines carry no timestamp: the segment is cut at the window's boundaries):
(1) Gust of Mists: the healer's Renewing Mist 115151 / Enveloping Mist 124682 casts vs `Gust of Mists 191894 ... after 115151|124682`
    lines, and 191894 heal rows on the cast's target within 1 s of the cast;
(2) Teachings of the Monastery: 202090 stacks added by Tiger Palm, consumed per Blackout Kick, 228649 damage rows, reset rolls / hits /
    Rising Sun Kick resets;
(3) Ancient Teachings: 388023 lines (damage -> heal, the % logged), the measured sum heal / sum damage, the 388024 target counts, and the
    388024 heal rows against the qualifying damage rows (100780, 100784, 228649, 185099, 117952);
(4) Crane Style: Gust of Mists per Rising Sun Kick 107428 (and per Blackout Kick / Spinning Crane Kick proc), distinct targets;
(5) Misty Coalescence: members carrying 119611 per tick line and the bonus, the 119611 non-crit tick amounts per member count;
(6) Way of the Crane (level 31): Tiger Palm casts vs 100780 damage rows, Spinning Crane Kick 389325 heal vs the 107270 damage it logged,
    Blackout Kick extra targets at 20%;
(7) Life Cocoon absorb lines; (8) Healing Elixir 428439, Chi Warding 1277446, Silent Sanctuary 1266720 rows and lines;
(9) Crashing Momentum 450334 samples (`.bots aura <healer> 450334`) and Roll casts; (10) Renewing Mist cast_verified / cast_unverified;
(11) regression: Group.wipe detected rows, deaths, healer mana at the end of the window and lowest (power_before of its casts)."""
import sqlite3, json, sys, collections, re, statistics

db = sqlite3.connect(f'file:{sys.argv[1]}?mode=ro', uri=True); RUN = int(sys.argv[2]); SLOG = sys.argv[3]
HALL = int(sys.argv[4]) * 1000 if len(sys.argv) > 4 else 600000
FROM = int(sys.argv[5]) if len(sys.argv) > 5 else 0
SAMPLES = sys.argv[6] if len(sys.argv) > 6 and sys.argv[6] != '-' else None
START = int(sys.argv[7]) if len(sys.argv) > 7 else 0   # the window starts here instead of at the first map 34 entry (a part of a run)
rows = db.execute("select e.t, b.name, e.feature, e.type, e.payload, e.map, e.id from event e join bot b using(guid) "
                  "where run_id=? order by e.t, e.id", (RUN,)).fetchall()
_pc = {}
def P(r):
    if r[6] not in _pc: _pc[r[6]] = json.loads(r[4])
    return _pc[r[6]]
CAST = ('cast_verified', 'cast_unverified')

first_enter = {}; members = collections.defaultdict(set); group_of = {}
for r in rows:
    if r[2] == 'run' and r[3] == 'enter' and r[5] == 34 and r[0] >= FROM and P(r).get('group'):
        g = P(r)['group']; first_enter.setdefault(g, r[0])
        if P(r).get('what') == 'member':
            members[g].add(r[1]); group_of.setdefault(r[1], g)
HEALERS = sorted(n for n in group_of if n.startswith('Mwhe'))
tank_of = {h: next((m for m in sorted(members[group_of[h]]) if m.startswith('Mwt')), None) for h in HEALERS}

L = collections.defaultdict(list)   # (kind, healer) -> parsed tuples
pats = {
    'gust': r'Gust of Mists 191894 of (\w+) on (\w+) after (\d+)',
    'tp_stack': r'Teachings of the Monastery 202090 of (\w+) now (\d+) stacks',
    'consume': r'Teachings of the Monastery 202090 of (\w+) consumed (\d+) stacks by Blackout Kick on (.+)$',
    'roll': r'Teachings of the Monastery 116645 of (\w+) Blackout Kick (\d+) impact on .*: reset roll (hit|miss) \((\d+)%\), Rising Sun Kick (ready|cooldown reset|on cooldown)',
    'at': r'Ancient Teachings 388023 of (\w+): (\d+) damage by (\d+) -> 388024 heal (\d+) \((\d+)%\) over up to (\d+)',
    'split': r'heal (388024|389325) of (\w+) for (\d+) split over (\d+) targets',
    'crane': r'Crane Style 446260 of (\w+) after (\d+): Gust of Mists 191894 on (\d+) of (\d+) wanted \((\d+) injured in range\) \[(.*)\]',
    'misty': r'Misty Coalescence 1268817 of (\w+): 119611 on (\d+) members, tick on (\w+) \+(\d+)%',
    'sck': r'Way of the Crane 388779 of (\w+): Spinning Crane Kick 107270 dealt (\d+) -> 389325 heal (\d+) \((\d+)%\)',
    'bok20': r'Way of the Crane 388779 of (\w+): Blackout Kick (\d+) extra target .* at (\d+)% \((-?\d+) of (-?\d+)\)',
    'cocoon': r'Life Cocoon 116849 of (\w+) absorb (\d+) \(before Calming Coalescence 388218 (\d+), \+(\d+)%\)',
    'elixir': r'Healing Elixir 122280 of (\w+) consumed \((.+)\) at (\d+)% health, (-?\d+) left',
    'chi': r'Chi Warding 1277444 of (\w+): (\d+) magic damage .* -> 1277446 heal (\d+)',
    'sanct': r'Silent Sanctuary 1266720 of (\w+) at (\d+)% health',
}
for line in open(SLOG, errors='replace'):
    if 'MonkMistweaver:' not in line: continue
    for k, p in pats.items():
        m = re.search(p, line.rstrip())
        if m:
            g = m.groups(); who = g[1] if k == 'split' else g[0]
            L[(k, who)].append(g); break
samples = collections.defaultdict(collections.Counter)
if SAMPLES:
    for line in open(SAMPLES):
        m = re.match(r'\S+ (\w+) aura (\d+)(?: \S.*)?: (present|absent)', line)
        if m: samples[(m[1], int(m[2]))][m[3]] += 1

pooled = collections.Counter()
for h in HEALERS:
    g = group_of[h]; mem = members[g]; tank = tank_of[h]; t0 = max(first_enter[g], START); t1 = t0 + HALL
    win = [r for r in rows if t0 <= r[0] <= t1 and r[5] == 34]
    mine = [r for r in win if r[1] == h]
    casts = [r for r in mine if r[2] == 'rotation' and r[3] in CAST]
    ncast = collections.Counter(P(r).get('spell') for r in casts)
    heals = [r for r in mine if r[2] == 'heal' and r[3] == 'done']
    dmg = [r for r in mine if r[2] == 'damage' and r[3] == 'done']
    print(f'\n== party of {h} ({g}) tank {tank}, members {sorted(mem)}, window {HALL // 1000} s from t={t0}')
    # (1) Gust of Mists
    gl = L[('gust', h)]; gby = collections.Counter(x[2] for x in gl)
    rm_em = [r for r in casts if P(r).get('spell') in (115151, 124682)]
    g_rows = [r for r in heals if P(r)['spell'] == 191894]
    # a cast's row is written at its verification read (read_ms after the cast): the gust lands at the cast
    matched = sum(1 for c in rm_em if any(P(x)['target'] == P(c).get('target')
                                          and -200 <= x[0] - (c[0] - (P(c).get('read_ms') or 0)) <= 1000 for x in g_rows))
    print(f'  (1) Gust of Mists: casts Renewing Mist {ncast.get(115151, 0)} / Enveloping Mist {ncast.get(124682, 0)}; '
          f'Server.log gusts after 115151 {gby.get("115151", 0)} / after 124682 {gby.get("124682", 0)} / after another spell '
          f'{sum(v for k, v in gby.items() if k not in ("115151", "124682"))}; casts with a 191894 row on the cast target within 1 s '
          f'{matched} of {len(rm_em)}; 191894 rows {len(g_rows)}')
    # (2) Teachings of the Monastery
    adds = L[('tp_stack', h)]; cons = L[('consume', h)]; rolls = L[('roll', h)]
    tp_casts = ncast.get(100780, 0); bok_casts = ncast.get(100784, 0)
    r228 = [r for r in dmg if P(r)['spell'] == 228649]
    hits = [x for x in rolls if x[2] == 'hit']; resets = [x for x in rolls if x[4] == 'cooldown reset']
    oncd = [x for x in rolls if x[4] != 'ready']
    print(f'  (2) Teachings: Tiger Palm casts {tp_casts}, stack lines {len(adds)} (max stacks {max((int(x[1]) for x in adds), default=0)}); '
          f'Blackout Kick casts {bok_casts}, consumes {len(cons)} of {sum(int(x[1]) for x in cons)} stacks {dict(collections.Counter(int(x[1]) for x in cons))}; '
          f'228649 damage rows {len(r228)}; impacts rolled {len(rolls)}, hits {len(hits)} ({100 * len(hits) / len(rolls) if rolls else 0:.1f}%, '
          f'logged chance {sorted({x[3] for x in rolls})}%), Rising Sun Kick on cooldown at {len(oncd)} impacts, resets {len(resets)}')
    pooled['impacts'] += len(rolls); pooled['hits'] += len(hits); pooled['stacks_consumed'] += sum(int(x[1]) for x in cons); pooled['r228'] += len(r228)
    # (3) Ancient Teachings
    at = L[('at', h)]; sp = [x for x in L[('split', h)] if x[0] == '388024']
    sd = sum(int(x[1]) for x in at); shl = sum(int(x[3]) for x in at)
    qual = [r for r in dmg if P(r)['spell'] in (100780, 100784, 228649, 185099, 117952)]
    qd = sum(P(r)['amount'] for r in qual)
    at_rows = [r for r in heals if P(r)['spell'] == 388024]
    ah = sum(P(r)['amount'] for r in at_rows)
    nt = collections.Counter(int(x[3]) for x in sp)
    print(f'  (3) Ancient Teachings: procs {len(at)}, damage {sd} -> heal {shl} ({100 * shl / sd if sd else 0:.2f}%, logged {sorted({x[4] for x in at})}%, '
          f'max targets {sorted({x[5] for x in at})}); by spell {dict(collections.Counter(x[2] for x in at))}; 388024 casts by target count {dict(sorted(nt.items()))}; '
          f'rows: qualifying damage {qd} ({len(qual)} rows), 388024 heal rows {len(at_rows)} amount {ah} ({100 * ah / qd if qd else 0:.1f}% incl. crits, '
          f'casts with no injured member heal nobody), targets per row-group max {max(nt) if nt else 0}')
    pooled['at_d'] += sd; pooled['at_h'] += shl
    # (4) Crane Style
    cr = L[('crane', h)]
    rsk = [x for x in cr if x[1] == '107428']; other = [x for x in cr if x[1] != '107428']
    dist = [len(set(x[5].split(','))) == int(x[2]) for x in cr if x[5]]
    print(f'  (4) Crane Style: Rising Sun Kick casts {ncast.get(107428, 0)}, Crane Style lines after 107428 {len(rsk)}, gusts per kick '
          f'{dict(collections.Counter(int(x[2]) for x in rsk))} (injured in range {dict(collections.Counter(int(x[4]) for x in rsk))}); procs after '
          f'{dict(collections.Counter(x[1] for x in other))} with gusts {dict(collections.Counter(int(x[2]) for x in other))}; all targets distinct {all(dist)}')
    # (5) Misty Coalescence
    ms = L[('misty', h)]
    ticks = [r for r in heals if P(r)['spell'] == 119611 and P(r)['periodic'] and not P(r)['crit']]
    amounts = collections.Counter(P(r)['amount'] for r in ticks)
    print(f'  (5) Misty Coalescence: tick lines {len(ms)}, members carrying 119611 -> bonus {sorted({(int(x[1]), int(x[3])) for x in ms})}, '
          f'per count {dict(sorted(collections.Counter(int(x[1]) for x in ms).items()))}; non-crit 119611 tick amounts {dict(sorted(amounts.items()))}')
    # (6) Way of the Crane
    tp_rows = [r for r in dmg if P(r)['spell'] == 100780]
    sck = L[('sck', h)]; bk = L[('bok20', h)]
    wh = [r for r in heals if P(r)['spell'] == 389325]
    print(f'  (6) Way of the Crane: Tiger Palm casts {tp_casts}, 100780 damage rows {len(tp_rows)} ({len(tp_rows) / tp_casts if tp_casts else 0:.2f} per cast); '
          f'Spinning Crane Kick casts {ncast.get(101546, 0)}, pulses with a heal {len(sck)}, dealt {sum(int(x[1]) for x in sck)} -> 389325 '
          f'{sum(int(x[2]) for x in sck)} ({100 * sum(int(x[2]) for x in sck) / max(1, sum(int(x[1]) for x in sck)):.0f}%), 389325 rows {len(wh)} amount '
          f'{sum(P(r)["amount"] for r in wh)}; Blackout Kick extra-target hits {len(bk)} at {sorted({x[2] for x in bk})}% '
          f'(dealt {sum(int(x[3]) for x in bk)} of full {sum(int(x[4]) for x in bk)})')
    # (7)/(8)
    co = L[('cocoon', h)]
    print(f'  (7) Life Cocoon casts {ncast.get(116849, 0)}; absorb lines {[(x[2], x[1], x[3]) for x in co]}')
    el = L[('elixir', h)]; ch = L[('chi', h)]; sa = L[('sanct', h)]
    def rows_of(s): return [r for r in heals if P(r)['spell'] == s]
    print(f'  (8) Healing Elixir lines {len(el)} {dict(collections.Counter(x[1] for x in el))} (health % at a below-threshold drink '
          f'{[x[2] for x in el if x[1] != "excess elixir"]}), 428439 rows {len(rows_of(428439))} effective {sum(P(r)["effective"] for r in rows_of(428439))}; '
          f'Chi Warding lines {len(ch)}, 1277446 rows {len(rows_of(1277446))} (heal / damage {sum(int(x[2]) for x in ch)}/{sum(int(x[1]) for x in ch)}); '
          f'Silent Sanctuary lines {len(sa)}, 1266720 rows {len(rows_of(1266720))} effective {sum(P(r)["effective"] for r in rows_of(1266720))}')
    # (9) Crashing Momentum
    s450 = samples.get((h, 450334), {}); s202 = samples.get((h, 202090), {})
    print(f'  (9) Crashing Momentum 450334 samples {dict(s450)}; Roll 109132 casts {ncast.get(109132, 0)}; 202090 samples {dict(s202)}')
    # (10) Renewing Mist verification
    rmv = collections.Counter((r[3], P(r).get('triggered_aura'), P(r).get('why')) for r in casts if P(r).get('spell') == 115151)
    print(f'  (10) Renewing Mist 115151: {dict(rmv)}')
    # (11) regression
    wipes = [r for r in win if r[2] == 'wipe' and r[3] == 'wipe' and P(r).get('group') == g and P(r).get('result') == 'detected']
    deaths = [r for r in win if r[3] == 'died' and r[1] in mem]
    mx = max((P(r)['power_before'] for r in rows if r[1] == h and r[3] in CAST and P(r).get('power_before') is not None), default=0)
    mana = [(r[0], P(r)['power_before']) for r in casts if P(r).get('power_before') is not None]
    end = mana[-1][1] if mana else None; low = min((m for _, m in mana), default=None)
    print(f'  (11) Group.wipe detected {len(wipes)}; deaths {len(deaths)} ({", ".join(f"{d[1]}@{(d[0] - t0) / 1000:.0f}s" for d in deaths)}); '
          f'healer mana end {end}/{mx} ({100 * end / mx if mx and end is not None else 0:.0f}%), lowest {low} ({100 * low / mx if mx and low is not None else 0:.0f}%)')
print(f'\n== pooled: Teachings reset hits {pooled["hits"]} of {pooled["impacts"]} impacts ({100 * pooled["hits"] / max(1, pooled["impacts"]):.1f}%); '
      f'stacks consumed {pooled["stacks_consumed"]}, 228649 rows {pooled["r228"]}; Ancient Teachings heal / damage {pooled["at_h"]}/{pooled["at_d"]} '
      f'({100 * pooled["at_h"] / max(1, pooled["at_d"]):.2f}%)')
