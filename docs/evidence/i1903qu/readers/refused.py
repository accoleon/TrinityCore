"""every recorded pull the projection kept from the party's fight, asked again: base, then with the healer's row, the drain first and the rule.
Seconds: the pull's own fight as it was recorded or projected, less what the one fight lasts longer."""
from plib import *
from choose import B,N,fight_at,dc,CH
H=float(sys.argv[1]) if len(sys.argv)>1 else .35; tot=C.Counter(); last={}
boss=C.Counter((P['lv'],m) for P in Q for e in P['ev'] if e[2]=='pull' and e[3]=='leftover' and e[4].get('result')=='refused' for m in re.findall(r'\d+:boss\w*|\w*spikes',e[4].get('why') or ''))
for P in Q:
    s,lv=P['s'],P['lv']; done=set()
    for e in P['ev']:
        d=e[4]
        if not(e[2]=='pull' and e[3]=='leftover' and d.get('result')=='refused'): continue
        m=re.findall(r'(\d+):projection',d.get('why') or '')
        if not m: continue
        t,n=e[0],int(m[0])
        if n in done or n not in ROUTE['blood']: continue
        M=dict([x for x in F['DEC'][s] if x[0]<=t][-1][1]); M2=dict(M); M2['party_heal']=max(M['party_heal'],H*F['MH'][s,'Holy'])
        f=[T(lv,a,0.,1.,h,99) for a,h in fight_at(s,lv,t)]; walk=max(0,(d['beside_yd']-30)/8); nx=[x for x in ROUTE['blood'][n] if x in ENT]
        J=f+[T(lv,ENT[x],walk) for x in nx]; A=[T(lv,ENT[x]) for x in nx]
        b=project(B,s,M,J,walk+4,burst=0.); j=project(N,s,M2,J,walk+4,burst=0.); r=project(N,s,M2,f,0.,burst=0.); a=project(N,s,M2,A,4.,burst=0.)
        if not f: continue
        ap=dc(r)+dc(a); sc=M['max_death_chance']/(.2 if M['beside'] else .25); ad=CH(max(0,dc(j)-ap)) if ap<1e8 else 1; w=CH(dc(j)); k=CH(j['tank']); go='base passes too' if CH(dc(b))<=.2*sc else 'limit' if w<=.2*sc else 'added' if ad<=.05*sc and k<=.2*sc and w<=.35*sc else ''
        sv=r['kill']+a['kill']-j['kill']
        print(s,lv,round(t),f"pull {n} beside {len(f)}: base {CH(dc(b)):.2f} -> {w:.2f} (tank {k:.2f}; apart {CH(dc(r)):.2f} and {CH(dc(a)):.2f}, added {ad:.2f}) scale {sc:.2f} {go or 'refused'}"+(f", kill time saved {sv:.0f} s" if go else ''))
        if go: done.add(n)
        if go and go[0]!='b': tot[lv]+=sv; tot[lv,'n']+=1
print(dict(tot)); print('boss and spike refusals',dict(boss))
# the gathers taken: expected deaths before and after
for lv in(20,24):
    x=[0,0,0]
    for s in F['DEC']:
        if F['LV'][s]!=lv: continue
        for t,d in F['DEC'][s]:
            ps=[int(float(q)) for q in d['route_pulls'].split(',') if q.strip()]
            if any(p not in ROUTE['blood'] for p in ps): continue
            f=[T(lv,a,0.,1.,h,99) for a,h in fight_at(s,lv,t)] if d['beside'] else []
            tg=f+[T(lv,ENT[q],0.,0.,None,i+1) for i,p in enumerate(ps) for q in ROUTE['blood'][p] if q in ENT]; M=dict(d,party_heal=max(d['party_heal'],H*F['MH'][s,'Holy']))
            x[0]+=CH(dc(project(B,s,d,tg,d['proj_draw_s'],lust=d['lust']))); x[1]+=CH(dc(project(N,s,M,tg,d['proj_draw_s'],lust=d['lust']))); x[2]+=1
    print(lv,'gathers',x[2],'deaths expected: base %.1f, changed %.1f'%(x[0],x[1]))
