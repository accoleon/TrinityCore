#!/usr/bin/env python3
"""Per bot: Lightning Bolt / Lava Lash / Stormstrike / Crash Lightning casts per minute (telemetry encounter --player --json
'casts' over the pull's duration), the share of Lava Lash hits carrying Hot Hand 215785 (dmgcalc lines of the bot), and
Ride the Lightning's Chain Lightning 211094 k/s. Retail (YrXcwT3CxzbGtPQg#1, 156.1 s): casts from the archived Casts dump,
Lava Lash hits with 215785 in the event's buffs. args: dmgcalc-log [telemetry-json bot]..."""
import gzip, json, re, sys
CAST = {188196: 'Lightning Bolt', 60103: 'Lava Lash', 17364: 'Stormstrike', 187874: 'Crash Lightning'}
D = '/home/accoleon/wowmidnight/stacks/evidence-archive-2026-12-13/docs/evidence/i1763-enh6/'
c = json.load(open(D + 'retail-enh-casts-resources.json')); d = json.load(open(D + 'retail-enh-damage-resources.json'))
rc = {s: sum(1 for e in c if e['type'] == 'cast' and e['abilityGameID'] == s) / 156.1 * 60 for s in CAST}
ll = [e for e in d if e['type'] == 'damage' and e['abilityGameID'] == 60103]
rhh = sum('215785' in e.get('buffs', '').split('.') for e in ll) / len(ll)
r211 = sum(e.get('amount', 0) + e.get('absorbed', 0) for e in d if e['type'] == 'damage' and e['abilityGameID'] == 211094) / 156.1 / 1000
print('retail: ' + ', '.join(f"{n} {rc[s]:.1f}/min" for s, n in CAST.items()) + f", Lava Lash hits with Hot Hand {100*rhh:.0f}%, 211094 {r211:.1f} k/s")
log = sys.argv[1]
opener = gzip.open if log.endswith('.gz') else open
lines = [l for l in opener(log, 'rt') if 'DmgDone' in l and ' spell 60103 eff 0 ' in l]
args = sys.argv[2:]
for tj, bot in zip(args[::2], args[1::2]):
    j = json.load(open(tj)); dur = j['encounter']['duration_s']
    casts = {s['spell']: s.get('casts') or 0 for s in j['spells'] if s['player'] == bot}
    hits = {s['spell']: s.get('hits') or 0 for s in j['spells'] if s['player'] == bot}
    casts[17364] = casts.get(17364) or hits.get(32175, 0)  # no Stormstrike cast row: its main-hand hits (one per cast on one target)
    amt = {s['spell']: s['amount'] for s in j['spells'] if s['player'] == bot and s['kind'] == 'damage'}
    mine = [l for l in lines if f'owner {bot} ' in l]
    hh = sum('215785:' in l for l in mine) / max(1, len(mine))
    print(f"{bot} ({dur:.0f} s): " + ', '.join(f"{n} {casts.get(s, 0) / dur * 60:.1f}/min" for s, n in CAST.items())
          + f", Lava Lash hits with Hot Hand {100*hh:.0f}% ({len(mine)} hits), 211094 {amt.get(211094, 0) / dur / 1000:.1f} k/s")
