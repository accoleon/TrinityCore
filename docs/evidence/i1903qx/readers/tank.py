"""tank.py: the tank's projected loss, own healing and the healing it asks of the others beside the recorded, per fight and per size of the fight."""
import pickle,json,collections as C,statistics as S,math
import os
R=os.environ.get('PK','/home/accoleon/wowmidnight-runtime/evidence/i1903qr/work/p/')
rows=[]
for k in 'aa ab ac ad ba bb bc bd'.split():
    P=pickle.load(open(R+k+'.pkl','rb')); T=[g for g,x in P['mem'].items() if x=='Blood'][0]; dec=None; prev=None
    tk=[(e[0],e[4]) for e in P['ev'] if e[1]==T and e[2]=='damage' and e[3]=='taken']; hl=[(e[0],e[1],e[4]) for e in P['ev'] if e[2]=='heal' and e[3]=='done' and e[4].get('target','').startswith('Kedr')]
    mh=S.median([d['max_hp'] for t,d in tk if d.get('max_hp')])
    decs=[(e[0],e[4]) for e in P['ev'] if e[2]=='pull' and e[3]=='capacity' and e[4].get('result')=='decide']
    dth=[(e[0],P['mem'].get(e[1])) for e in P['ev'] if e[2]=='death' and e[3]=='died']
    boss=[(a,b or 9e9) for n,a,b,*_ in P['enc']]
    for e in P['ev']:
        if e[2]!='pull' or e[3]!='capacity' or e[4].get('result')!='learn' or e[0]>3000: continue
        d=e[4]; b=e[0]; a=b-d['seconds']-1
        if any(x<b and y>a for x,y in boss): continue
        near=min(decs,key=lambda x:abs(x[0]-a))[1]; n=d['seconds']
        raw=d['tank_proj_raw']; reach=prev if prev else near['tank_reach']; prev=d['tank_reach']
        at=min(1.25,max(.45,.45+near['tank_reach_slope']*near['tank_raw']*raw/mh))
        lost=sum(x.get('health_removed',0) for t,x in tk if a<=t<=b)/n
        ownr=sum(x['amount'] for t,g,x in hl if a<=t<=b and g==T)/n; oth=sum(x['effective'] for t,g,x in hl if a<=t<=b and g!=T)/n; ownE=sum(x['effective'] for t,g,x in hl if a<=t<=b and g==T)/n
        own=near['tank_heal_taken']*raw+near['tank_heal_dealt']*d['damage']+near['tank_heal_health']*mh
        rows.append(dict(x=near['tank_raw']*raw/mh,reach=reach,slope=near['tank_reach_slope'],spread=near['tank_spread'],k=k,lv=P['lv'],t=b,n=n,cr=d['creatures_mean'],raw=raw,p=raw*reach*at,lost=lost,own=own,ownr=ownr,ownE=ownE,oth=oth,td=any(m=='Blood' and a<=t<=b for t,m in dth),dd=sum(a<=t<=b for t,m in dth)))
def out(name,q):
    w=sum(r['n'] for r in q)
    if not w: return
    f=lambda x:sum(r[x]*r['n'] for r in q)/w/1e3
    print(f"{name:26} fights {len(q):3} raw {f('raw'):4.0f}k | lost proj {f('p'):4.0f}k rec {f('lost'):4.0f}k ratio {f('lost')/f('p'):.2f} | own healing proj {f('own'):4.0f}k rec {f('ownr'):4.0f}k (effective {f('ownE'):4.0f}k) ratio {f('ownr')/f('own'):.2f} | need proj {max(0,f('p')-f('own')):4.0f}k, others gave {f('oth'):3.0f}k | tank died in {sum(r['td'] for r in q)}")
for lv in(20,24):
    q=[r for r in rows if r['lv']==lv]; out(f'+{lv}',q)
    for a,b in((0,250e3),(250e3,450e3),(450e3,650e3),(650e3,2e6)): out(f'+{lv} raw {a/1e3:.0f}-{b/1e3:.0f}k',[r for r in q if a<=r['raw']<b])
for r in rows:
    if r['lv']==24 and r['raw']>500e3: print(r['k'],round(r['t']),'sec',r['n'],'creatures %.1f'%r['cr'],'raw %d lost %d/%d own %d/%d others %d'%tuple(round(r[x]/1e3) for x in('raw','p','lost','own','ownr','oth')),'deaths',r['dd'])

pickle.dump([dict(r) for r in rows],open(os.environ.get('RO','/tmp/qx/tankrows.pkl'),'wb'))
