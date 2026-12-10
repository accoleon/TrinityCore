"""Per-player vs_ref of two encounter reports side by side (the --wcl --json output), matched by name without the
roster suffix. usage: python3 -I vsref_compare.py <before.json> <after.json> <before suffix> <after suffix>"""
import json, sys

a, b, sa, sb = json.load(open(sys.argv[1])), json.load(open(sys.argv[2])), sys.argv[3], sys.argv[4]
TIER = {'Warlock-Affliction', 'Hunter-BeastMastery', 'Hunter-Marksmanship', 'Hunter-Survival', 'Druid-Balance',
        'Monk-Windwalker', 'Monk-Mistweaver', 'DemonHunter-Vengeance', 'Priest-Discipline', 'Rogue-Outlaw'}
def rows(d, suffix):
    return {r['player'][:-len(suffix)]: r for r in d['damage']}
ra, rb = rows(a, sa), rows(b, sb)
print(f"before: {a['encounter'].get('result')} {a['encounter'].get('duration_s')} s; after: {b['encounter'].get('result')} {b['encounter'].get('duration_s')} s")
print(f"{'player':<10} {'spec':<22} {'tier':<4} {'dps_before':>10} {'dps_after':>9} {'vs_ref_before':>13} {'vs_ref_after':>12} {'change':>7}")
for name in sorted(rb, key=lambda n: (rb[n]['spec'] not in TIER, -rb[n].get('vs_ref', 0) + ra.get(n, {}).get('vs_ref', 0))):
    x, y = ra.get(name), rb[name]
    if not x:
        continue
    print(f"{name:<10} {y['spec']:<22} {'yes' if y['spec'] in TIER else '':<4} {x['dps']:>10.0f} {y['dps']:>9.0f} {x['vs_ref']:>13.2f} {y['vs_ref']:>12.2f} {y['vs_ref'] - x['vs_ref']:>+7.2f}")
