from split import *
import statistics as st, sqlite3, bisect
cache=M.WclCache(Path("/home/accoleon/wowmidnight-runtime/cache/warcraftlogs")); b="/tmp/nn/w/nn"; O=pickle.load(open(b+'.pk','rb')); db=sqlite3.connect(b+'.sqlite')
import math
def report(lab,rows,names):
    # rows (amount/ap, set(buffs)); marginal log-ratio by buff
    al=Counter(x for _,B in rows for x in B); print('\n',lab,'n',len(rows),'median per AP %.3f'%st.median(v for v,_ in rows),'q10 %.3f q90 %.3f'%(sorted(v for v,_ in rows)[len(rows)//10],sorted(v for v,_ in rows)[9*len(rows)//10]))
    out=[]
    for x,c in al.items():
        if 5<=c<=len(rows)-5:
            w=st.mean(math.log(v) for v,B in rows if x in B)-st.mean(math.log(v) for v,B in rows if x not in B); out.append((w,x,c))
    print('   ',[f"{names(x)} {x} x{math.exp(w):.2f} ({c})" for w,x,c in sorted(out,reverse=True)[:12]])
    print('    in all:',[f"{names(x)} {x}" for x,c in al.items() if c>=len(rows)-4][:40])
for run in("23351536","24953478"):
    R=refside(run); N=R['names']; r=M.resolve_ref(run,cache); r=r[0] if isinstance(r,tuple) else r; m=next(g for g,s in R['members'].items() if s=="Druid-Guardian")
    s=[(c[0],c[5]) for c in R['casts'] if c[1]==m and c[5]]; T=[x[0] for x in s]; ap=lambda t:s[max(0,bisect.bisect_right(T,t)-1)][1]
    rows=[]
    for e in r.events("DamageDone","Friendlies",0,900):
        if e.get('sourceID')==m and nm(e['abilityGameID'],N)=='Mangle' and e.get('hitType')==1:
            t=r.fs(e['timestamp']); B={int(x) for x in (e.get('buffs') or '').split('.') if x}
            if 102558 in B: rows.append(((e['amount']+e.get('absorbed',0))/ap(t),B))
    report(run+' log, in Incarnation',rows,lambda x:nm(x,N))
    rows=[]; S=set(R['members'].values())
    for o in O:
        if set(o['members'].values())!=S: continue
        g=next(g for g,s in o['members'].items() if s=="Druid-Guardian"); A=[(t,a/1000) for t,a in db.execute("select t,ap from damage_white where guid=? order by t",(g,))]; TT=[x[0] for x in A]
        on={};ev=db.execute("select t,spell,what from member_aura where guid=? order by t,id",(g,)).fetchall(); i=0
        for h in o['hits']:
            if h[1]!=g or nm(h[2],N)!='Mangle' or h[6]: continue
            t=o['start']+h[0]*1000
            while i<len(ev) and ev[i][0]<=t:
                if ev[i][2]==2: on.pop(ev[i][1],None)
                else: on[ev[i][1]]=1
                i+=1
            if 102558 in on: rows.append((h[3]/A[max(0,bisect.bisect_right(TT,t)-1)][1],set(on)))
    report(run+' ours, in Incarnation',rows,lambda x:nm(x,N))
