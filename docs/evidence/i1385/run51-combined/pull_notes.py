# One Nek'zali pull from the bot event log: the encounter_note rows (stages and energy, Soulcoil Rite by source, Restless
# Amani at the well, Hungering Pyre soakers and Slithering Flame, Essence Rend dispelled against expired, raid cooldowns),
# Slithering Flame hits, deaths by spell, and the melee and tank stand samples (distance to the boss, in its melee reach).
# Run: python3 -I pull_notes.py <bots-events.sqlite> <encounter id> [--json]
import sys, json, sqlite3, collections, statistics

HEALER_RAID_CD = {31821: 'Aura Mastery', 62618: 'Power Word: Barrier', 64843: 'Divine Hymn', 108280: 'Healing Tide Totem',
                  98008: 'Spirit Link Totem', 115310: 'Revival', 388615: 'Restoral', 740: 'Tranquility', 359816: 'Dream Flight',
                  363534: 'Rewind', 374227: 'Zephyr', 443028: 'Celestial Conduit', 325197: 'Invoke Chi-Ji', 322118: "Invoke Yu'lon",
                  200183: 'Apotheosis', 114052: 'Ascendance', 472433: 'Evangelism', 246287: 'Evangelism', 47536: 'Rapture',
                  370984: 'Emerald Communion', 197721: 'Flourish', 33891: 'Incarnation: Tree of Life'}
LUST = {2825: 'Bloodlust', 32182: 'Heroism', 80353: 'Time Warp', 390386: 'Fury of the Aspects', 264667: 'Primal Rage'}


