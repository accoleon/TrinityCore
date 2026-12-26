#!/usr/bin/env python3
"""The factors of Magma Totem and Volatile Totem strikes: `log` (the pickles of dump.py) or archives FILE[:full] (full: keys over 1400 s only).
Instances use the same creature guids again: an archive's samples are read by instance and creature."""
import sys,pickle,collections as C,sqlite3,bisect,statistics as S
from log import q,key,REFS
SP={'magma':(248666,1246820,1246825,245143),'volatile':(272074,1309925,1309931,244889)}
def show(name,A,keys):
    print(f'== {name}: {keys} keys')
    for k in sorted(A): 
        v=A[k]; print('  %-9s %-34s %s mean %.2f sum %.0f'%(k[0],k[1],q(v),sum(v)/max(1,len(v)),sum(v)))
def totems(A,n,H,D,start,t_unit=1.0):
    """H, D: {totem: [(t, member)]} strikes of it and strikes on it; start: {totem: summon second or None}"""
    for u in set(H)|set(D):
        h=sorted(H.get(u,[])); z=sorted(D.get(u,[])); st=start.get(u); end=max(x[0] for x in h+z) if not z else z[-1][0]
        A[n,'strikes a totem'].append(len(h)); ticks=[]
        for t,_ in h:
            if not ticks or t-ticks[-1]>.12: ticks.append(t)
        A[n,'ticks a totem'].append(len(ticks)); 
        if ticks: A[n,'members a tick'].append(len(h)/len(ticks))
        if len(ticks)>1: A[n,'s between ticks']+= [b-a for a,b in zip(ticks,ticks[1:])]
        if st is not None and z and 0<=end-st<40: A[n,'life s']+= [end-st]
        if h and z and z[-1][0]-h[0][0]<40: A[n,'first strike to its death s'].append(max(0,z[-1][0]-h[0][0]))
        A[n,'members that strike it'].append(len({m for _,m in z})); 
        if st is not None and z: A[n,'first hit on it after summon s'].append(max(0,z[0][0]-st))
def log():
    A=C.defaultdict(list)
    for x in REFS:
        d=pickle.load(open(f'log-{x}.pkl','rb')); T=d['T']; act=d['act']; pl=d['pl']; own={i:a.get('petOwner') for i,a in act.items()}; fs=lambda e:(e['timestamp']-d['zero'])/1000
        gid=lambda i:(act.get(i) or {}).get('gameID')
        for n,(tot,cast,hit,cas) in SP.items():
            cs=sorted(fs(e) for e in T['Casts','Enemies'] if e.get('abilityGameID')==cast and e['type']=='cast')
            H=C.defaultdict(list);D=C.defaultdict(list);life=C.defaultdict(list)
            for e in T['DamageTaken','Friendlies']:
                if e.get('abilityGameID')==hit and e.get('targetID') in pl: H[key(e,'source')].append((fs(e),e['targetID']))
            for e in T['DamageDone','Friendlies']:
                g=gid(e.get('targetID'))
                if g==tot and e.get('amount'): s=e.get('sourceID'); D[key(e,'target')].append((fs(e),s if s in pl else own.get(s)))
                elif g==cas: life[key(e,'target')].append(fs(e))
            st={}
            for u in set(H)|set(D):
                t0=min(x[0] for x in H.get(u,[])+D.get(u,[])); c=[c for c in cs if c<=t0+.05]; st[u]=c[-1] if c else None
            totems(A,n,H,D,st); L=[v[-1]-v[0] for v in life.values()]
            A[n,'0 strikes a key'].append(sum(map(len,H.values()))); A[n,'0 totems a key'].append(len(set(H)|set(D))); A[n,'0 casts a key'].append(len(cs)); A[n,'casters a key'].append(len(L)); A[n,'caster life s']+=L; A[n,'casts a caster minute'].append(60*len(cs)/sum(L))
    show('seven +20 logs',A,len(REFS))
CUT=float(__import__('os').environ.get('CUT','1e9'))
def ours(path,full,only=None):
    A=C.defaultdict(list); d=sqlite3.connect(f'file:{path}?mode=ro',uri=True); d.text_factory=lambda b:b.decode('utf8','replace'); rn=d.execute('select max(run_id) from keystone_run').fetchone()[0]
    K=d.execute('select id,instance_id,started_ms,party from keystone_run where run_id=?',(rn,)).fetchall(); ends=dict(d.execute('select instance_id,max(t) from damage_taken where run_id=? group by 1',(rn,)))
    ent=dict(d.execute('select id,entry from unit')); inv={v[0]:n for n,v in SP.items()}; ph=','.join(str(u) for u,e in ent.items() if e in inv) or '0'
    H=C.defaultdict(lambda:C.defaultdict(list));D=C.defaultdict(lambda:C.defaultdict(list)); smp={}
    for t,g,i,s,sp in d.execute('select t,guid,instance_id,source,spell from damage_taken where run_id=? and spell in (1246825,1309931)',(rn,)): H[i,'magma' if sp==1246825 else 'volatile'][s].append((t/1e3,g))
    for t,g,i,u in d.execute(f'select t,guid,instance_id,target from damage_done where run_id=? and target in ({ph}) and amount>0',(rn,)): D[i,inv[ent[u]]][u].append((t/1e3,g))
    for i,u,t in d.execute(f'select instance_id,unit,min(t) from creature_sample where run_id=? and unit in ({ph}) group by 1,2',(rn,)): smp[i,u]=t/1e3
    cc=C.defaultdict(list); ce={v[3]:n for n,v in SP.items()}
    for i,u,b,e in d.execute('select instance_id,unit,begin_ms,end_ms from creature_combat where run_id=? and end_ms is not null',(rn,)):
        if ent.get(u) in ce: cc[i,ce[ent[u]]].append((e-b)/1e3)
    nk=0
    for k,i,s0,party in K:
        if i not in ends or (full and ends[i]-s0<1400000) or (only and str(i) not in only): continue
        nk+=1
        for n in SP:
            hi=s0/1e3+CUT; h,z=[{u:w for u,v in X[i,n].items() if (w:=[p for p in v if p[0]<=hi])} for X in (H,D)]; L=cc[i,n]
            st={}
            for u in set(h)|set(z):
                a=[x[0] for x in z.get(u,[])]+([smp[i,u]] if (i,u) in smp else []); f=min((x[0] for x in h.get(u,[])),default=None)
                if f is not None: a.append(f-(.42 if n=='magma' else 2.5))   # the first strike comes this long after the summon in the logs
                st[u]=min(a) if (f is not None or (i,u) in smp) else None
            totems(A,n,h,z,st); A[n,'0 strikes a key'].append(sum(map(len,h.values()))); A[n,'0 totems a key'].append(len(set(h)|set(z))); A[n,'casters a key'].append(len(L)); A[n,'caster life s']+=L
            if '-k' in sys.argv: print(n,'instance',i,'strikes',sum(map(len,h.values())),'totems',len(set(h)|set(z)),'casters fought s',[round(x) for x in L])
    show(path.split('/')[-1],A,nk)
    return A
if __name__=='__main__':
    for a in [a for a in sys.argv[1:] if a!='-k']:
        if a=='log': log()
        else:
            p=a.split(':'); ours(p[0],'full' in p[1:],p[2].split(',') if len(p)>2 else None)
