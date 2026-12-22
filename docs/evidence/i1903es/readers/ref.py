"""The Restoration Shaman of each cached timed run: every hit taken (spell, source, unmitigated, net, absorbed, health before), its own defensive casts with health, deaths. Writes ref.pkl."""
import sys; sys.path.insert(0,'/tmp/i1903en'); import refs,glob,json,collections,pickle
out=[]
for f in sorted(glob.glob('/home/accoleon/wowmidnight/docs/reference/mplus/den*/*.json')):
    i=f.split('/')[-1][:-5]; j=json.load(open(f))
    R=refs.get(i); pl=R.players(); h=[x for x in R.by_role('healer') if pl[x]['spec']=='Shaman-Restoration']
    if not h: continue
    h=h[0]; actors,ab=R.master()
    dt=[e for e in R.events('DamageTaken',check=False)]
    ca=[e for e in R.events('Casts',check=False) if e.get('sourceID')==h]
    dd=[e for e in R.events('Deaths',check=False)]
    en=lambda a: actors.get(a,{}).get('name')
    tank=R.by_role('tank')[0]
    hits=[dict(t=R.fs(e['timestamp']),spell=e.get('abilityGameID'),name=ab.get(e.get('abilityGameID')),src=en(e.get('sourceID')),inst=(e.get('sourceID'),e.get('sourceInstance',0)),un=e.get('unmitigatedAmount',0),amt=e.get('amount',0),abs=e.get('absorbed',0),mit=e.get('mitigated',0),hp=e.get('hitPoints'),mx=e.get('maxHitPoints'),buffs=e.get('buffs'),hit=e.get('hitType'),tick=e.get('tick'),over=e.get('overkill',0),tgt=e.get('targetID')) for e in dt if e['type']=='damage']
    lvl=j.get('mythic_level') or j.get('level') or (j.get('run') or {}).get('mythic_level')
    out.append(dict(id=i,level=lvl,healer=h,tank=tank,end=(R.end_ms-R.start_ms)/1000,hits=hits,casts=[(R.fs(e['timestamp']),e['type'],e['abilityGameID'],ab.get(e['abilityGameID']),e.get('hitPoints'),e.get('maxHitPoints'),e.get('targetID')) for e in ca],deaths=[(R.fs(e['timestamp']),e.get('targetID')) for e in dd],pulls=(R.record or {}).get('pulls'),pos=None,players={k:v['spec'] for k,v in pl.items()}))
    H=[x for x in hits if x['tgt']==h]
    print(i,lvl,len(H),'maxhp',max([x['mx'] or 0 for x in H] or [0]),'buffs' , H[0]['buffs'] if H else None, 'healer kills',[ (round(x['t']),x['name'],x['src']) for x in H if x['over']>0], 'deaths',out[-1]['deaths'][:5])
pickle.dump(out,open('/tmp/i1903es/ref.pkl','wb'))
