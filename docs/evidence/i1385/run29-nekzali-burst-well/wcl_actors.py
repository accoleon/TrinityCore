# NPC actors of a report whose name mentions Latent or Cultist, and the events of 1289985 / 1287060 / 1289180 in the fight.
# Run: WCL_RAW=<cache dir> python3 -I wcl_actors.py code:fight ...
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from wcl import q
from wcl_nekzali import FQ
from wcl_burst import ev
for arg in sys.argv[1:]:
    code, fid = arg.split(':'); fid = int(fid)
    rep = q(FQ, {'c': code})['data']['reportData']['report']
    f = next(x for x in rep['fights'] if x['id'] == fid)
    print(code, [a for a in rep['masterData']['actors'] if 'atent' in a['name'] or 'ultist' in a['name'] or 'pirit' in a['name']])
    s0 = f['startTime']
    out = ev(code, fid, s0, f['endTime'], 'ability.id in (1289985,1287060,1289180,1289182,1289183,1289184,1287264)')
    for e in out[:20]:
        print('  ', round((e['timestamp'] - s0) / 1000, 1), e['type'], e.get('abilityGameID'), e.get('sourceID'), e.get('targetID'))
