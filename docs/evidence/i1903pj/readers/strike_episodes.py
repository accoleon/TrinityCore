# strike episodes on non-tank members by trash creatures, tank alive or not, with cause facts
import pickle,sys,collections as C,glob,json
TANK={"Brewmaster","Blood"};HEAL={"Restoration","Holy"}
R='/home/accoleon/wowmidnight-runtime/evidence/i1903pj/'
eps=[]
for f in sorted(glob.glob(R+'pk/*/*.pkl')):
    P=pickle.load(open(f,'rb')); ev=P['ev']; key=f[-9:-4]
    act=C.Counter(e[1] for e in ev if (e[2],e[3])==('damage','done')); m={g:n for g,n in P['mem'].items() if act[g]>500}
    end=next((e[0] for e in ev if (e[2],e[3])==('run','keystone_complete')),2500)
    tank=max((g for g,n in m.items() if n in TANK),key=lambda g:act[g]); print(key,P['mem'] if len(m)!=5 else 'ok')
    alive={g:True for g in m}; pos={}; last={}; cum=C.defaultdict(C.Counter); lastd={}; firstd={}; lost={}
    dl={g:-1e9 for g in m}; hist=C.defaultdict(list); taunts=[]; open_={}; tlast={}; helds=[]
    for i,e in enumerate(ev):
        t,g,a,b,d=e[:5]
        if t>end: break
        if g in m and e[5] is not None: pos[g]=(e[5],e[6],t)
        if a=='death' and b=='died' and g in m: alive[g]=False; dl[g]=t
        elif a=='death' and b=='revived' and g in m: alive[g]=True; lost[g]=t
        elif (a,b)==('damage','done') and g in m:
            c=d['target_guid']; cum[c][m[g]]+=d['amount']; firstd.setdefault((c,g),t); lastd[c,g]=t
        elif (a,b)==('damage','taken') and g in m and d['source_guid'].startswith('Creature'):
            c=d['source_guid']
            boss=any(x<=t<=(y or 1e9)+3 for _,x,y,*_ in P['enc'])
            mel=d['kind']=='melee' or d['spell']==1246847
            if not mel: continue
            if g==tank: tlast[c]=t; last[c]=(t,'tank'); continue
            k=(c,g); o=open_.get(k)
            if not o or t-o['t1']>6:
                if o: eps.append(o)
                pt,pg=pos.get(tank),pos.get(g)
                yd=((pt[0]-pg[0])**2+(pt[1]-pg[1])**2)**.5 if pt and pg else -1
                fd={m[x]:round(t-firstd[c,x],1) for x in m if (c,x) in firstd}
                o=open_[k]=dict(key=key,lv=P['lv'],t0=round(t,1),t1=t,c=d['source'],cg=c[-4:],who=m[g],boss=boss,tank_alive=alive[tank],tank_dead_s=round(t-dl[tank],1),raised_s=round(t-lost[tank],1) if tank in lost else None,yd=round(yd),n=0,dmg=0.,died=False,cum={a:v//1000 for a,v in cum[c].items()},first=fd,tank_last_hit=round(t-tlast[c],1) if c in tlast else None,tank_lastdmg=round(t-lastd[c,tank],1) if (c,tank) in lastd else None,spell=d['spell'])
            o['t1']=t; o['n']+=1; o['dmg']+=(d['damage']+d['absorbed'])/d['max_hp']
            if d['hp']<=0 or d.get('killed'): o['died']=True
    eps+=open_.values()
json.dump(eps,open(R+'eps.json','w'))
if __name__=='__main__':
    for o in eps:
        if o['died']: print({k:v for k,v in o.items() if k not in('died','t1')})
    print(len(eps),sum(o['n'] for o in eps))
