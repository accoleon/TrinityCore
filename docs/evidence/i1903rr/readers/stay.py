"""stay.py: overlaps beside 6+ living creatures at up to 50 yd, both sets: party damage of the 20 s after the pull was chosen against the 10 s before, by how far the new stand is"""
import pickle,json,lib,math,bisect,statistics as St
S=lib.load('S.pkl'); R=[]
for z in('rg','qz'):
  for k in('aa','ab','ac','ad','ba','bb','bc','bd'):
    P=pickle.load(open(f'/tmp/i1903rm/{z}/{k}.pkl','rb')); ev=[e for e in P['ev'] if e[2]=='pull']; s=S.get(z+k)
    if not s: continue
    T=s.s['pos']['Blood']; tt=[x[0] for x in T]; at=lambda t:T[max(0,bisect.bisect(tt,t)-1)][1:]
    dm=lambda a,b:sum(s.dmg[m].get(i,0) for m in('Blood','Arms','Subtlety','Elemental','Holy') for i in range(int(a),int(b)))/max(1,int(b)-int(a))/1e6
    for n,e in enumerate(ev):
        if e[3]=='leftover' and e[4]['result']=='overlap' and not e[4]['boss']:
            t=e[0]
            if t>=s.n-30: continue
            al=len(s.alive.get(int(t),()))
            if al<6 or e[4]['beside_yd']>int(__import__('sys').argv[1]): continue
            st=next((x for x in ev[n:n+400] if x[3]=='chain' and x[4].get('result')=='stand'),None)
            if not st or st[0]-t>40: continue
            d=math.dist(at(t),(st[4]['x'],st[4]['y'])); died=sum(1 for x in P['ev'] if x[2]=='death' and x[3]=='died' and t<x[0]<t+30 and x[1] in P['mem'])
            R.append((d,z+k,round(t),al,e[4]['beside'],round(e[4]['beside_yd']),dm(t-10,t),dm(t,t+20),dm(st[0],st[0]+15),died))
R.sort()
for r in R: print('%5.0f yd %s %5d s alive %2d + %d at %2d yd  M/s before %.1f, 20 s after the choice %.1f, 15 s from the stand %.1f, deaths %d'%r)
for n,f in(('stand up to 12 yd away',lambda d:d<=12),('13 to 25',lambda d:12<d<=25),('over 25',lambda d:d>25)):
    q=[r for r in R if f(r[0])]
    if q: print(n,len(q),'mean before %.2f after %.2f at the stand %.2f; ratio of the sums %.2f; deaths %d'%(St.mean(r[6] for r in q),St.mean(r[7] for r in q),St.mean(r[8] for r in q),sum(r[7] for r in q)/sum(r[6] for r in q),sum(r[9] for r in q)))
