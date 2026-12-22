# classify.py FILES... : every carry gather by outcome, from the stand_pack rows (who is attacked), the damage taken from the carried creatures and the pull rows
import sqlite3,sys,json,collections as C,statistics as st,re
out=[]
SP={'Viad':'Brew','Kuko':'Resto','Tufl':'Feral','Tret':'Arms','Saed':'Outlaw'}
seen=set()
for f in sys.argv[1:]:
    c=sqlite3.connect(f)
    for w,ar,run,t0,tank,sfx,pl in c.execute("select id,arch,run_id,t,tank,party,payload from win").fetchall():
        if (t0,sfx) in seen: continue
        seen.add((t0,sfx))
        nm={g:n for g,n in c.execute("select guid,name from nm where arch=?",(ar,))}
        own={g for g,n in nm.items() if n[-2:]==sfx and abs(g-tank)<=5}
        d0=json.loads(pl)
        ks=[(t,json.loads(p)) for t,p in c.execute("select t,payload from ev where win=? and feature='KEY' order by t",(w,))]
        lv=next((k.get('level') for t,k in reversed(ks) if k.get('level')),0) or d0.get('key_level')
        key=max([t for t,k in ks if k.get('result')=='running'],default=None)
        pr=[((t-t0)/1000,ty,json.loads(p)) for t,ty,p in c.execute("select distinct t,type,payload from ev where win=? and feature='W:pull' and t>=? order by t",(w,t0-50))]
        nxt=next((a for a,ty,d in pr if a>1 and ty=='chain' and d['result']=='begin'),999)
        regroup=next((a for a,ty,d in pr if ty=='chain' and d['result']=='carry_to_boss' and a<nxt),None)
        bp=next(((a,d) for a,ty,d in pr if ty=='carry' and a>0 and d['result'] in('boss_pulled','boss_joined','boss_pull_failed') and a<nxt),None)
        endp=next((a for a,ty,d in pr if ty=='walk_plan' and d['result']=='ended' and a>0),None)
        # The party's own boss pull: its carry lane's boss_done row (the archive's encounter rows are every party's).
        E=next((a for a,ty,d in pr if ty=='carry' and a>0 and d['result']=='boss_done' and d.get('alive')),None); kill=None
        wipe=next(((t-t0)/1000 for t,p in c.execute("select t,payload from ev where win=? and feature='W:wipe' and t>? order by t",(w,t0)) if '"detected"' in p),None)
        # The carry ends with its gather (the boss pull or its failure, or the stand), so the fight after it is not read as the walk.
        stop=min(v for v in (E if E is not None and E>0 else 999, bp[0] if bp else 999, endp if endp is not None and endp>1 else 999, wipe or 999, 149))
        pk=[((t-t0)/1000,json.loads(p)) for t,p in c.execute("select t,payload from ev where win=? and feature='pull' and type='stand_pack' and t>? order by t",(w,t0))]
        first=next((a for a,d in pk if d['fighting']>0),None)
        loose=[(a,d['fighting'],d['fighting']-d['on_tank']) for a,d in pk if first is not None and first<=a<=stop+0.1]
        ls=sum(1 for a,n,l in loose if l>0)*0.5
        maxl=max([l for a,n,l in loose],default=0)
        far=[d['far_yd'] for a,d in pk if first is not None and (regroup or first)<=a<=stop+0.1]
        cr=C.Counter(); dead=[]
        carried={'Curious Yearling','Territorial Matriarch','Thornclaw Gatherer','Earthwhisper Tender','Spirit of Hunger','Starvation Effigy','Keen-Eyed Striker'}
        mx={}
        for t,g,p in c.execute("select t,guid,payload from ev where win=? and feature='damage' and type='taken'",(w,)):
            r=(t-t0)/1000
            if first is None or not first<=r<=stop or g==tank or g not in own: continue
            d=json.loads(p)
            if d.get('source_entry') and d.get('source') in carried and d.get('kind')!='periodic': cr[SP.get(nm.get(g,'?')[:4],'?')]+=100*(d['health_removed']+d['absorbed'])/d['max_hp']
        for t,g,p in c.execute("select t,guid,payload from ev where win=? and feature='death' and type='died' order by t",(w,)):
            r=(t-t0)/1000
            if g in own and 0<r<=stop+0.5: dead.append((round(r),SP.get(nm.get(g,'?')[:4],'?')))
        # Windows whose bots were deleted and staged again under one name while the archive ran: their rows are two parties'.
        if 'i1903gz' in f and w in(6,9,12): oc='not read'
        elif endp is not None and endp<=0.5 and bp is None: oc='way pull'
        elif first is None: oc='wipe' if wipe and wipe<=stop+1 else 'delivered, no second rows' if bp and bp[1]['result'] in('boss_pulled','boss_joined') and (bp[1].get('carried_alive') or 0)>0 else 'no second rows' if re.search('i1903b[jnoq]',f) else 'way pull' if endp is not None and endp<=1 else 'nothing drawn'
        elif wipe and wipe<=stop+1: oc='wipe'
        elif dead: oc='death'
        elif maxl and sum(cr.values())>=40: oc='turned'
        elif bp and bp[1]['result']!='boss_pull_failed' or (E is not None and bp is None and E<=stop+0.1): oc='delivered'
        elif bp: oc='held, boss not pulled'
        elif endp is not None and endp<149: oc='held to the stand'
        else: oc='other'
        # alive at boss open
        out.append(dict(f=re.sub(r'_.*','',f.split('/')[-1]),w=w,p=sfx,lv=lv,at=round((t0-key)/1000) if key else None,legs=d0['creatures'],byd=round(d0['boss_yd']),first=first,rg=regroup,end=bp[0] if bp else endp,res=bp[1]['result'] if bp else None,alive=bp[1].get('carried_alive') if bp else None,yd=bp[1]['boss_yd'] if bp else None,ls=ls,maxl=maxl,n=max([n for a,n,l in loose],default=0),far=st.median(far) if far else None,farmax=max(far,default=None),hit=dict((k,round(v)) for k,v in cr.items()),dead=dead,wipe=wipe,E=E,kill=kill,oc=oc,why=next((d.get('why') for a,ty,d in pr if ty=='walk_plan' and d['result']=='ended' and a>0),None)))
g=C.defaultdict(C.Counter)
for o in out:
    fx=lambda v:'-' if v is None else f"{v:.0f}"
    print(f"{o['f']:9} {o['w']:2d} {o['p']} +{o['lv']} at {fx(o['at'])} legs {o['legs']} n{o['n']} bossyd {o['byd']} draw {fx(o['first'])} walk {fx(o['rg'])} end {fx(o['end'])} {o['res']} al{o['alive']} yd{fx(o['yd'])} loose {o['ls']:.0f}s max{o['maxl']} far {fx(o['far'])}/{fx(o['farmax'])} hit {o['hit']} dead {o['dead']} wipe {fx(o['wipe'])} boss {fx(o['E'])} {o['kill']} => {o['oc']}")
    g[(o['f'])][o['oc']]+=1
for k,v in g.items(): print(k,dict(v))
print(dict(sum(g.values(),C.Counter())))
json.dump(out,open('/home/accoleon/wowmidnight-runtime/scratch-i1903ij/classes.json','w'))
