"""The draw: ours (first gathers) and the +20 to +25 references. Seconds from the party's first damage."""
from g import *
from t5 import refrows
import pickle,collections as C,statistics as st,math,bisect
RR=pickle.load(open('/tmp/gs/refa.pkl','rb')); o=pickle.load(open('ref_taken.pkl','rb'))
def med(v): return round(st.median(v),1) if v else None
print('REFERENCES')
for x,q in o.items():
    r=RR[x]; t0=r['damage'][0][0]; tk=q['tk']; seen={}; th={}
    for t,p,a,k,am,*_ in r['damage']:
        t-=t0
        if t>60: break
        seen.setdefault(k,(t,p));
        if p==tk: th.setdefault(k,t)
    ts=sorted(v[0] for v in seen.values()); n=len([t for t in ts if t<25])
    t80=ts[int(.8*n)-1] if n else None
    sw=[(t,e) for t,e in q['taken'] if e['abilityGameID']==1 and 0<=t<30 and e['type']=='damage']
    oth=sum(e['targetID']!=tk for t,e in sw)
    pos=C.defaultdict(list)
    for t,p,ty,a,nm,k,xx,yy,cr in r['casts']:
        if xx: pos[p].append((t-t0,xx,yy))
    ds=[]
    for s in range(0,int(t80)+1):
        def at(p):
            v=pos[p]; i=min(range(len(v)),key=lambda j:abs(v[j][0]-s)); return v[i] if abs(v[i][0]-s)<2 else None
        a=at(tk)
        for p in r['players']:
            if p!=tk and a and at(p): b=at(p); ds.append(math.hypot(a[1]-b[1],a[2]-b[2]))
    heal=lambda a,b: sum(e.get('amount',0) for t,e in q['heal'] if e.get('targetID')==tk and a<=t<b)/(b-a)/1e3
    print(x,'+%d'%r['level'],q['pl'][tk]['spec'].split('-')[1],'creatures',n,'80%% struck by %.1f s, last %.1f'%(t80,ts[n-1]),'first by tank %d of %d'%(sum(1 for k,v in seen.items() if v[0]<25 and v[1]==tk),n),'swings on others %d of %d'%(oth,len(sw)),'member distance to tank median',med(ds),'| healing on tank 0-9 s %.0fk/s 9-29 s %.0fk/s'%(heal(0,9),heal(9,29)))
print('OURS')
for q in gathers(1):
    R=q['R'];tk=q['tank'];t0=q['t0'];M=q['p']['members'];fd=q['deaths'][0][0] if q['deaths'] else 1e9
    eng=sorted(t for t,g,k,x,y,d in R if k=='pull.engaged' and t0-1<=t<=t0+40); e0=eng[0]
    ts=[t-e0 for t in eng if t-e0<25]; n=len(ts)
    first={}
    for t,g,k,x,y,d in R:
        if k=='damage.done' and t0<=t<=t0+30 and d.get('target_entry'): first.setdefault(d['target_guid'],(t-e0,M[g]))
    reg=[t for t,g,k,x,y,d in R if k=='pull.chain' and d['result']=='regroup' and t>=t0][0]
    pos={};ds=[];last=0
    for t,g,k,x,y,d in R:
        if e0<=t<=reg and x:
            pos[g]=(x,y)
            if t-last>1 and tk in pos: last=t; ds+=[math.dist(pos[tk],p) for h,p in pos.items() if h!=tk]
    sw=C.Counter(g==tk for t,g,k,x,y,d in R if k=='damage.taken' and d['kind']=='melee' and e0<=t<=min(e0+30,fd))
    tn=[d for t,g,k,x,y,d in R if k=='heal.done' and e0<=t and str(d.get('target','')).startswith('Viad')]
    H=lambda a,b: sum(d['effective']+d['absorbed'] for t,g,k,x,y,d in R if k=='heal.done' and a<=t<b and str(d.get('target','')).startswith('Viad'))/(b-a)/1e3
    print(q['run'],q['party'],'creatures',n,'80%% by %.1f s, last %.1f, regroup %.1f'%(ts[int(.8*n)-1],ts[-1],reg-e0),'first by tank %d of %d'%(sum(v[1]=='Brew' for v in first.values()),len(first)),'swings on others %d of %d'%(sw[False],sw[False]+sw[True]),'member distance',med(ds),'| healing on tank draw %.0fk/s, next 20 s %.0fk/s'%(H(e0,reg),H(reg,min(reg+20,fd))))
