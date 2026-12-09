# Nek'zali the Soulcoiler (DungeonEncounter 3470) raid finder kills: Slithering Flame (1294933) source, targets and
# timing against each Hungering Pyre; damage on Restless Amani against Echo of Jawae during the Intermission; raid
# healing cooldowns against the boss casts.
# Run: WCL_RAW=<cache dir> WCL_RO=<run 24 wcl-raw> python3 -I wcl_flame_amani_cds.py > wcl-flame-amani-cds.json
import sys, os, json, math, collections, statistics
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
MELEE = {'DeathKnight', 'Rogue', 'Warrior'}
MELEE_SPEC = {('DemonHunter', 'Havoc'), ('DemonHunter', 'Vengeance'), ('Druid', 'Feral'), ('Druid', 'Guardian'), ('Hunter', 'Survival'),
              ('Monk', 'Windwalker'), ('Monk', 'Brewmaster'), ('Paladin', 'Retribution'), ('Paladin', 'Protection'), ('Shaman', 'Enhancement')}
FLAME, PYRE, PYRE_MARK = 1294933, 1289855, 1294742
RAID_CD = {740: 'Tranquility', 64843: 'Divine Hymn', 115310: 'Revival', 388615: 'Restoral', 98008: 'Spirit Link Totem',
           108280: 'Healing Tide Totem', 31821: 'Aura Mastery', 363534: 'Rewind', 62618: 'Power Word: Barrier',
           359816: 'Dream Flight', 370984: 'Emerald Communion', 47536: 'Rapture', 472433: 'Evangelism', 246287: 'Evangelism',
           33891: 'Incarnation: Tree of Life', 200183: 'Apotheosis', 322118: "Invoke Yu'lon", 325197: 'Invoke Chi-Ji',
           114052: 'Ascendance', 197721: 'Flourish', 443028: 'Celestial Conduit', 421453: 'Ultimate Penitence',
           97462: 'Rallying Cry', 196718: 'Darkness', 51052: 'Anti-Magic Zone', 15286: 'Vampiric Embrace', 64901: 'Symbol of Hope'}
BOSS = {1293664: 'Soulcoil Ignition precast', 1285681: 'Soulcoil Ignition', 1295124: 'Ritual of Awakening', 1290003: 'Uncoiling',
        1299673: 'Invoke', 1287426: 'Essence Rend', 1295397: 'Restless Amani', 1292036: 'Possession Barrage',
        1284103: 'Possession Barrage cast', 1292248: 'Soul Transfer', 1289855: 'Hungering Pyre', 1305421: 'Hungering Pyre event'}


def events(code, fid, s, e, t, h):
    out = []
    while s is not None:
        r = q(EQ, {'c': code, 'f': [fid], 's': s, 'e': e, 't': t, 'h': h})['data']['reportData']['report']['events']
        out += r['data']; s = r['nextPageTimestamp']
    return out


def gpos(ev):
    if ev.get('x') is None:
        return None
    return (ev['y'] / 100.0, -ev['x'] / 100.0)


def med(v):
    return round(statistics.median(v), 1) if v else None


