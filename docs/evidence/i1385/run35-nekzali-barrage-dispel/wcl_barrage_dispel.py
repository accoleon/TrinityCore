# Nek'zali the Soulcoiler (DungeonEncounter 3470) raid finder kills: at each Possession Barrage (1284103) who holds the
# boss before and after, the taunts on the boss round the cast and how far the target and the boss move; at each Essence
# Rend (1287434) removal, the time after its application, the dispeller, the bearer's distance from the well and from
# the nearest other player.
# Run: WCL_RAW=<cache dir> WCL_RO=<run 32 wcl-raw>:<run 24 wcl-raw> python3 -I wcl_barrage_dispel.py
import sys, os, json, math, bisect, collections, statistics
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from wcl import q

KILLS = [('4FPYv9xTKHgcLfrM', 2), ('vNkXcCVTYx2p8BZD', 3), ('YrXcwT3CxzbGtPQg', 1), ('w68y9BRMdG3mPXj2', 16), ('RTPdH9cFtjm32CNX', 2),
         ('qpVbc7Xv6MJgtBL2', 21), ('c8N64RMyFKbCwGJD', 2), ('vA1kCT6mPNJVq8yc', 4), ('4XywCMHbAdz9fcKr', 15), ('T39wyHdYvPLpJMRG', 43),
         ('4MAwrvqaP6b1fmpN', 7)]
FQ = 'query($c:String!){reportData{report(code:$c){fights{id encounterID kill startTime endTime size difficulty} masterData{actors(type:"NPC"){id gameID name} abilities{gameID name}}}}}'
EQ = ('query($c:String!,$f:[Int]!,$s:Float,$e:Float,$t:EventDataType,$h:HostilityType){reportData{report(code:$c){'
      'events(fightIDs:$f,startTime:$s,endTime:$e,dataType:$t,hostilityType:$h,includeResources:true,limit:10000){data nextPageTimestamp}}}}')
PQ = 'query($c:String!,$f:[Int]!){reportData{report(code:$c){playerDetails(fightIDs:$f)}}}'
WELL = (204.9, 0.1)
BOSS_ENTRY = 259927
BARRAGE, REND = 1284103, 1287434
TAUNTS = {355: 'Taunt', 62124: 'Hand of Reckoning', 6795: 'Growl', 56222: 'Dark Command', 185245: 'Torment', 115546: 'Provoke'}
DISPELS = {527: 'Purify', 4987: 'Cleanse', 88423: "Nature's Cure", 77130: 'Purify Spirit', 115450: 'Detox', 360823: 'Naturalize',
           2782: 'Remove Corruption', 51886: 'Cleanse Spirit', 213634: 'Purify Disease', 365585: 'Expunge', 32375: 'Mass Dispel'}


def events(code, fid, s, e, t, h):
    out = []
    while s is not None:
        r = q(EQ, {'c': code, 'f': [fid], 's': s, 'e': e, 't': t, 'h': h})['data']['reportData']['report']['events']
        out += r['data']; s = r['nextPageTimestamp']
    return out


def gpos(ev):
    return None if ev.get('x') is None else (ev['y'] / 100.0, -ev['x'] / 100.0)


def med(v):
    return round(statistics.median(v), 1) if v else None


class Track:
    """Each actor's positions over time; `at` is the sample nearest in time within `tol` s."""
    def __init__(self):
        self.p = collections.defaultdict(list)

    def add(self, actor, tt, pos):
        if actor is not None and pos:
            self.p[actor].append((tt, pos))

    def done(self):
        for v in self.p.values():
            v.sort()

    def at(self, actor, tt, tol=1.5):
        v = self.p.get(actor)
        if not v:
            return None
        i = bisect.bisect_left(v, (tt,))
        best = None
        for j in (i - 1, i):
            if 0 <= j < len(v) and abs(v[j][0] - tt) <= tol and (best is None or abs(v[j][0] - tt) < abs(best[0] - tt)):
                best = v[j]
        return best[1] if best else None


