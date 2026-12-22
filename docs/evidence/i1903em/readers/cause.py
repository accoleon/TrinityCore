"""The life of our Effigies split by cause, per second past the reference's median life (9.8 s) and over the whole life."""
import pickle,collections,math,bisect,json
from table import O,R,md,pc
CLS={}
st8=collections.Counter()
for d,o in O.items():
    for k,v in o['orders'].items():
        for t,b,p in v:
            if p['target_entry']==245567: st8[(p['state'],p['reason'],p['role'])]+=1
print('orders on Effigies',st8.most_common(30))
OPEN={'issued','accepted','fired'}
def spans(v):
    """(bot, target guid, entry, role, from, to) of accepted orders."""
    op={};out=[]
    for t,b,p in v:
        i=p['order_id']; s=p['state']
        if s in('accepted','fired'): op.setdefault(i,(t,b,p))
        elif s not in('issued',) and i in op:
            a=op.pop(i); out.append((a[1],a[2]['target_guid'],a[2]['target_entry'],a[2]['role'],a[0],t))
    for a in op.values(): out.append((a[1],a[2]['target_guid'],a[2]['target_entry'],a[2]['role'],a[0],a[0]+60000))
    return out
A=collections.Counter();AD=collections.Counter();L=collections.Counter();LD=collections.Counter();foc=collections.Counter();n=0;rows=[]
casts=collections.Counter();rel=collections.Counter()
for d,o in O.items():
    bots=o['bots']; name={g:n_ for g,(n_,c) in bots.items()}; cl={g:c for g,(n_,c) in bots.items()}
    track=collections.defaultdict(list)
    for k,v in o['other'].items():
        for t,g,e,gg,a,kl,x,y in v: track[(k[0],g)].append((t,x,y))
    for (r,g),v in o['pos'].items(): track[(r,g)]+=[(t,x,y) for t,x,y,m in v]
    for r in R:
        if r['d']==d:
            for z in r['dm']: track[(r['k'][0],z[1])].append((z[0],z[5],z[6]))
    for v in track.values(): v.sort()
    tk={k:sorted(z[0] for z in v) for k,v in o['pos'].items()}; tk=collections.defaultdict(list,tk)
    SP={k:spans(v) for k,v in o['orders'].items()}
    mem=collections.defaultdict(set)
    for (r,g) in track: mem[(r,name[g][-2:])].add(g)
    def at(r,g,t):
        v=track[(r,g)]; i=bisect.bisect_left(v,(t,)); c=[z for z in v[max(0,i-1):i+1] if abs(z[0]-t)<=5000 and z[1] is not None]
        return min(c,key=lambda z:abs(z[0]-t))[1:] if c else None
    dl=collections.defaultdict(list)
    for k,v in o['dead'].items():
        for t,g in v: dl[(k[0],g)].append(t)
    def alive(r,g,t):
        D=[x for x in dl[(r,g)] if x<=t]
        if not D: return True
        v=tk[(r,g)]; i=bisect.bisect_right(v,D[-1]+500); return i<len(v) and v[i]<=t
    for r in R:
        if r['d']!=d or not r['pos']: continue
        k=r['k']; M=mem[k]; ds=collections.Counter(int((z[0]-r['ts'])//1000) for z in r['dm']); dv=collections.Counter()
        for z in r['dm']: dv[int((z[0]-r['ts'])//1000)]+=z[3]
        fin={int((t-r['ts'])//1000) for t in r['c']}; seq=[]
        for s in range(0,int(r['life'])+1):
            t=r['ts']+s*1000+500; al=[g for g in M if alive(k[0],g,t)]
            P=[(math.hypot(p[0]-r['pos'][0],p[1]-r['pos'][1]),g) for g in al for p in [at(k[0],g,t)] if p]
            near=min(P)[0] if P else 99; on=[z for z in SP.get(k,[]) if z[4]<=t<z[5]]; own=[z for z in on if z[1]==r['guid'] and z[2]==245567]
            tank=[q for q,g in P if cl[g]==10]
            deal=[g for g in al if cl[g] not in(7,10)]
            if len(al)<=1: c='party dead (0-1 alive)'
            elif not deal: c='no damage dealer alive'
            elif near>10: c='nobody within 10 yd, '+('ordered' if own else 'not ordered')
            elif len(al)<5: c='near, member(s) dead, '+('ordered' if own else 'not ordered')
            else: c='near, all alive, '+('ordered' if own else 'not ordered')
            seq.append((c,dv[s],near,tank[0] if tank else None,len(al),len(own)))
            A[c]+=1;AD[c]+=dv[s]
            if s>=10: L[c]+=1; LD[c]+=dv[s]
            if s in fin:
                casts[c]+=1
                if len([1 for q,g in P if q<=60])>=2: rel[c]+=1
            if s>=10 and 'not ordered' in c:
                for e in {z[2] for z in on}: foc[e]+=1
                if not on: foc['no order at all']+=1
        rows.append((r,seq))
T=sum(A.values());print('\nseconds of life, all'); 
for c,v in A.most_common(): print('  %-46s %6d %4.0f%%  damage/s %7.0fk  casts finished %d, with 2+ living members within 60 yd %d'%(c,v,100*v/T,AD[c]/v/1e3,casts[c],rel[c]))
T=sum(L.values());print('seconds past 10 s of life')
for c,v in L.most_common(): print('  %-46s %6d %4.0f%%  damage/s %7.0fk'%(c,v,100*v/T,LD[c]/v/1e3))
print('what the dealers were ordered to in the not-ordered seconds past 10 s',foc.most_common(12))
pickle.dump(rows,open('../scratch/rows.pkl','wb'))
