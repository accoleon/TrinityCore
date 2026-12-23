from bel import *
import collections,statistics as st
DEF={498:('DivProt',8),642:('Bubble',8),108271:('Astral',12),118038:('DbtS',8),1966:('Feint',6),31821:('AM',8),97462:('Rally',10),5277:('Evasion',10),31224:('Cloak',5),6940:('Sac',12),1022:('BoP',10),65116:('Stonef',8),20594:('Stonef',8),633:('LoH',1),51052:('AMZ',8),432459:('Bulwark',20),185311:('Vial',4),108270:('SBTotem',30),974:('EShield',0),198103:('EarthEle',30),108281:('AG',10),5394:('HST',0),55233:('VB',10),48792:('IBF',8),403876:('DivProt',8),23920:('Reflect',5),386208:('DStance',1000),202168:('ImpVic',0),190456:('IgnPain',12),1856:('Vanish',3),59752:('x',0),7744:('x',0),192077:('x',0)}
DEF[1291894]=('Vessel',20)
RAID=(1291894,31821,97462,51052)
def casts(p):
    out=[]
    for t,n,fe,ty,d in p['ev']:
        if (fe,ty)==('rotation','cast_verified') and d.get('spell') in DEF: out.append((t,n,d['spell'],d.get('target')))
        if (fe,ty)==('controller','order') and d.get('kind')=='defensive' and d['state']=='fired' and d.get('spell') in DEF: out.append((t,d['bot'],d['spell'],d['bot']))
        if (fe,ty)==('controller','order') and d.get('kind')=='group_cooldown' and d['state']=='fired' and d.get('spell') in DEF: out.append((t,d['bot'],d['spell'],None))
    out+=[(t,n,1291894,None) for t,n,fe,ty,d in p['ev'] if d.get('spell')==1291894 and (fe,ty)==('trinket','used')]
    return out
def standing(p,cs,t,n):
    s=[]
    for c,b,sp,tg in cs:
        nm,du=DEF[sp]
        if not c<=t+.05<=c+du+.3: continue
        if sp in RAID or (b==n and (sp not in(6940,1022,633,432459))) or tg==n: s.append(nm)
    return sorted(set(s))
if __name__=='__main__':
    G=collections.defaultdict(list)
    for p in P:
        cs=casts(p)
        for b in bellows(p):
            for t,n,fe,ty,d in b:
                G[role(n),tuple(x for x in standing(p,cs,t,n) if x not in('AMZ','DStance','EShield'))].append(d['original']/1e6)
    for k,v in sorted(G.items(),key=str): print(k,len(v),'min %.2f med %.2f max %.2f'%(min(v),st.median(v),max(v)))
    # every self cast seen in fights by role
    C=collections.Counter()
    for p in P:
        for t,n,fe,ty,d in p['ev']:
            if (fe,ty)==('cooldown','cast'): C[role(n),d['spell'],d.get('cooldown_ms')]+=1
    for k,v in []: print(k,v)