def d(a, b):
    return round(math.hypot(a[0] - b[0], a[1] - b[1]), 1) if a and b else None


def main():
    out = []
    for code, fid in KILLS:
        rep = q(FQ, {'c': code})['data']['reportData']['report']
        f = next(x for x in rep['fights'] if x['id'] == fid)
        s0, e0 = f['startTime'], f['endTime']
        t = lambda ev: round((ev['timestamp'] - s0) / 1000.0, 2)
        npc = {a['id']: a for a in rep['masterData']['actors']}
        boss_ids = {i for i, a in npc.items() if a.get('gameID') == BOSS_ENTRY}
        pd = q(PQ, {'c': code, 'f': [fid]})['data']['reportData']['report']['playerDetails']['data']['playerDetails']
        role = {p['id']: {'tanks': 'tank', 'healers': 'healer'}.get(r, 'dps') for r, lst in pd.items() for p in lst}
        hurt = events(code, fid, s0, e0, 'DamageTaken', 'Friendlies')
        taken = events(code, fid, s0, e0, 'DamageTaken', 'Enemies')
        debuffs = events(code, fid, s0, e0, 'Debuffs', 'Friendlies')
        ecasts = events(code, fid, s0, e0, 'Casts', 'Enemies')
        fcasts = events(code, fid, s0, e0, 'Casts', 'Friendlies')
        tr = Track()
        for ev in hurt + taken:
            if ev.get('resourceActor') == 2:
                tr.add(ev.get('targetID'), t(ev), gpos(ev))
        for ev in fcasts:
            if ev.get('resourceActor') == 1 or (ev['type'] == 'cast' and ev.get('x') is not None and ev.get('resourceActor') != 2):
                tr.add(ev.get('sourceID'), t(ev), gpos(ev))
        tr.done()
        boss = next((i for i in boss_ids if tr.p.get(i)), None)
        # The boss's melee target over time (her auto attacks).
        melee = sorted((t(ev), ev.get('targetID')) for ev in hurt if ev.get('sourceID') in boss_ids and ev['abilityGameID'] == 1)

        def holder(tt, after):
            if after:
                nxt = [m for m in melee if m[0] >= tt]
                return nxt[0] if nxt else (None, None)
            prv = [m for m in melee if m[0] <= tt]
            return prv[-1] if prv else (None, None)

        k = {'code': f'{code}#{fid}', 'length': round((e0 - s0) / 1000, 1), 'barrages': [], 'rends': []}
        begins = sorted(t(ev) for ev in ecasts if ev['abilityGameID'] == BARRAGE and ev['type'] == 'begincast')
        ends = sorted((t(ev), ev.get('targetID')) for ev in ecasts if ev['abilityGameID'] == BARRAGE and ev['type'] == 'cast')
        auras = sorted((t(ev), ev.get('targetID')) for ev in debuffs if ev['abilityGameID'] == BARRAGE and ev['type'] == 'applydebuff')
        taunts = sorted((t(ev), ev.get('sourceID'), TAUNTS[ev['abilityGameID']]) for ev in fcasts
                        if ev['type'] == 'cast' and ev['abilityGameID'] in TAUNTS and ev.get('targetID') in boss_ids)
        for b in begins:
            end = next((e for e in ends if b <= e[0] <= b + 8), None)
            aura = next((a for a in auras if b <= a[0] <= b + 9), None)
            target = (end or aura or (None, None))[1]
            t_end = end[0] if end else b + 6
            h_before = holder(b - 0.01, False)
            h_after = holder(t_end + 0.5, True)
            near = [(round(tt - b, 1), who, name, who == target) for tt, who, name in taunts if b - 3 <= tt <= t_end + 6]
            boss_pos = [tr.at(boss, b + dt, 2.0) for dt in (0, 2, 4, 6, 8, 10)]
            tgt_pos = [tr.at(target, b + dt, 1.5) for dt in (0, 2, 4, 6, 7, 8)]
            others = [pid for pid in role if pid != target]
            near_at_end = [d(tr.at(target, t_end + 1, 1.0), tr.at(o, t_end + 1, 1.0)) for o in others]
            near_at_end = [x for x in near_at_end if x is not None]
            k['barrages'].append({
                't': b, 'cast_s': round(t_end - b, 1), 'target': target, 'target_role': role.get(target),
                'holder_before': h_before[1], 'target_held_boss': h_before[1] == target,
                'holder_after': h_after[1], 'holder_after_dt': round(h_after[0] - b, 1) if h_after[0] is not None else None,
                'taunts_dt': near,
                'boss_well_yd': [d(p, WELL) for p in boss_pos],
                'target_well_yd': [d(p, WELL) for p in tgt_pos],
                'target_moved_yd': d(tgt_pos[0], next((p for p in reversed(tgt_pos) if p), None)),
                'target_boss_yd': [d(tp, bp) for tp, bp in zip(tgt_pos, boss_pos)],
                'nearest_other_at_tick_yd': min(near_at_end) if near_at_end else None,
            })
        # Essence Rend removals.
        applied = {}
        dispel_casts = sorted((t(ev), ev.get('sourceID'), DISPELS[ev['abilityGameID']], ev.get('targetID')) for ev in fcasts
                              if ev['type'] == 'cast' and ev['abilityGameID'] in DISPELS)
        deaths = {}
        for ev in hurt:
            if ev.get('overkill') and ev.get('targetID') in role:
                deaths.setdefault(ev['targetID'], t(ev))
        for ev in sorted(debuffs, key=lambda e: e['timestamp']):
            if ev['abilityGameID'] != REND:
                continue
            who = ev.get('targetID')
            if ev['type'] == 'applydebuff':
                applied[who] = t(ev)
            elif ev['type'] == 'removedebuff' and who in applied:
                ta, tt = applied.pop(who), t(ev)
                disp = next((x for x in dispel_casts if abs(x[0] - tt) <= 0.3 and x[3] == who), None)
                kind = 'dispel' if disp else ('death' if who in deaths and abs(deaths[who] - tt) < 0.5 else
                                              ('expire' if tt - ta >= 14.5 else 'removed'))
                pos = tr.at(who, tt, 2.0)
                others = [tr.at(o, tt, 1.5) for o in role if o != who]
                dists = sorted(x for x in (d(pos, o) for o in others) if x is not None)
                apos = tr.at(who, ta, 2.0)
                bpos = tr.at(boss, tt, 3.0)
                side = None
                if pos and bpos:
                    a1 = math.atan2(pos[1] - WELL[1], pos[0] - WELL[0])
                    a2 = math.atan2(bpos[1] - WELL[1], bpos[0] - WELL[0])
                    side = round(abs(math.degrees(math.remainder(a1 - a2, 2 * math.pi))))
                dpos = tr.at(disp[1], tt, 1.5) if disp else None
                k['rends'].append({'applied': ta, 'held_s': round(tt - ta, 1), 'kind': kind, 'bearer_role': role.get(who),
                                   'dispeller': disp[2] if disp else None, 'self': bool(disp and disp[1] == who),
                                   'well_yd': d(pos, WELL), 'well_yd_at_apply': d(apos, WELL),
                                   'nearest_other_yd': dists[0] if dists else None, 'within_8yd': sum(1 for x in dists if x < 8),
                                   'bearing_from_boss_deg': side, 'dispeller_yd': d(pos, dpos)})
        out.append(k)
        print(k['code'], 'done', file=sys.stderr, flush=True)

    # Summary.
    bars = [b for k in out for b in k['barrages']]
    rends = [r for k in out for r in k['rends']]
    lines = []
    lines.append(f'Possession Barrage: {len(bars)} casts in {len(out)} kills')
    lines.append(f'  target role: {dict(collections.Counter(b["target_role"] for b in bars))}; target held the boss at cast start: '
                 f'{sum(b["target_held_boss"] for b in bars)}')
    held = [b for b in bars if b['target_held_boss']]
    swapped = [b for b in held if b['holder_after'] not in (None, b['target'])]
    lines.append(f'  of those, the boss on another player after the cast: {len(swapped)} of {len(held)}')
    tdt = [x[0] for b in held for x in b['taunts_dt'] if not x[3]]
    lines.append(f'  taunts by another player, s after cast start: median {med(tdt)} {sorted(tdt)}')
    first = [min((x[0] for x in b['taunts_dt'] if not x[3]), default=None) for b in held]
    lines.append(f'  first taunt per Barrage (s after start): {first}')
    lines.append(f'  target moved during the cast (yd): median {med([b["target_moved_yd"] for b in held if b["target_moved_yd"] is not None])} '
                 f'{sorted(b["target_moved_yd"] for b in held if b["target_moved_yd"] is not None)}')
    bw = [x for b in bars for x in b['boss_well_yd'] if x is not None]
    lines.append(f'  boss from the well 0-10 s after cast start: median {med(bw)} max {max(bw) if bw else None}')
    tb = [b['target_boss_yd'][4] for b in held if b['target_boss_yd'][4] is not None]
    lines.append(f'  target from the boss at the first tick (+7 s): median {med(tb)} {sorted(tb)}')
    no = [b['nearest_other_at_tick_yd'] for b in held if b['nearest_other_at_tick_yd'] is not None]
    lines.append(f'  nearest other player from the target at +1 s after the cast: median {med(no)} {sorted(no)}')
    lines.append(f'Essence Rend: {len(rends)} removals: {dict(collections.Counter(r["kind"] for r in rends))}')
    dsp = [r for r in rends if r['kind'] == 'dispel']
    lines.append(f'  dispelled, s after application: median {med([r["held_s"] for r in dsp])} {sorted(r["held_s"] for r in dsp)}')
    lines.append(f'  dispelled by: {dict(collections.Counter(r["dispeller"] for r in dsp))}; self: {sum(r["self"] for r in dsp)}')
    lines.append(f'  bearer from the well at the dispel: median {med([r["well_yd"] for r in dsp if r["well_yd"]])} '
                 f'{sorted(r["well_yd"] for r in dsp if r["well_yd"])}')
    lines.append(f'  bearer from the well at application: median {med([r["well_yd_at_apply"] for r in dsp if r["well_yd_at_apply"]])}')
    lines.append(f'  nearest other player at the dispel: median {med([r["nearest_other_yd"] for r in dsp if r["nearest_other_yd"] is not None])} '
                 f'{sorted(r["nearest_other_yd"] for r in dsp if r["nearest_other_yd"] is not None)}')
    lines.append(f'  players within 8 yd at the dispel: {dict(collections.Counter(r["within_8yd"] for r in dsp))}')
    lines.append(f'  bearer bearing from the well against the boss bearing (deg, 0 = the boss side): {sorted(r["bearing_from_boss_deg"] for r in dsp if r["bearing_from_boss_deg"] is not None)}')
    lines.append(f'  dispeller from the bearer (yd): {sorted(r["dispeller_yd"] for r in dsp if r["dispeller_yd"] is not None)}')
    exp = [r for r in rends if r['kind'] == 'expire']
    lines.append(f'  expired: bearer from the well {sorted(r["well_yd"] for r in exp if r["well_yd"])}')
    json.dump(out, open(os.path.join(os.path.dirname(os.path.abspath(__file__)), 'wcl-barrage-dispel.json'), 'w'), indent=1, default=list)
    print('\n'.join(lines))


if __name__ == '__main__':
    main()
