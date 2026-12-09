# For each Essence Rend (1287434) removal: the bearer's own Latent Cultist area debuff (1288554) applications in the
# 0-5 s and 5-10 s after it, and every 1288554 application anywhere in the raid in those windows.
# Run: WCL_RAW=<cache dir> python3 -I wcl_bearer_area.py code:fight ...
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from wcl import q
from wcl_nekzali import FQ
from wcl_burst import ev
for arg in sys.argv[1:]:
    code, fid = arg.split(':'); fid = int(fid)
    rep = q(FQ, {'c': code})['data']['reportData']['report']
    f = next(x for x in rep['fights'] if x['id'] == fid)
    s0 = f['startTime']; t = lambda e: round((e['timestamp'] - s0) / 1000.0, 1)
    out = ev(code, fid, s0, f['endTime'], 'ability.id in (1287434,1288554)')
    rem = [(t(e), e['targetID']) for e in out if e['abilityGameID'] == 1287434 and e['type'] == 'removedebuff']
    app = [(t(e), e['targetID']) for e in out if e['abilityGameID'] == 1288554 and e['type'] in ('applydebuff', 'refreshdebuff')]
    print(f'=== {code}#{fid}')
    for r, g in rem:
        own_early = [round(a - r, 1) for a, h in app if h == g and 0 <= a - r < 5.0]
        own_late = [round(a - r, 1) for a, h in app if h == g and 5.0 <= a - r < 10.0]
        print(f'  removal {r} bearer {g}: own area debuff +0..5 s {own_early}, +5..10 s {own_late}')
