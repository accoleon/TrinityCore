"""The Effigies with three or more finished Insatiable Hungers, one by one: casts by living members within 60 yd, and per 10 s what the party did."""
import lib,collections,pickle,bisect,math
OUT=pickle.load(open('eff.pkl','rb'));T=collections.Counter()
for s in lib.PARTIES:
    mine=[o for o in OUT if o[0]==s and o[5]>=3]
    if not mine: continue
    P=lib.Party(s);R=P.role;tg=P.gid['Tank'];pos=collections.defaultdict(list);od=collections.defaultdict(list)
    for a,g,k,x,y,q in P.ev:
        if g and x is not None: pos[g].append((a,x,y))
        if g and k=='controller/order' and q['kind']=='target': od[g].append((a,q['order_id'],q['target_entry'],q['target_guid'],q['role'],q['state']))
    def at(g,t):
        v=pos[g];i=bisect.bisect_right(v,t,key=lambda z:z[0])-1;return v[i][1:] if i>=0 else (1e6,1e6)
    def order(g,t):
        o=None
        for z in od[g]:
            if z[0]>t: break
            if z[5] in('issued','accepted','fired'): o=z
            elif o and o[1]==z[1]: o=None
        return o
    N={245567:'Eff',245855:'Spirit',241814:'Tender'}
    for S,c,t0,end,e,n in mine:
        near=[]
        for b in e['b']:
            t=b+6
            if end<t-.05: continue
            near.append(sum(P.alive(g,t-.5) and math.dist(at(g,t-.5),e['xy'])<=60 for g in R))
        lvl='+20' if s[0]=='t' else '+24'
        T[lvl,'casts']+=len(near);T[lvl,'found none']+=sum(v==0 for v in near);T[lvl,'found one']+=sum(v==1 for v in near);T[lvl,'found 2+']+=sum(v>1 for v in near)
        dd=[(round(t-t0),R[g]) for t,g,*_ in P.deaths if t0-15<t<end+1]
        print(f"\n== {s} {c} summoned {t0:.0f} s, life {end-t0:.0f}{'' if e['kill'] else ' (not killed)'}, members within 60 yd at each finish {near}; deaths (s after summon) {dd[:9]}")
        ps=[(round(a-t0),q['result'],q.get('entry'),round(q.get('creature_yd') or 0)) for a,g,k,x,y,q in P.ev if k=='pull/stand' and t0<a<end and q['result'].startswith('stack') and q.get('entry')==245567]
        ch=[(round(a-t0),q['result']) for a,g,k,x,y,q in P.ev if k=='pull/chain' and t0-3<a<end and q['result'] not in('target','draw')]
        print('   tank stack rows',ps[:7],'| chain',ch[:8])
        for t in list(range(int(t0)+1,int(min(end,t0+60)),8)):
            row=[]
            for r in('Tank','Feral','Arms','Outlaw','Resto'):
                g=P.gid[r]
                if not P.alive(g,t): row.append(r[0]+' dead');continue
                o=order(g,t);row.append(f"{r[0]} {math.dist(at(g,t),e['xy']):.0f}yd"+('' if not o else ' THIS' if o[3]==c else f" {o[4]}:{N.get(o[2],o[2])}"))
            other=sum(1 for z in OUT if z[0]==s and z[1]!=c and z[2]<=t<=z[3])
            print(f"   +{t-t0:.0f}s",' | '.join(row),f"| creatures {len(P.mobs(t))} Effigies besides {other} Spirits {sum(q[3]==245855 for m,q in P.mobs(t))}")
print(dict(T))
