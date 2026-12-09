# Latent Cultist burst (1292899) against each Essence Rend (1287434) removal: removal kind (dispel or expiry), the
# bearer's last known position, the burst's source and targets, the 1287264/1287198/1288554 events around it.
# Run: WCL_RAW=<cache dir> python3 -I wcl_burst.py code:fight ...
import sys, os, collections
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from wcl import q
from wcl_nekzali import FQ
PQ = ('query($c:String!,$f:[Int]!,$s:Float,$e:Float,$x:String){reportData{report(code:$c){'
      'events(fightIDs:$f,startTime:$s,endTime:$e,dataType:All,includeResources:true,filterExpression:$x,limit:10000){data nextPageTimestamp}}}}')
IDS = (1287434, 1292899, 1288554, 1287198, 1287264, 1287426, 1287427)
def ev(code, fid, s0, e, x):
    out, s = [], s0
    while s is not None:
        r = q(PQ, {'c': code, 'f': [fid], 's': s, 'e': e, 'x': x})['data']['reportData']['report']['events']
        out += r['data']; s = r['nextPageTimestamp']
    return out
for arg in (sys.argv[1:] if __name__ == "__main__" else []):
    code, fid = arg.split(':'); fid = int(fid)
    rep = q(FQ, {'c': code})['data']['reportData']['report']
    f = next(x for x in rep['fights'] if x['id'] == fid)
    actors = {a['id']: a for a in rep['masterData']['actors']}
    who = lambda i: actors.get(i, {}).get('name', f'player{i}')
    s0 = f['startTime']; t = lambda e: round((e['timestamp'] - s0) / 1000.0, 1)
    out = ev(code, fid, s0, f['endTime'], 'ability.id in (%s)' % ','.join(map(str, IDS)))
    disp = ev(code, fid, s0, f['endTime'], 'type = "dispel" and ability.id = 1287434')
    print(f'=== {code}#{fid} kill={f["kill"]} length={(f["endTime"]-s0)/1000:.1f}s events={len(out)} dispels={len(disp)}')
    applied = {}
    lastpos = {}
    for e in sorted(out + disp, key=lambda e: e['timestamp']):
        a = e.get('abilityGameID'); ty = e['type']
        if 'x' in e and e.get('targetID') is not None and ty == 'damage':
            lastpos[e['targetID']] = (e['x'] / 100.0, e['y'] / 100.0)
        if a == 1287434 and ty == 'applydebuff':
            applied[e['targetID']] = t(e)
        line = None
        if a == 1287434 and ty in ('removedebuff', 'dispel', 'applydebuff'):
            dur = round(t(e) - applied.get(e.get('targetID'), t(e)), 1) if ty == 'removedebuff' else ''
            line = f'{ty} src={who(e.get("sourceID"))} tgt={who(e.get("targetID"))} held={dur} pos={lastpos.get(e.get("targetID"))}'
        elif a == 1287434 and ty == 'damage':
            continue
        elif a in (1292899, 1287198, 1287264, 1287426, 1287427):
            line = f'{a} {ty} src={who(e.get("sourceID"))}({e.get("sourceID")}) tgt={who(e.get("targetID"))} pos={(round(e["x"]/100,1), round(e["y"]/100,1)) if "x" in e else ""} amt={e.get("amount","")}'
        elif a == 1288554 and ty == 'applydebuff':
            line = f'1288554 applydebuff src={who(e.get("sourceID"))}({e.get("sourceID")}) tgt={who(e.get("targetID"))}'
        if line:
            print(f'  {t(e):7.1f} {line}')
    # Summary: each burst damage time against the removals before it; each removal against a burst 4.5-6 s later.
    rem = sorted((t(e), who(e.get('targetID'))) for e in out if e.get('abilityGameID') == 1287434 and e['type'] == 'removedebuff')
    bursts = sorted({t(e) for e in out if e.get('abilityGameID') == 1292899 and e['type'] == 'damage'})
    dsp = ev(code, fid, s0, f['endTime'], 'type = "dispel"')
    dsp = [(t(e), who(e.get('targetID')), e.get('extraAbilityGameID')) for e in dsp if e.get('extraAbilityGameID') == 1287434]
    deaths = ev(code, fid, s0, f['endTime'], 'type = "death"')
    dead = {(who(e.get('targetID'))): t(e) for e in deaths}
    print(f'  dispels of 1287434: {dsp}')
    for b in bursts:
        prior = [(round(b - r, 1), n) for r, n in rem if 0 <= b - r <= 15]
        print(f'  burst damage at {b}: removals before it (s before, bearer) {prior}')
    for r, n in rem:
        hit = [b for b in bursts if 4.5 <= b - r <= 6.0]
        kind = 'dispel' if any(abs(d - r) < 0.2 and dn == n for d, dn, _ in dsp) else ('death' if n in dead and abs(dead[n] - r) < 0.3 else 'other')
        print(f'  removal {r} {n} kind={kind}: burst damage at +4.5..6 s: {hit}')
