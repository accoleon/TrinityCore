"""shootv.py DB:RUN SUFFIX..: runs of Shoot hits on a member other than the tank: the Beasttamer, the pack second of its first hit on the tank and on the member, and the tank's distance to it"""
import sys; from heart import *
for s in sys.argv[2:]:
    try: P=party(s)
    except StopIteration: continue
    if not P: continue
    R=rows(P,['damage','death','control','rotation','tank','threat']); F={}; T={}; n=0; dm=C.Counter()
    for t,m,f,ty,d,x,y in R:
        if f=='damage' and ty in('done','white'):
            u=d.get('target_guid')
            if u: F.setdefault(u,t); dm[u,m[:4]]+=d.get('amount') or 0; T.setdefault((u,m[:4]),t)
        if f=='damage' and ty=='taken' and d.get('spell')==1246847 and not m.startswith('Viad'):
            u=d['source_guid']; n+=1
            print(f"{s} +{P['lv']} {t:.0f} {m[:4]} hit by ..{u[-5:]} first damaged {t-F.get(u,t):.0f} s before; tank first {'never' if (u,'Viad') not in T else round(t-T[u,'Viad'])} s before; damage so far tank {dm[u,'Viad']/1e6:.1f}M {m[:4]} {dm[u,m[:4]]/1e6:.1f}M; taunts {[ (round(t-a),) for a,b,c1,e,g,_,_ in R if b.startswith('Viad') and c1=='rotation' and g.get('spell') in (115546,) and 0<t-a<25]}")
