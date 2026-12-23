"""hp.py: Holy Power, both sides, by the same count: gains Holy Shock 1, Flash of Light 1, Holy Light 1, Judgment 1 (2 with Infusion), Hammer of Wrath 1 (2 with Infusion), an armament 3; a spender takes 3
unless Divine Purpose pays. The log's readings before each paid spender correct the count there. Ours has no reading and no Divine Purpose row: a spender at under 3 counted is taken as free."""
import sys,pickle,collections as C
sys.dont_write_bytecode=True
import ev,keys
NAME={20473:'Holy Shock',19750:'Flash of Light',82326:'Holy Light',275773:'Judgment',1241413:'Hammer of Wrath',432459:'Holy Armaments',432472:'Holy Armaments',415091:'Shield of the Righteous',85673:'Word of Glory',85222:'Light of Dawn'}
SP=(415091,85673,85222)
def count(cs,label,minutes):
    """cs [(t, spell, infusion spent, paid reading or None, free or None)]"""
    hp=0;g=C.Counter();w=C.Counter();n=C.Counter();free=C.Counter();at=C.Counter();under=C.Counter()
    for t,s,inf,read,fr in cs:
        n[NAME[s]]+=1
        if s in SP:
            if read is not None: hp=read
            f=fr if fr is not None else hp<3
            if f: free[NAME[s]]+=1
            else: at[NAME[s],hp]+=1; hp=max(0,hp-3)
        else:
            k=3 if s in(432459,432472) else 2 if s in(275773,1241413) and inf else 1
            g[NAME[s]]+=k; lost=max(0,hp+k-5); w[NAME[s]]+=lost; hp=min(5,hp+k)
            if s in(432459,432472): under[hp-k+lost]+=1
    m=minutes; print(f"\n{label}: {m:.1f} min; a minute: casts",{k:round(v/m,2) for k,v in n.most_common()})
    print('  gained',{k:round(v/m,2) for k,v in g.most_common()},'=',round(sum(g.values())/m,1),'| wasted',{k:round(v/m,2) for k,v in w.items() if v},'=',round(sum(w.values())/m,2),'(%.0f %%)'%(100*sum(w.values())/sum(g.values())))
    print('  spenders paid',round(sum(at.values())/m,2),'free',{k:round(v/m,2) for k,v in free.items()},'| Holy Power before a paid one',dict(sorted(at.items())))
    return g,w,n,free
def log():
    L=pickle.load(open('log.pkl','rb')); B=[b for b in L['Buffs'] if b['abilityGameID']==54149 and b['type'].startswith('remove')]
    out=[]
    for e in sorted(L['Casts'],key=lambda e:e['t']):
        s=e['abilityGameID']
        if e['sourceID']==8 and e['type']=='cast' and s in NAME:
            r=next((x['amount'] for x in e.get('classResources',[]) if x['type']==9),None)
            out.append((e['t'],s,any(abs(b['t']-e['t'])<.12 for b in B),r,r is None if s in SP else None))
    return out
def ours(P,o):
    """Infusion: not recorded; a Judgment or Hammer of Wrath takes it when the count of grants left is positive: Holy Light grants 2 (set, Inflorescence), a Holy Shock never; Flash of Light spends first"""
    out=[];inf=0;g=P['g']
    for e in P['ev']:
        t,w,f,y,d=e[:5]
        if w!=g or f!='rotation' or y not in('cast_verified','cast_unverified') or d['spell'] not in NAME or t>o['end']: continue
        s=d['spell']
        use=False
        if s==82326: inf=2
        elif s in(19750,275773,1241413) and inf: inf-=1;use=True
        out.append((t,s,use,None,None))
    return sorted(out)
if __name__=='__main__':
    count(log(),'log +24',1823/60); N=C.Counter();M=0;allc=[]
    for P in ev.load():
        o=keys.build(P); c=ours(P,o); count(c,f"{P['s']} +{P['lv']}",o['end']/60)
