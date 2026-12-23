"""removed.py: what each learned fight counted as taken from the creatures beside the damage the members dealt in it (net of shields), and creatures alive by its count beside ours"""
import json,sqlite3,collections as C,statistics as st
from gap import S,tot
import lib
db=sqlite3.connect('file:rg.sqlite?immutable=1',uri=True); R=[]
for k in sorted(k for k in S if k[:2]=='rg'):
    s=S[k]; T=tot(s); cum=[0]
    for i in range(s.n): cum.append(cum[-1]+sum(s.dmg[q].get(i,0) for q in lib.SPECS))
    prev=None
    for t,p in db.execute("select t,payload from event where run_id=2 and feature='pull' and type='capacity' and t between ? and ? order by t",(s.s['start'],s.s['start']+3700000)):
        p=json.loads(p)
        if p.get('instance_id')!=s.s['inst'] or p['result']!='learn': continue
        x=(t-s.s['start'])/1000; a=max(0,int(x-p['seconds']-6)); b=min(s.n,int(x)+1)
        D=cum[b]-cum[a]; ar=[min(16,len([g for g in s.alive.get(i,()) if T[g]>1e6])) for i in range(a,b) if s.fight[i]]
        cur={int(q.split(':')[0]):tuple(float(z) for z in q.split(':')[1].split('/')) for q in p['curve'].split()}
        inc={}
        if prev:
            for n,(v,w) in cur.items():
                v0,w0=prev.get(n,(0,0))
                if w>w0 and w<120: inc[n]=((v*w-v0*w0)/(w-w0),w-w0)
        prev=cur; R.append((k,round(x),p['seconds'],p['damage']*p['seconds'],D,any(s.inboss[i] for i in range(a,b)),inc,p['creatures_mean'],st.mean(ar) if ar else 0))
for z in (False,True):
    v=[r for r in R if r[5]==z]; print('boss' if z else 'trash',len(v),'counted %.0f M, dealt %.0f M, ratio %.3f'%(sum(r[3] for r in v)/1e6,sum(r[4] for r in v)/1e6,sum(r[3] for r in v)/sum(r[4] for r in v)),'mean count theirs %.2f ours %.2f'%(sum(r[7]*r[2] for r in v)/sum(r[2] for r in v),sum(r[8]*r[2] for r in v)/sum(r[2] for r in v)))
    A=C.defaultdict(lambda:[0,0])
    for r in v:
        for n,(y,w) in r[6].items(): A[n][0]+=y*w; A[n][1]+=w
    print('   taught by them: rate over the seed',{n:'%.2f/%d'%(a/b,b) for n,(a,b) in sorted(A.items())})
for r in sorted(R,key=lambda r:-(r[3]-r[4]))[:14]: print(r[0],r[1],r[2],'counted %.0f dealt %.0f'%(r[3]/1e6,r[4]/1e6),'boss' if r[5] else '')
