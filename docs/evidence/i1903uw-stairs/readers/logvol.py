"""logvol.py DUMPS...: the stairs in the stored logs (raw dumps): each Warbringer cast (begin, end, interrupted), who the Volley and Primal Echo strike and for what share,
the totems' life and ticks a member, kicks/stuns on the pack, defensives and externals pressed from 5 s before to 5 s after each Primal Echo or Volley,
yards to the tank."""
import pickle,sys,collections as C,statistics as S,json,math
DEF={48792,55233,49028,48707,51052,194679,498,642,31850,86659,6940,1022,633,31821,108271,118038,97462,190456,386208,1966,31224,5277,185311,22812,102342,33206,47788,98008,108280,871,12975,23920,61336,115203,122278,116849,45438,55342,110959,363916,196555,198589,187827,204021,15286,19236,47585,264735,109304,186265,104773,108416}
tot=C.Counter(); shares=C.defaultdict(list); rows=[]
for f in sys.argv[1:]:
    d=pickle.load(open(f,'rb')); T=d['T']; act=d['act']; pl=d['pl']; ab=d['ab']; s=lambda e:(e['timestamp']-d['zero'])/1000
    A=lambda i:act.get(i) or {}; nm=lambda i:(ab[i].get('name') if isinstance(ab.get(i),dict) else ab.get(i)) or str(i)
    spec=lambda i:pl[i]['spec']
    boss={A(i).get('name'):i for i in act}
    dd=T['DamageDone','Friendlies']; sid=next((A(i).get('gameID') for i in act if A(i).get('subType')=='Boss' and 'Sentinel' in (A(i).get('name') or '')),0); sent=[s(e) for e in dd if A(e.get('targetID')).get('gameID')==sid]
    if not sent: print(f,'no sentinel'); continue
    a=max(sent)
    warb=[e for e in dd if A(e.get('targetID')).get('gameID')==245146 and s(e)>a]
    if not warb: print(f,'none');continue
    mobs={245143,245146,245148,245190,245189,245144,245145,245139}
    ev=sorted(s(e) for e in dd if A(e.get('targetID')).get('gameID') in {245143,245146} and s(e)>a)
    t0=ev[0]; e1=t0
    for t in ev:
        if t-e1>12: break
        e1=t
    label=f[f.rindex('log-'):-4]; rid=label[4:]; lvl=json.load(open(f'/home/accoleon/wowmidnight/docs/reference/mplus/den-of-nalorakk/{rid}.json'))['mythic_level']
    ec=[(s(e),e['type'],nm(e['abilityGameID']),e['abilityGameID']) for e in T['Casts','Enemies'] if t0-1<=s(e)<=e1+1 and A(e['sourceID']).get('gameID') in (245146,245148,245143)]
    ints=[(s(e),nm(e['abilityGameID']),nm(e.get('extraAbilityGameID') or 0),spec(e['sourceID']) if e['sourceID'] in pl else '?') for w in ('Friendlies','Enemies') for e in T.get(('Interrupts',w),[]) if t0-1<=s(e)<=e1+1]
    tk=[e for e in T['DamageTaken','Friendlies'] if t0-1<=s(e)<=e1+1 and e.get('targetID') in pl]
    agg=C.defaultdict(lambda:[0,0.0])
    for e in tk:
        n=nm(e['abilityGameID']); m=e.get('maxHitPoints') or 0; am=(e.get('amount') or 0)+(e.get('absorbed') or 0)
        if am: agg[n][0]+=1
        if m>1000: agg[n][1]+=am/m; shares[n].append(100*am/m)
    defs=[(s(e),spec(e['sourceID']).split('-')[-1][:6],nm(e['abilityGameID'])) for e in T['Casts','Friendlies'] if e['type']=='cast' and t0-5<=s(e)<=e1 and e['sourceID'] in pl and e['abilityGameID'] in DEF]
    strikes=[x for x in ec if x[1]=='cast' and ('Volley' in x[2] or 'Echo' in x[2])]
    print(f"== {label} +{lvl} stairs {e1-t0:.0f} s, deaths {[ (round(s(e)-t0),spec(e['targetID'])) for e in T['Deaths','Friendlies'] if t0<=s(e)<=e1+3 and e['targetID'] in pl]}")
    print('   strikes',' '.join(f"{x[2][:12]}@{x[0]-t0:.0f}" for x in strikes),'| totems cast',[round(x[0]-t0) for x in ec if x[1]=='cast' and 'Magma Totem' in x[2]])
    print('   stopped',[(round(t-t0),k,x,p.split('-')[-1]) for t,k,x,p in ints])
    print('   taken (hits, sum of shares of max health)',{k:(v[0],round(v[1],1)) for k,v in sorted(agg.items(),key=lambda q:-q[1][1])[:7]})
    print('   defensives',' '.join(f"{w}:{n}@{t-t0:.0f}" for t,w,n in sorted(defs)))
print('share of maximum health a hit, median / p90 / max, n')
for n,v in sorted(shares.items(),key=lambda q:-len(q[1]))[:12]: v.sort(); print(f"  {n}: {S.median(v):.0f} / {v[int(.9*(len(v)-1))]:.0f} / {v[-1]:.0f}  n {len(v)}")
