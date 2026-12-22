from proj import *
import sys
LATE='late' in sys.argv
P=load(); PK={}
for db in('dd','df','dn','de'):
    for f in pickle.load(open(f'f_{db}.pkl','rb')): PK[(f['key'],f['d']['seq'])]=f
CH={12:[1,2,3,4,5,6,7,8],21:[10,12],11:[13,14,15]}
UN[2]=[[G,G]]; UN[8]=[[T],[S]]
XY={}
def centre(n,u): 
    ids=[i for i,_ in route[n] if sp[i][0] in u]
    return [sp[i][1:3] for i in ids]
def linked(a,b): return any(math.dist(p,q)<=10 for p in centre(*a) for q in centre(*b))
SEEDCAP=lambda d:3.0*51e3
def peak20(f):
    Tn=int(f['o']['fight_s'])+2; a=[0]*(Tn+3)
    for (n,self,t),v in f['heal'].items():
        if 0<=t<Tn and not self: a[t]+=v
    return max(sum(a[i:i+40]) for i in range(max(1,Tn-40)))/min(40,Tn)
def newchoice(units,head,d,cap,members,maxhp,arr=None):
    order=units; 
    def clos(s):
        s=set(s);g=True
        while g:
            g=False
            for i in range(len(order)):
                if i not in s and any(linked(order[i],order[j]) for j in s): s.add(i);g=True
        return frozenset(s)
    last=None;best=None;txt=[]
    for p in range(0,len(order)+1):
        s=clos(set(head)|set(range(p)))
        if s==last: continue
        last=s; comp=[e for i in s for e in order[i][1]]
        k,su,w=project(comp,d['d1'],d['aoe_exp'],d['lust'],d['proj_draw_s'],d['tank_reach'],d['other_reach'],cap*d['scale'],members,maxhp,maxhp,join=[(H,arr)] if arr is not None and H not in comp and (d['proj_draw_s'] and (sim_kill([HP[e] for e in comp],d['d1'],d['aoe_exp'],d['lust']) or 300)+d['proj_draw_s']>arr) else ())
        ok=k is not None and su is None
        txt.append(f"{len(comp)}:{k and round(k)}/{'inf' if su is None else round(su)}{w}{'+' if ok else '-'}")
        if best is None or ok: best=(s,ok)
        if not ok and len(txt)>1: break
    return best,txt
if __name__=='__main__':
    tab=collections.Counter(); ex={}; 
    old=[];new=[]
    byold=collections.defaultdict(list)
    for k,v in P.items():
        cap=SEEDCAP(None);w=20.; killed=set()
        for t,p in v['rows']:
            if p.get('result')=='outcome':
                f=PK.get((k,p['seq']))
                if f:
                    x=peak20(f); died=any(True for _ in f['deaths'])
                    if x>cap or died:
                        s=min(p['fight_s'],40); cap=(cap*w+x*s)/(w+s); w=min(120,w+s)
                    if p['outcome']=='kill':
                        for u in f.get('units',[]): killed.add(u)
                continue
            if p.get('result')!='decide': continue
            taken=[x for x in p['route_pulls'].split(',')]
            nums=[int(x.split('.')[0]) for x in taken]
            # units taken: resolve to (pull, unit idx)
            chain=p['chain']
            pulls=CH.get(chain)
            if pulls is None or max(nums)>12: continue
            if 11 in nums or chain==21: pulls=[10,11,12]
            allu=[(n,u) for n in pulls for u in UN[n]]
            left=[u for i,u in enumerate(allu) if (u[0],tuple(u[1])) not in killed]
            # which units did it take
            n=p['chosen']-(1 if p['patrols'] else 0)
            opts=[c for c in itertools.combinations(left,len(taken)) if sorted(x[0] for x in c)==sorted(nums) and sum(len(x[1]) for x in c)==n]
            f=PK.get((k,p['seq']))
            if not opts: tab['unresolved']+=1; continue
            if f:
                seen=collections.Counter()
                for (m,e,s,tt),vv in f['dmg'].items(): seen[e]+=vv
                opts.sort(key=lambda c:-sum(seen[e]>3e4 for u in c for e in set(u[1])))
                f['units']=[(x[0],tuple(x[1])) for x in opts[0]]
            tk=opts[0]
            hd=[left.index(tk[-1])] if p['forced'] and len(tk)>1 else [left.index(tk[0])]
            mem=[m.split(':') for m in p['members'].split()]
            oth=[m for m in mem if m[1]!='t']; inc=[float(m[2][:-1])+.01 for m in oth]
            sh={m[0]:i/sum(inc) for m,i in zip(oth,inc)}
            hpm=max([x for x in f['maxhp'].values()] or [1.4657e6]) if f else 1.4657e6
            ts=[s for (m,e,q,s),vv in (f['dmg'].items() if f else ()) if e==H and vv>1e4]
            arr=min(ts) if ts else None
            if arr is None and f and LATE and (chain==12 or 'p:' in p['candidates']): arr=int(f['o']['fight_s'])+5
            if any(len(u[1])==1 and u[1][0]==H for u in tk): arr=None
            b,txt=newchoice(left,hd,p,cap,sh,1.4657e6,arr)
            nn=sum(len(left[i][1]) for i in b[0])
            o=f['o']['outcome'] if f else 'open'
            old.append(n);new.append(nn)
            names=','.join(str(left[i][0]) for i in sorted(b[0]))
            tab[(p['route_pulls'],n,'F' if p['forced'] else '','=>',names,nn,'' if b[1] else 'F')]+=1
            byold[(k[0],)].append((n,nn,p['forced'],not b[1],o,round(cap/1e3)))
            ex.setdefault((p['route_pulls'],nn),(txt,round(cap/1e3),p['candidates']))
    for a,b in tab.most_common(60): print(b,a, ex.get((a[0],a[5])) if isinstance(a,tuple) else '')
    print('decisions',len(old),'mean old',st.mean(old),'new',st.mean(new))
    for k,l in byold.items(): print(k,len(l),'old',round(st.mean(x[0] for x in l),2),'new',round(st.mean(x[1] for x in l),2),'forced',sum(x[2] for x in l),sum(x[3] for x in l),'cap med',st.median(x[5] for x in l))
    g=[x for l in byold.values() for x in l]
    for o in('kill','wipe','reset'):
        y=[x for x in g if x[4]==o]; print(o,len(y),'new smaller',sum(x[1]<x[0] for x in y),'same',sum(x[1]==x[0] for x in y),'larger',sum(x[1]>x[0] for x in y))
