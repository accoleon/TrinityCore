"""Starvation Effigies: finished Insatiable Hunger casts per Effigy and how many different Effigies made the stacks a member carries into a
Feast; the target orders on Effigies at the Feasts with 2 or more stacks."""
import sqlite3,json,collections,cursesim as C
for d in('dd','df','dn'):
    c=sqlite3.connect(f'{d}.sqlite'); par={(x['run'],x['party']) for x in C.S if x['set']==d}; q=f"run_id in ({','.join(map(str,{r for r,p in par}))})"
    who={};inst={};fin=collections.defaultdict(list);beg={}
    for r,t,ty,p in c.execute(f"select run_id,t,type,payload from event where {q} and feature='timeline' and type in('enemy_cast_begin','enemy_cast') and payload like '%:1238801,%' order by t"):
        p=json.loads(p); k=(r,p['instance_id'],p['caster_guid'])
        if ty=='enemy_cast_begin': who[k]=(p.get('nearest') or '')[-2:]; beg.setdefault(k,t); 
        else: fin[k].append(t)
    ks=[k for k in who if (k[0],who[k]) in par]
    print(d,'Effigies',len(ks),'finished casts each',sorted(collections.Counter(len(fin[k]) for k in ks).items()))
    dmg=collections.defaultdict(list)
    for r,g,t,p in c.execute(f"select run_id,b.name,t,payload from event e join bot b using(guid) where {q} and feature='damage' and type='done' and payload like '%:245567%' order by t"):
        dmg[(r,g[-2:])].append(t)
    F=collections.defaultdict(list)
    for z in C.S:
        if z['set']==d and C.stacks(z['m1']): F[(z['run'],z['party'],z['t0'])].append(C.stacks(z['m1'])[0])
    for lab,f in(('0-1 stacks',lambda v:max(v)<2),('2+ stacks',lambda v:max(v)>=2)):
        n=[];ne=[];dm=[];old=[]
        for (r,p,t0),v in F.items():
            if not f(v): continue
            L=[(k,t) for k in ks if k[0]==r and who[k]==p for t in fin[k] if t0-25000<=t<=t0]; n.append(len(L)); ne.append(len({k for k,_ in L})); 
            old.append(max([ (t0-beg[k])/1000 for k,_ in L if t0-6500<=fin[k][-1]] or [0]))
        if n: print('  ',lab,'Feasts',len(n),'finished casts in the 25 s before',round(sum(n)/len(n),2),'different Effigies',round(sum(ne)/len(ne),2),'oldest Effigy still casting, s, median',sorted(old)[len(old)//2],'p90',sorted(old)[int(len(old)*.9)])
