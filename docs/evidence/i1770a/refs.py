import json,glob,sys,statistics
TANK={'Druid-Guardian','DeathKnight-Blood','Paladin-Protection','Warrior-Protection','Monk-Brewmaster','DemonHunter-Vengeance'}
HEAL={'Paladin-Holy','Priest-Holy','Priest-Discipline','Druid-Restoration','Shaman-Restoration','Monk-Mistweaver','Evoker-Preservation'}
rows=[]
for f in sorted(glob.glob(sys.argv[1]+'/*.json')):
  d=json.load(open(f))
  for k in d['kills']:
    ev=[e for e in k['events'] if e['type']=='damage']
    def role(t):
      s=t.split('#')[0]
      return 'tank' if s in TANK else 'heal' if s in HEAL else 'dps'
    dd=[e for e in ev if role(e['target'])=='dps']
    dur=k['duration_s']
    bins={}
    for e in dd:
      b=int(e['t_s']//30)*30; bins[b]=bins.get(b,0)+1
    vict=len({e['target'] for e in dd})
    rows.append((k['report'],k['fight'],dur,len(ev),len(dd),len(dd)/dur*60,vict,sorted(bins.items())))
for r in rows: print('%s#%s dur=%.1f all=%d dd=%d dd/min=%.1f dd_victims=%d bins30s=%s'%r)
dm=[r[5] for r in rows]; dd=[r[4] for r in rows]
print('dd hits range',min(dd),max(dd),'median',statistics.median(dd)); print('dd/min range %.1f-%.1f median %.1f'%(min(dm),max(dm),statistics.median(dm)))
