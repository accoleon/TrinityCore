"""spear.py PKL...: every Poison Spear Volley and Primal Echo of the stretch: the members struck, each strike's share of maximum health, health before and after, what each member had on it (defensives by name) and its distance to the strikers."""
import pickle,sys,collections as C,json
DEF={642:'DivShield',498:'DivProt',403876:'DivProt',31821:'AuraMast',6940:'BoSac',1022:'BoP',633:'LoH',118038:'DieBySword',97462:'Rallying',23920:'Reflect',108271:'AstralShift',198103:'EarthEle',1966:'Feint',5277:'Evasion',31224:'Cloak',185311:'CrimVial',48707:'AMS',48792:'IBF',55233:'VampBlood',49039:'Lichborne',49028:'DRW',22812:'Barkskin',61336:'SurvInst',86659:'GoAK',204018:'BoSpell'}
N={1247030:'Spear',1246957:'Echo',1246986:'Spear'}
tot=C.defaultdict(list)
for f in sys.argv[1:]:
    d=pickle.load(open(f,'rb')); a=d['a']; H=C.defaultdict(list)
    for t,m,n,i,am,ab,og,hp,mh,src,k in d['taken']:
        nn=n if isinstance(n,str) else ''
        w='Spear' if 'Poison Spear' in nn or i in(1247030,1246986,1247028) else 'Echo' if 'Primal Echo' in nn or i in(1246957,1246958,1246961) else None
        if w and t>a: H[w,round(t*2)/2].append((t,m,am,ab,og,hp,mh))
    # cluster
    ev=[]
    for (w,b),v in sorted(H.items(),key=lambda q:q[0][1]):
        if ev and ev[-1][0]==w and v[0][0]-ev[-1][1]<1.2: ev[-1][2].extend(v)
        else: ev.append([w,v[0][0],list(v)])
    print('==',d['name'],'+%d'%d['level'],{w:sum(1 for e in ev if e[0]==w) for w in('Spear','Echo')})
    for w,t,v in ev:
        g=C.OrderedDict()
        for q in v: g.setdefault(q[1],[]).append(q)
        o=[]
        for m,qs in g.items():
            mh=qs[-1][6] or next((p[4] for p in d['pos'].get(m,[])),1)
            s=sum(q[2]+q[3] for q in qs); lo=qs[-1][5]
            tot[d['side'],w].append(100*s/mh); 
            o.append(f"{m[:5]} x{len(qs)} {100*s/mh:.0f}% (removed {100*sum(q[2] for q in qs)/mh:.0f}) left {100*lo/mh:.0f}%" if lo is not None else f"{m[:5]} x{len(qs)} {100*s/mh:.0f}%")
        print(f"   {t-a:6.1f} {w:5s} members {len(g)}: "+'; '.join(o))
for k,v in tot.items():
    v.sort(); print(k,'member strikes',len(v),'median %.0f%% p90 %.0f%% max %.0f%%'%(v[len(v)//2],v[int(len(v)*.9)],v[-1]))
