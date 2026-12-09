# Summary of wcl-flame-amani-cds.json (11 raid finder kills): Slithering Flame, Intermission Amani damage, healer raid cooldowns.
# Run: python3 -I wcl_findings.py wcl-flame-amani-cds.json > wcl-findings.txt
import sys, json, statistics, collections
ks = json.load(open(sys.argv[1]))
med = lambda v: round(statistics.median(v), 2) if v else None
print('Slithering Flame (1294933)')
print('  hits per kill:', sorted(k['flame_hits'] for k in ks))
print('  source of every hit and debuff:', dict(sum((collections.Counter(k['flame_sources']) for k in ks), collections.Counter())))
print('  periodic ticks / hits:', sum(k['flame_ticks'] for k in ks), '/', sum(k['flame_hits'] for k in ks), '(1 direct hit + 20 ticks per application)')
print('  debuff duration s (median, min, max):', med([k['flame_debuff_duration']['median'] for k in ks]), min(k['flame_debuff_duration']['min'] for k in ks), max(k['flame_debuff_duration']['max'] for k in ks))
print('  median hit:', med([k['flame_hit_amount_median'] for k in ks]))
pp = [p for k in ks for p in k['per_pyre']]
print('  Hungering Pyres:', len(pp), '; soakers per Pyre median', med([p['soakers'] for p in pp]), 'range', min(p['soakers'] for p in pp), '-', max(p['soakers'] for p in pp))
print('  Slithering Flame applications per Pyre: median', med([p['flame_applied'] for p in pp]), '; on soakers', sum(p['flame_on_soakers'] for p in pp),
      '; on non-soakers', sum(p['flame_on_non_soakers'] for p in pp), 'of', sum(p['raid_not_soaking'] for p in pp), 'players not soaking')
print('  applied relative to the Pyre damage, s: median', med([p['first_apply_dt'] for p in pp if p['first_apply_dt'] is not None]),
      'range', min(p['first_apply_dt'] for p in pp if p['first_apply_dt'] is not None), '-', max(p['first_apply_dt'] for p in pp if p['first_apply_dt'] is not None))
print('  per Pyre (t, soakers, applied, not soaking):', [(p['pyre_t'], p['soakers'], p['flame_applied'], p['raid_not_soaking']) for p in pp])
print('  no area: every hit is the debuff on its bearer (no ground spell, no hit outside an application window)')
print()
print('Restless Amani in the Intermission (Ritual of Awakening to Uncoiling)')
for k in ks:
    d = k['int_damage']; a = d.get('Restless Amani', {}); e = d.get('Echo of Jawae', {})
    print(f"  {k['code']}: intermission {k['intermission']}, Amani damaged {k['int_amani_damaged']}, share on Amani {a.get('share', 0)}, "
          f"Amani by role {({r: round(v / 1e6, 1) for r, v in a.get('by_role', {}).items()})}, Echo by role {({r: round(v / 1e6, 1) for r, v in e.get('by_role', {}).items()})}, "
          f"Rite from Amani {k['rite_hits_by_source_int']}")
sh = [k['int_damage'].get('Restless Amani', {}).get('share', 0) for k in ks]
print('  share of Intermission damage on Amani: median', med(sh), 'max', max(sh))
rs = [k['int_role_share_on_amani'].get('ranged', 0) for k in ks]; ms = [k['int_role_share_on_amani'].get('melee', 0) for k in ks]
print('  share of each role\'s Intermission damage on Amani: ranged median', med(rs), 'max', max(rs), '; melee median', med(ms), 'max', max(ms))
print()
print('Healer raid cooldowns (healer casts)')
HEAL = {'Tranquility','Divine Hymn','Revival','Restoral','Spirit Link Totem','Healing Tide Totem','Aura Mastery','Rewind','Power Word: Barrier','Dream Flight','Emerald Communion','Rapture','Evangelism','Incarnation: Tree of Life','Apotheosis',"Invoke Yu'lon",'Invoke Chi-Ji','Ascendance','Flourish','Celestial Conduit','Ultimate Penitence','Symbol of Hope'}
cds = [c for k in ks for c in k['raid_cds'] if c['role'] == 'healer' and c['spell'] in HEAL]
print('  casts:', len(cds), dict(collections.Counter(c['spell'] for c in cds).most_common()))
print('  by stage:', dict(collections.Counter(c['phase'] for c in cds)))
for ev in ('Soulcoil Ignition precast', 'Ritual of Awakening', 'Invoke'):
    v = sorted(c['dt'] for c in cds if c['after'] == ev)
    print(f'  after {ev}: n={len(v)}, s after it: median {med(v)}, {v}')
print('  boss cast timeline (first kill):', ks[0]['boss_timeline'])
print('  Soulcoil Rite direct hits (s) per kill:', [k['rite_direct_hits'] for k in ks])
