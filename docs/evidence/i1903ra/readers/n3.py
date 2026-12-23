import pickle,math,statistics as st,collections as C
D={'qr':'/home/accoleon/wowmidnight-runtime/evidence/i1903qr/work/p','qf':'/tmp/qw/qf/p'}
import sys
A=C.defaultdict(list)
for s in('qr','qf'):
  for k in ('aa','ab','ac','ad','ba','bb','bc','bd'):
    P=pickle.load(open(f'{D[s]}/{k}.pkl','rb'));ev=P['ev']
    for nm,a,b,res,h,i in P['enc']:
        if nm!='Nalorakk': continue
        b=b or 1e9
        E=[e for e in ev if a<=e[0]<=b]
        hits=sorted({round(e[0],1) for e in E if e[2]=='damage' and e[3]=='taken' and e[4].get('spell')==1297793})
        ends=[t for j,t in enumerate(hits) if j+1==len(hits) or hits[j+1]-t>3]
        for t in ends:
            for g,w in P['mem'].items():
                w=w[:4]
                if w not in('Arms','Subt'): continue
                wh=[x[0]-t for x in E if x[1]==g and x[2]=='damage' and x[3]=='white' and x[0]>t+.4]
                last=[t-x[0] for x in E if x[1]==g and x[2]=='damage' and x[3]=='white' and x[0]<=t+.4]
                ab=[(round(x[0]-t,1),x[4].get('why'),x[4].get('spell'),x[4].get('result')) for x in E if x[1]==g and t-1<x[0]<t+10 and x[3]=='move_ability']
                v=round(wh[0],1) if wh else None
                A[s,w].append(v)
                if v is None or v>3.5: print(s,k,w,round(t-a,1),'white after',v,'ab',ab)
for x,v in A.items():
    q=[y for y in v if y is not None];print(x,len(v),'median',st.median(q),'mean',st.mean(q),'max',max(q), 'over3.5',sum(y>3.5 for y in q))
