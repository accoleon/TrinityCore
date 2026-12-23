from plib import *
exec(open('/tmp/pt/pat.py').read().split('for k,P in sorted')[0])
lo,hi=float(sys.argv[1]),float(sys.argv[2])
for s in('Rogue-Subtlety','Warrior-Arms','Shaman-Elemental'):
    M=C.Counter();N=C.Counter();tot=0;al=0
    for k,P in PR.items():
        m=P['m'][s];late=0;prev=None
        for r in P['sp']:
            first=r[2] and not(prev and prev[2] and r[0]-prev[0]<3000);prev=r
            if len(r[7])<8 or r[1]<0: continue
            p=pos(m,r[0])
            if first: late=0;y=d2(*p,r[4],r[5]) if p else 0;late=y>25
            if not p: continue
            y=d2(*p,r[4],r[5])
            if s=='Shaman-Elemental': 
                i=bisect.bisect_right(m['aT'],r[0])-1;a=m['a'][i][1] if i>=0 else {}
                c=[u for u in r[7] if u[0]==a.get('entry')] if a.get('what')=='attack' else []
                q=min(c,key=lambda u:d2(*p,u[1],u[2])) if c else None
                at=(q[1],q[2]) if q else p
            else: at=p
            if y<=12: late=0
            if not lo<=r[1]<hi: continue
            U=[(u[1],u[2]) for u in r[7]];f=lambda x,z:sum(d2(x,z,*u)<=8.5 for u in U)
            b=max(f(*u) for u in U);c=f(*at);al+=b;miss=max(0,b-c);tot+=miss
            o=order(m,r[0]);w=owner(m,r[0]);role=o[1]['role'] if o else '-'
            i=bisect.bisect_right(m['aT'],r[0])-1;a=m['a'][i][1] if i>=0 else {}
            pm=any(0<=r[0]-t<=30000 and any(t<=b_[0]<=t+10000 and b_[1]['result']=='begin' for b_ in P['chain']) for t,j in PM[P['inst']])
            if late: g='late after old patrol spot' if pm else 'late'
            elif role=='escort': g='escort'
            elif role=='guard': g='guard'
            elif role=='focus' and o[1]['target'] in('Starvation Effigy','Glacial Tomb'): g='kill first'
            elif r[3]=='shelter': g='shelter'
            elif w and w[0]=='hazard' : g='hazard'
            elif not o and a.get('what')!='attack': g='no target'
            else:
                e=o[1]['target_entry'] if o else a.get('entry');cs=[u for u in r[7] if u[0]==e]
                q=min(cs,key=lambda u:d2(*p,u[1],u[2])) if cs else None
                if not q: g='target not on the pack'
                else:
                    ft=f(q[1],q[2]);dq=d2(*p,q[1],q[2])
                    g=('order ' if o else 'pick ')+('walks to a target in the pack' if ft>=.7*b and dq>6 else 'beside a target in the pack' if ft>=.7*b else 'target off the pack')
            M[g]+=miss;N[g]+=1
    print(s,'%.0f-%.0f s'%(lo,hi),'missed %.0f%% of the best place'%(100*tot/al))
    for g,v in M.most_common(): print('   %4.1f%% of the missed, %4.0f s  %s'%(100*v/tot,N[g]/2,g))
