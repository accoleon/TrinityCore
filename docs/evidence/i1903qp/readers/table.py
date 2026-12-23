from stand import *
SH={'Elem':.93e0,'Arms':.80,'Holy':.86,'Subt':1.0}
D18=[('qf bb#5',49,'Elem'),('qf bd#7',93,'Elem'),('no bc#7',213,'Elem'),('no bd#8',216,'Elem'),('no bd#9',210,'Elem'),('no bd#14',176,'Elem'),('po bb#7',210,'Elem'),('po bb#7',250,'Elem'),('po bc#9',136,'Elem'),
('qf bd#9',130,'Holy'),('no bb#6',210,'Holy'),('no bd#9',94,'Holy'),('no bd#9',211,'Holy'),('po bc#9',133,'Holy'),('po bd#8',9,'Holy'),('no ba#5',250,'Arms'),('no bb#6',214,'Arms'),('po bc#15',214,'Subt')]
READY={'Elem':(('Astral',108271,120),('EarthEle',198103,180)),'Holy':(('DivProt',498,60),('Bubble',642,210)),'Arms':(('DbtS',118038,120),),'Subt':(('Feint',1966,15),('Cloak',31224,120),('Evasion',5277,120))}
def rows(p):
    cs=casts(p); B=bellows(p); out=[]
    dead={}
    for i,b in enumerate(B):
        tb=b[0][0]
        plan=[(t,d) for t,n,fe,ty,d in p['ev'] if (fe,ty)==('controller','cooldown_plan') and d['what'] in('plan','expected','fresh','issued') and t<=tb and abs(t+d['eta_ms']/1000-tb)<6]
        last=plan[-1] if plan else None
        gc=sorted({f"{role(n)}:{DEF[s][0]}{t-tb:+.0f}" for t,n,s,g in cs if s in(31821,97462) and tb-9<t<tb+1})
        for m in ('Elem','Holy','Arms','Subt'):
            x=next((x for x in b if role(x[1])==m),None)
            if not x: continue
            t,n,_,_,d=x; mx=d['max_hp']; hp=d['hp']+d['health_removed']
            if not d['killed']: hp=min(hp,mx)
            died=next((round(q-tb,1) for q,g,fe,ty,e in p['ev'] if (fe,ty)==('damage','taken') and e.get('killed') and g==n and -.2<q-tb<11 and e.get('spell') in BEL),None)
            ready=[]
            for nm,s,cd in READY[m]:
                l=max([c for c,b2,s2,_ in cs if b2==n and s2==s and c<tb],default=None)
                left=0 if l is None else max(0,l+cd-tb)
                ready.append(f"{nm}{'' if not left else f'-{left:.0f}'}")
            hits=[e for q,g,fe,ty,e in p['ev'] if (fe,ty)==('controller','defensive_hit') and g==n and e['driver_spell'] in BEL and abs(q-2-tb)<1.5]
            dec=' '.join(f"{e['order_state']}/{e['order_reason']}/{e['spell']}@{e['fired_lead_ms']}" if e['orders'] else ('own' if e['own_standing'] else 'covered' if e['covered'] else e['none_why'] or '-') for e in hits[:2])
            w=[(round(q-tb,1),e['why']) for q,g,fe,ty,e in p['ev'] if (fe,ty)==('controller','external_wait') and g==n and -8<q-tb<2]
            st=[s for s in standing(p,cs,tb,n)]
            out.append(dict(p=p['id'],i=i+1,t=tb,m=m,mx=mx,hp=hp,orig=d['original'],absb=d['absorbed'],over=d['overkill'],killed=d['killed'],died=died,st=st,ready=ready,gc=gc,plan=(last[1]['what'],last[1].get('spell'),last[1].get('reason')) if last else None,dec=dec,wait=w))
    return out
if __name__=='__main__':
    R=[]
    for p in P: R+=rows(p)
    pickle.dump(R,open('rows.pkl','wb'))
    for r in R:
        k=any(a==r['p'] and m==r['m'] and abs(t-r['t'])<12 and r['died'] is not None for a,t,m in D18)
        print(f"{'*' if k else ' '}{r['p']} b{r['i']} +{r['t']:.0f} {r['m']} mx {r['mx']/1e6:.2f} hp {100*r['hp']/r['mx']:.0f}% need {100*SH[r['m']]*1.02e6/r['mx']:.0f}% hit {100*r['orig']/r['mx']:.0f}% abs {100*r['absb']/r['mx']:.0f}% {'DIED%+.0f'%r['died'] if r['died'] is not None else ''} | {','.join(r['st'])} | {' '.join(r['ready'])} | {r['gc']} {r['plan']} | {r['dec']} | {r['wait']}")
