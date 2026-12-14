import json,statistics,sys
E=sys.argv[1]
names={1285681:'Soulcoil Ignition',1287426:'Essence Rend',1292036:'Possession Barrage (event)',1284103:'Possession Barrage (cast)',1295397:'Restless Amani',1295124:'Ritual of Awakening',1292248:'Soul Transfer',1289855:'Hungering Pyre',1290003:'Uncoiling',1299673:'Invoke'}
ref={1285681:'3.0',1284103:'34.0',1295124:'42.5',1292248:'68.1, 105.8 (Ritual +25.6, +63.3)',1289855:'78.6, 116.3 (Ritual +36.1, +73.8)',1299673:'139.3 (Stage Two +18.1)'}
for wave in ('after1','after2'):
  d=json.load(open(E+'/'+wave+'/plan-share.json'))
  by={}
  for r in d:
    for c in r['casts']:
      if c['kind']!='cast': continue
      by.setdefault(c['spell'],[]).append(c)
  print(f'{wave}: planned against actual per boss cast, pooled over {len(d)} pulls (seconds; pull = from the pull, phase = from the phase start seen)')
  print(f"{'spell':>8}  {'name':<27} {'n':>3}  {'planned phase s':>15}  {'actual phase s med':>18}  {'|d| pull med/max':>16}  {'|d| phase med/max':>17}  reference (WCL YrXcwT3CxzbGtPQg#1, s into the fight)")
  for s,cs in sorted(by.items(), key=lambda kv: min(c['planned_ms'] for c in kv[1])):
    d1=[abs(c['actual_ms']-c['planned_ms'])/1000 for c in cs]
    d2=[abs(c['phase_actual_ms']-c['phase_planned_ms'])/1000 for c in cs if c['phase_actual_ms'] is not None and c['phase_actual_ms']>=0]
    pp=sorted(set(round(c['phase_planned_ms']/1000,1) for c in cs))
    pa=[c['phase_actual_ms']/1000 for c in cs if c['phase_actual_ms'] is not None and c['phase_actual_ms']>=0]
    pas=f'{statistics.median(pa):.1f}' if pa else 'phase-start cast'
    d2s=f'{statistics.median(d2):6.1f}/{max(d2):5.1f}' if d2 else '-'
    print(f"{s:>8}  {names.get(s,'?'):<27} {len(cs):>3}  {','.join(map(str,pp)):>15}  {pas:>18}  {statistics.median(d1):6.1f}/{max(d1):5.1f}  {d2s:>17}  {ref.get(s,'')}")
  lust=[c for r in d for c in r['casts'] if c['kind']=='lust']
  print('lust: planned at the pull (0.0 s); seen at ' + ', '.join('%.1f' % (c['actual_ms']/1000) for c in lust) + ' s')
  print()
