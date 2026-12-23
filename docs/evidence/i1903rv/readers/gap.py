"""gap.py: where a key's seconds go, ours beside the logs. A second is a boss's, a trash fight's (by creatures alive) or none's; a stretch after three or more members died until all are alive again and fight is a wipe's."""
import lib,collections as C,statistics as st
S=lib.load('S.pkl')
def tot(s):
    c=C.Counter()
    for x in s.s['d']: c[x[5]]+=x[3]
    return c
HP={}
if True:
    h=C.defaultdict(list)
    s=S['26968381']; T=tot(s)
    for g in s.kill: h[s.ent[g]].append(T[g])
    HP={e:st.median(v) for e,v in h.items()}
def deadset(s):
    d=[set() for _ in range(s.n+1)]
    for q,a,b in s.s['dead']:
        for i in range(max(0,int(a)),min(s.n,int(b)+1)): d[i].add(q)
    return d
def wipes(s,D):
    """stretches from the third simultaneous death to the first second all live and fight"""
    out=[];i=0
    while i<s.n:
        if len(D[i])>=3:
            j=i
            while j<s.n and not(len(D[j])==0 and s.fight[j]): j+=1
            out.append((i,j)); i=j
        i+=1
    return out
def split(s):
    T=tot(s); D=deadset(s); W=wipes(s,D); inw=[False]*(s.n+1)
    for a,b in W:
        for i in range(a,b): inw[i]=True
    c=C.Counter(); r=C.Counter()
    for i in range(int(s.s['end'])):
        n=len([g for g in s.alive.get(i,()) if T[g]>1e6])
        k='wipe and way back' if inw[i] else 'boss' if s.inboss[i] else ('trash 1-2' if n<3 else 'trash 3-5' if n<6 else 'trash 6-9' if n<10 else 'trash 10+') if (s.fight[i] and n) else 'no fight'
        c[k]+=1; r[k]+=sum(s.dmg[q].get(i,0) for q in lib.SPECS)
    # trash damage: what the kills held, what was put on creatures beyond their health, on creatures that did not die
    b=C.Counter()
    for g,v in T.items():
        e=s.ent[g]
        if e in lib.BOSS: continue
        if g in s.kill:
            h=HP.get(e,v)*(1 if s.s['lv']==24 else 1/1.1**(24-s.s['lv'])); b['killed']+=min(v,h); b['beyond']+=max(0,v-h); b['n']+=1
        else: b['not killed']+=v
    return c,r,b,len(W),sum(D and [len(x) for x in D])
if __name__=='__main__':
    G=[('log24',['26968381']),('log21',['22980036'])]+[(t,[k for k in S if k[:3]==t]) for t in('rga','rgb','qza','qzb')]
    for nm,ks in G:
        c=C.Counter();r=C.Counter();b=C.Counter();w=0;d=0
        for k in ks:
            x=split(S[k]); c+=x[0]; r+=x[1]; b+=x[2]; w+=x[3]; d+=x[4]
            if nm in('rgb',): print('   ',k,dict(x[0]),'wipes',x[3])
        n=len(ks); print(nm,'end %d'%(sum(S[k].s['end'] for k in ks)/n),{k:round(v/n) for k,v in sorted(c.items())},'wipes %.1f'%(w/n),'dead member-s %d'%(d/n),'| G damage by row',{k:round(v/n/1e9,2) for k,v in sorted(r.items())},'| trash G',{k:round(v/n/(1 if k=='n' else 1e9),2) for k,v in b.items()})