def main():
    out = []
    for code, fid in KILLS:
        rep = q(FQ, {'c': code})['data']['reportData']['report']
        f = next(x for x in rep['fights'] if x['id'] == fid)
        s0, e0 = f['startTime'], f['endTime']
        t = lambda ev: round((ev['timestamp'] - s0) / 1000.0, 1)
        npc = {a['id']: a for a in rep['masterData']['actors']}
        pd = q(PQ, {'c': code, 'f': [fid]})['data']['reportData']['report']['playerDetails']['data']['playerDetails']
        role = {}
        for r, lst in pd.items():
            for p in lst:
                spec = (p.get('specs') or [{}])[0].get('spec', '') if p.get('specs') else p.get('spec', '')
                cls = p.get('type', '')
                if r == 'dps':
                    rr = 'melee' if cls in MELEE or (cls, spec) in MELEE_SPEC else 'ranged'
                else:
                    rr = {'tanks': 'tank', 'healers': 'healer'}.get(r, r)
                role[p['id']] = (rr, p['name'], f'{cls}-{spec}')
        hurt = events(code, fid, s0, e0, 'DamageTaken', 'Friendlies')
        taken = events(code, fid, s0, e0, 'DamageTaken', 'Enemies')
        buffs = events(code, fid, s0, e0, 'Buffs', 'Enemies')
        debuffs = events(code, fid, s0, e0, 'Debuffs', 'Friendlies')
        ecasts = events(code, fid, s0, e0, 'Casts', 'Enemies')
        fcasts = events(code, fid, s0, e0, 'Casts', 'Friendlies')
        k = {'code': f'{code}#{fid}', 'length': round((e0 - s0) / 1000, 1), 'raid': len(role)}
        st = {e['abilityGameID']: t(e) for e in buffs if e['type'] == 'applybuff' and e['abilityGameID'] in (1289683, 1290003)}
        ritual, s2 = st.get(1289683), st.get(1290003)
        k['intermission'] = [ritual, s2]

        # Slithering Flame
        fl_dmg = [e for e in hurt if e['abilityGameID'] == FLAME and e['type'] == 'damage']
        fl_deb = [e for e in debuffs if e['abilityGameID'] == FLAME]
        srcs = collections.Counter(npc.get(e.get('sourceID'), {}).get('name', str(e.get('sourceID'))) for e in fl_dmg)
        dsrc = collections.Counter(npc.get(e.get('sourceID'), {}).get('name', str(e.get('sourceID'))) for e in fl_deb)
        k['flame_hits'] = len(fl_dmg)
        k['flame_ticks'] = sum(1 for e in fl_dmg if e.get('tick'))
        k['flame_sources'] = dict(srcs)
        k['flame_debuff_events'] = dict(collections.Counter(e['type'] for e in fl_deb))
        k['flame_debuff_sources'] = dict(dsrc)
        # application durations
        open_ = {}
        durs = []
        for e in fl_deb:
            key = e.get('targetID')
            if e['type'] == 'applydebuff':
                open_[key] = t(e)
            elif e['type'] == 'removedebuff' and key in open_:
                durs.append(round(t(e) - open_.pop(key), 1))
        k['flame_debuff_duration'] = {'median': med(durs), 'min': min(durs) if durs else None, 'max': max(durs) if durs else None, 'n': len(durs)}
        # Pyre soak groups
        pyre = collections.defaultdict(set)
        for ev in hurt:
            if ev['abilityGameID'] == PYRE and ev['type'] == 'damage':
                pyre[round(t(ev))].add(ev['targetID'])
        groups = []
        for tt in sorted(pyre):
            if groups and tt - groups[-1][0] <= 2:
                groups[-1][1].update(pyre[tt])
            else:
                groups.append([tt, set(pyre[tt])])
        pyre_casts = sorted(t(e) for e in ecasts if e['abilityGameID'] in (PYRE,) and e['type'] in ('begincast',))
        k['pyre_begincast'] = pyre_casts
        per = []
        for tt, soak in groups:
            win = [e for e in fl_deb if e['type'] in ('applydebuff', 'refreshdebuff', 'applydebuffstack') and tt - 1 <= t(e) <= tt + 3]
            tg = {e.get('targetID') for e in win}
            hits = [e for e in fl_dmg if tt - 1 <= t(e) <= tt + 12]
            per.append({'pyre_t': tt, 'soakers': len(soak), 'flame_applied': len(tg), 'flame_on_soakers': len(tg & soak),
                        'flame_on_non_soakers': len(tg - soak), 'raid_not_soaking': len(role) - len(soak),
                        'flame_hits_12s': len(hits), 'first_apply_dt': round(min(t(e) for e in win) - tt, 1) if win else None,
                        'roles_applied': dict(collections.Counter(role.get(i, ('?',))[0] for i in tg))})
        k['per_pyre'] = per
        # flame hits outside a Pyre window
        k['flame_hits_outside_pyre'] = sum(1 for e in fl_dmg if not any(tt - 1 <= t(e) <= tt + 12 for tt, _ in groups))
        k['flame_hit_amount_median'] = med([e.get('amount', 0) + e.get('absorbed', 0) for e in fl_dmg])

        # Intermission: damage on Amani against Echo, by role
        def inwin(tt):
            return ritual is not None and ritual <= tt < (s2 if s2 is not None else 1e9)
        dmg = collections.defaultdict(collections.Counter)
        amani_hit = set()
        amani_seen = set()
        for ev in taken:
            tgt = npc.get(ev.get('targetID'), {}).get('name')
            if tgt == 'Restless Amani':
                amani_seen.add((ev.get('targetID'), ev.get('targetInstance')))
            if ev['type'] != 'damage' or tgt not in ('Restless Amani', 'Echo of Jawae', "Nek'zali the Soulcoiler") or not inwin(t(ev)):
                continue
            src = role.get(ev.get('sourceID'), ('pet/other',))[0]
            dmg[tgt][src] += ev.get('amount', 0) + ev.get('absorbed', 0)
            if tgt == 'Restless Amani':
                amani_hit.add(ev.get('targetInstance'))
        tot = {a: sum(c.values()) for a, c in dmg.items()}
        allt = sum(tot.values()) or 1
        k['int_damage'] = {a: {'total': tot[a], 'share': round(tot[a] / allt, 3), 'by_role': dict(c)} for a, c in dmg.items()}
        k['int_amani_damaged'] = len(amani_hit)
        # role split of Amani damage in the Intermission as share of the role's own Intermission damage
        role_tot = collections.Counter()
        for a, c in dmg.items():
            for r, v in c.items():
                role_tot[r] += v
        k['int_role_share_on_amani'] = {r: round(dmg['Restless Amani'][r] / role_tot[r], 3) for r in role_tot if role_tot[r]}
        k['amani_rise_casts'] = [t(e) for e in ecasts if e['abilityGameID'] == 1295397 and e['type'] == 'cast']
        # Rite from Amani (energy via Rite cast by Amani) in the Intermission
        k['rite_hits_by_source_int'] = dict(collections.Counter(npc.get(e.get('sourceID'), {}).get('name', '?') for e in hurt
                                                                 if e['abilityGameID'] == 1288772 and e['type'] == 'damage' and not e.get('tick') and inwin(t(e))))

        # raid cooldowns against the boss casts
        bcasts = sorted((t(e), BOSS[e['abilityGameID']]) for e in ecasts if e['abilityGameID'] in BOSS and e['type'] in ('begincast', 'cast'))
        rite = sorted(t(e) for e in hurt if e['abilityGameID'] == 1288772 and e['type'] == 'damage' and not e.get('tick'))
        cds = []
        for e in fcasts:
            if e['type'] != 'cast' or e['abilityGameID'] not in RAID_CD:
                continue
            tt = t(e)
            prev = [b for b in bcasts if b[0] <= tt and b[1] in ('Soulcoil Ignition precast', 'Soulcoil Ignition', 'Ritual of Awakening', 'Uncoiling', 'Invoke')]
            last = prev[-1] if prev else None
            lr = [r for r in rite if r <= tt]
            cds.append({'t': tt, 'spell': RAID_CD[e['abilityGameID']], 'role': role.get(e.get('sourceID'), ('?',))[0],
                        'after': last[1] if last else None, 'dt': round(tt - last[0], 1) if last else None,
                        'since_rite': round(tt - lr[-1], 1) if lr else None,
                        'phase': 's1' if ritual is None or tt < ritual else ('int' if s2 is None or tt < s2 else 's2')})
        k['raid_cds'] = sorted(cds, key=lambda c: c['t'])
        k['boss_timeline'] = [b for b in bcasts if b[1] in ('Soulcoil Ignition precast', 'Soulcoil Ignition', 'Ritual of Awakening', 'Uncoiling', 'Invoke')]
        k['rite_direct_hits'] = sorted(set(round(r) for r in rite))
        out.append(k)
        print(k['code'], 'done', file=sys.stderr, flush=True)
    json.dump(out, sys.stdout, indent=1, default=list)


if __name__ == '__main__':
    main()
