from w import *
from g1 import info
SH={241813:'Gath',241808:'Matr',241809:'Year',241814:'Tend',245855:'SPIR',245567:'Effi',241812:'HOARD',241816:'Strk'}
for s in('no','po','qf'):
  for P in mj.load(s+'/p'):
    fs,kl,*_=info(P,0,700)
    sp=sorted([(v[0],u) for u,v in fs.items() if v[1]==245855])
    for a,u in sp:
        b=kl.get(u)
        die=[(t,mem) for t,mem in [(e[0],P['mem'].get(e[1])) for e in P['ev'] if e[2]=='death' and e[3]=='died'] if a-15<=t<=(b or a+110)+2]
        w=[e[0] for e in P['ev'] if e[2]=='wipe' and e[4].get('result')=='detected' and a<=e[0]<=a+140]
        end=b or (min(w) if w else a+110)
        W=(a-15,end)
        eng=C.Counter(SH.get(v[1],v[2][:8]) for q,v in fs.items() if v[0]<=a+15 and kl.get(q,1e9)>a-3 and v[0]>a-100)
        n=[sum(1 for q,v in fs.items() if v[0]<=x and kl.get(q,1e9)>x and v[0]>a-100) for x in (a,a+15,a+30,a+45,a+60)]
        dm=0;tk=0;ot=0
        for t,g,f,y,d,_,_ in P['ev']:
            if t<a:continue
            if t>end:break
            if f=='damage' and y=='done' and d.get('target_entry'): dm+=d.get('amount',0)
            if f=='damage' and y=='taken' and g in P['mem']:
                h=(d.get('health_removed') or 0)/(d.get('max_hp') or 1)
                if P['mem'][g]=='Blood':tk+=h
                else:ot+=h
        L=end-a+1e-3
        print(s,P['s'],round(a),'Spirit life',round(b-a) if b else 'none','wipe' if w else '','n0-60',n,dict(eng),'M/s %.2f'%(dm/1e6/L),'tank/s %.3f oth/s %.3f'%(tk/L,ot/L),[ (round(t),m[:3]) for t,m in die])
