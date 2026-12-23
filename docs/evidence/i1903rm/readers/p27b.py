# party damage a second at pull 27 by what goes on: tombs standing, the wind blowing (shelter), neither; seconds with every member alive and at most 4 creatures besides tombs
import pickle,collections as C,statistics as S
E3=(241869,241876,241911); tot=C.defaultdict(lambda:[0,0.])
for s in('qr','qz','rg'):
    for k in('aa','ab','ac','ad','ba','bb','bc','bd'):
        P=pickle.load(open(f'{s}/{k}.pkl','rb')); mem=P['mem']; EV=P['ev']; lv='+20' if k[0]=='a' else '+24'
        dec=[e[0] for e in EV if e[2]=='pull' and e[3]=='capacity' and e[4].get('result')=='decide' and '27.0' in str(e[4].get('route_pulls'))]
        if not dec: continue
        t0=dec[-1]+12; last=[e[0] for e in EV if e[2]=='damage' and e[3]=='done' and t0<e[0]<t0+400 and e[4].get('target_entry') in E3]
        if not last: continue
        t1=max(last); f={};l={};big={}
        for e in EV:
            if e[2]=='damage' and e[3]=='done' and t0-60<=e[0]<=t1+5:
                g=e[4]['target_guid']; f.setdefault(g,e[0]); l[g]=e[0]; big[g]=e[4].get('target_entry')
        dead=set(); dd=[(e[0],e[1],e[3]) for e in EV if e[2]=='death' and e[3] in('died','revived')]
        phase=[(e[0],e[4]['phase']) for e in EV if e[2]=='shelter' and e[3]=='phase' and e[4].get('phase')]
        dm=C.Counter()
        for e in EV:
            if e[2]=='damage' and e[3]=='done' and t0<=e[0]<=t1 and mem.get(e[1]) in('Arms','Elemental','Subtlety'): dm[int(e[0])]+=e[4]['amount']
        for t in range(int(t0),int(t1)):
            down={g for a,g,x in dd if x=='died' and a<=t and not any(y=='revived' and a<b<=t and h==g for b,h,y in dd)}
            if down: continue
            live=[g for g in f if f[g]<=t<=l[g]]; tomb=sum(big[g]==246591 for g in live); n=len(live)-tomb
            if not 2<=n<=4: continue
            ph=[p for a,p in phase if a<=t]; w=ph[-1] if ph else 'none'
            for key in((lv,'tombs stand' if tomb else 'no tomb'),(lv,'phase '+w)): tot[key][0]+=1; tot[key][1]+=dm[t]
for k,v in sorted(tot.items()): print(*k,v[0],'s, the three dealers %.0fk a second'%(v[1]/v[0]/1e3))
