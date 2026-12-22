"""route.py RUN.. - route pulls before The Hoardmonger: when the reference and our parties (median) first struck each, and between those marks the creatures alive and struck a dealer"""
import sys,re; from lib import *
g=open('/home/accoleon/wowmidnight/stacks/active/i1903jq/tree/docs/evidence/i1903ea/guides/den-of-nalorakk.guide').read()
R=load('ref')['ref']; end=R['end']; route={}; rt={}
for m in re.finditer(r'route keystone (\d+) spawn ([\d,]+).*?reference first hit (\d+)-(\d+) s',g):
    n=int(m[1]); 
    if int(m[3])<end: rt[n]=int(m[3]); route.update({int(s):n for s in m[2].split(',')})
print('reference first strikes',sorted(rt.items()),'The Hoardmonger',round(end))
marks=[n for n in sorted(rt)]
runs={'reference +24':[(grid(R,end),rt,end)]}
for r in sys.argv[1:]:
    P=load(r)
    for lv in(20,24):
        L=[]
        for p in P.values():
            if p['level']!=lv: continue
            f={}
            for t,k,K,x in p['rows']:
                if K=='pull.engaged' and x.get('spawn_id') in route: f.setdefault(route[x['spawn_id']],t)
            L.append((grid(p,p['end']),f,p['end'] or p['rows'][-1][0]))
        runs[f'{r} +{lv}']=L
for name,L in runs.items():
    print(name,'| first strike s:',' '.join(f"{n}:{round(st.median(v))}" for n in marks if (v:=[f[n] for G,f,e in L if n in f])))
    # quarters of the route by pulls opened
    q=[0,len(marks)//4,len(marks)//2,3*len(marks)//4,len(marks)]; out=[]
    for i in range(4):
        a=[];s=[];sec=[];low=[]
        for G,f,e in L:
            o=sorted(f.values()); 
            if len(o)<=q[i]: continue
            lo=o[q[i]]; hi=o[q[i+1]] if q[i+1]<len(o) else e
            v=[x for x in G['act'] if lo<=x<hi]
            if not v: continue
            a.append(st.mean(len(G['A'][x]) for x in v)); s.append(st.mean(len(G['S'][k][x]) for k in MEL for x in v)); sec.append(len(v)); low.append(sum(len(G['A'][x])<=3 for x in v))
        out.append(f'{st.median(sec):.0f} s, alive {st.median(a):.1f}, struck {st.median(s):.1f}, 1-3 alive {st.median(low):.0f} s' if a else '-')
    print('    quarters of the pulls:',' | '.join(out))