def main():
    db = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True)
    db.row_factory = sqlite3.Row
    eid = int(sys.argv[2])
    e = db.execute('SELECT * FROM encounter WHERE id = ?', (eid,)).fetchone()
    dur = (e['ended_ms'] - e['opened_ms']) / 1000.0
    out = {'encounter': eid, 'instance': e['instance_id'], 'result': e['result'], 'duration_s': round(dur, 1)}
    notes = [dict(r) for r in db.execute('SELECT t_ms, key, value, text FROM encounter_note WHERE encounter = ? ORDER BY t_ms', (eid,))]
    stages = [(round(n['t_ms'] / 1000, 1), n['text']) for n in notes if n['key'] == 'stage']
    out['stages'] = stages
    st = {}
    for t, text in stages:
        to = text.split(' -> ')[1].split(' at ')[0]
        st.setdefault(to, t)
    s1_end = st.get('Intermission', dur)
    int_end = st.get('Stage Two', dur) if 'Intermission' in st else None
    out['stage_lengths_s'] = {'Stage One': round(s1_end, 1),
                              'Intermission': round(int_end - s1_end, 1) if int_end is not None else None,
                              'Stage Two': round(dur - st['Stage Two'], 1) if 'Stage Two' in st else None}
    out['rite_by_source'] = dict(collections.Counter(n['text'].split(' in ')[0] for n in notes if n['key'] == 'rite'))
    out['rite_by_source_and_stage'] = dict(collections.Counter(n['text'].split(',')[0] for n in notes if n['key'] == 'rite'))
    out['amani_at_well'] = dict(collections.Counter(n['text'] for n in notes if n['key'] == 'amani_at_well'))
    out['amani_at_well_times'] = [round(n['t_ms'] / 1000, 1) for n in notes if n['key'] == 'amani_at_well']
    out['uncoiled_rage'] = [(round(n['t_ms'] / 1000, 1), n['text']) for n in notes if n['key'] == 'uncoiled_rage']
    out['hungering_pyre'] = [(round(n['t_ms'] / 1000, 1), n['text']) for n in notes if n['key'] == 'hungering_pyre']
    er = collections.Counter('dispelled' if n['value'] else 'expired' for n in notes if n['key'] == 'essence_rend')
    out['essence_rend'] = dict(er)
    cds = []
    for n in notes:
        if n['key'] != 'cooldown':
            continue
        sid = int(n['value'])
        if sid in HEALER_RAID_CD or sid in LUST:
            t = n['t_ms'] / 1000
            stage = 'Stage Two' if 'Stage Two' in st and t >= st['Stage Two'] else ('Intermission' if 'Intermission' in st and t >= st['Intermission'] else 'Stage One')
            cds.append((round(t, 1), stage, HEALER_RAID_CD.get(sid) or LUST.get(sid), n['text']))
    out['raid_cooldowns'] = cds
    out['raid_cooldown_spells'] = dict(collections.Counter(c[2] for c in cds))
    members = {r[0] for r in db.execute('SELECT name FROM encounter_player WHERE encounter = ?', (eid,))}
    # the rotation's group cooldown claims (a rule that reads group_cooldown_claimed) in the pull's window
    gc = db.execute("SELECT e.t, b.name, e.payload FROM event e LEFT JOIN bot b ON b.guid = e.guid WHERE e.subsystem = 'Combat' "
                    "AND e.feature = 'timeline' AND e.type = 'group_cooldown' AND e.t BETWEEN ? AND ? ORDER BY e.t",
                    (e['opened_ms'], e['ended_ms'])).fetchall()
    out['group_cooldown_claims'] = [(round((r['t'] - e['opened_ms']) / 1000, 1), r['name'], json.loads(r['payload']).get('spell_name'),
                                     json.loads(r['payload']).get('members_deadly')) for r in gc if r['name'] in members]
    # Slithering Flame hits and deaths by spell from the report rows
    flame = db.execute("SELECT SUM(hits), SUM(amount), COUNT(DISTINCT guid) FROM encounter_spell WHERE encounter = ? AND spell = 1294933 AND kind = 'taken'", (eid,)).fetchone()
    out['slithering_flame'] = {'hits': flame[0] or 0, 'amount': flame[1] or 0, 'victims': flame[2] or 0}
    deaths = db.execute('SELECT t_ms, spell FROM encounter_death WHERE encounter = ? ORDER BY t_ms', (eid,)).fetchall()
    out['deaths'] = len(deaths)
    out['deaths_by_spell'] = dict(collections.Counter(d['spell'] for d in deaths))
    # stand samples of this pull (melee and tank in reach of the boss in Stage One)
    rows = db.execute("SELECT t, payload FROM event WHERE subsystem = 'Combat' AND feature = 'encounter' AND type = 'stand_sample' "
                      "AND t BETWEEN ? AND ?", (e['opened_ms'], e['ended_ms'])).fetchall()
    by = collections.defaultdict(list)
    for r in rows:
        p = json.loads(r['payload'])
        if p.get('encounter') != 3470:
            continue
        ph = 's1' if (r['t'] - e['opened_ms']) / 1000 < s1_end else 'later'
        by[(p['role'], ph)].append(p)
    stand = {}
    for (role, ph), v in sorted(by.items()):
        stand[f'{role}/{ph}'] = {'n': len(v), 'boss_yd_median': round(statistics.median(x['boss_yd'] for x in v), 1),
                                 'well_yd_median': round(statistics.median(x['no_go_yd'] for x in v), 1),
                                 'boss_well_yd_median': round(statistics.median(x['boss_no_go_yd'] for x in v), 1),
                                 'in_reach_pct': round(100.0 * sum(1 for x in v if x.get('boss_in_reach')) / len(v), 1) if 'boss_in_reach' in v[0] else None,
                                 'on_boss_pct': round(100.0 * sum(1 for x in v if x.get('on_boss')) / len(v), 1) if 'on_boss' in v[0] else None,
                                 'in_reach_when_on_boss_pct': round(100.0 * sum(1 for x in v if x.get('on_boss') and x.get('boss_in_reach')) / max(1, sum(1 for x in v if x.get('on_boss'))), 1)}
    out['stand'] = stand
    if '--json' in sys.argv:
        print(json.dumps(out, indent=1))
        return
    for k, v in out.items():
        if isinstance(v, (list, dict)) and len(json.dumps(v)) > 110:
            print(f'{k}:')
            for x in (v.items() if isinstance(v, dict) else v):
                print('   ', x)
        else:
            print(f'{k}: {v}')


if __name__ == '__main__':
    main()
