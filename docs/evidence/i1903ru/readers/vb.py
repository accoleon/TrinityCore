"""Vampiric Blood against the stand: its length, the last creature's arrival (melee blow) and the hardest 5 s of the tank after the stand, cast now, at the stand and 3 s before"""
import pickle,statistics as S,json
from collections import Counter,defaultdict
G=pickle.load(open('/home/accoleon/wowmidnight-runtime/evidence/i1903ru/gathers-blows.pkl','rb')); q=lambda v,p:round(sorted(v)[int(len(v)*p)],1) if v else None
for side in('logs','ours'):
    L=[g for g in G if g['side']==side]
    dur=Counter(); 
    for g in L:
        if side=='ours':
            for a in g['auras']:
                if a[2]==55233 and a[4]: dur[round(a[4]/1000)]+=1
        else:
            up=None
            for a in g['auras']:
                if a[2]==55233 and a[1]=='applybuff': up=a[0]
                if a[2]==55233 and a[1]=='removebuff' and up: dur[round(a[0]-up)]+=1; up=None
    last=[];hard=[];cov=defaultdict(list); share=defaultdict(list)
    for g in L:
        b=g['stand']; T=[x for x in g['T'] if b-3<=x[0]<=b+15]
        fb={}
        for t,k,d,s in g['T']:
            if s==1: fb.setdefault(k,t)
        l=[t-b for k,t in fb.items() if t>b]; last.append(max(l) if l else 0.)
        if not T: continue
        w=[(sum(x[2] for x in T if b+o<=x[0]<b+o+5),o) for o in[i*.5 for i in range(-4,21)]]; m,o=max(w); hard.append(o)
        tot=sum(x[2] for x in T if x[0]>=b)
        for nm,st in(('3 s before',-3),('at the stand',0),('2 s after',2)):
            for D in(10,14):
                cov[nm,D].append(st<=o+0.5 and o+5<=st+D+.5); share[nm,D].append(sum(x[2] for x in T if b+st<=x[0]<b+st+D)/max(1,sum(x[2] for x in T)))
    print(side,len(L),'length',dict(dur.most_common(8)),'last first blow after the stand p50/75/90',q(last,.5),q(last,.75),q(last,.9),'hardest 5 s begin p25/50/75',q(hard,.25),q(hard,.5),q(hard,.75))
    print('   hardest 5 s covered',{k:round(sum(v)/len(v),2) for k,v in cov.items()},'share of the hits from 3 s before to 15 s after covered',{k:round(S.mean(v),2) for k,v in share.items()})
print('start against the stand: hardest 5 s covered, hits covered of those from 3 s before to 15 s after, for a 14 s aura')
for side in('logs','ours','ours party stand'):
    L=[g for g in G if g['side']==side.split()[0]]
    if 'party' in side: L=[g for g in L if any(d.get('result')=='regroup' and g['contact']<=t<=g['stand']+1 for t,d in g['rows'])]
    out=[]
    for st in(-4,-3,-2,-1.5,-1,-.5,0,1,2,3):
        c=[];s=[]
        for g in L:
            b=g['stand']; T=[x for x in g['T'] if b-3<=x[0]<=b+15]
            if not T: continue
            m,o=max((sum(x[2] for x in T if b+o<=x[0]<b+o+5),o) for o in[i*.5 for i in range(-4,21)])
            c.append(st<=o+.5 and o+5<=st+14.5); s.append(sum(x[2] for x in T if b+st<=x[0]<b+st+14)/max(1,sum(x[2] for x in T)))
        out.append(f'{st}: {S.mean(c):.2f}/{S.mean(s):.2f}')
    print(side,len(L),' | '.join(out))
print([a for g in G if g['side']=='ours' for a in g['auras'] if a[2]==55233][:4])
