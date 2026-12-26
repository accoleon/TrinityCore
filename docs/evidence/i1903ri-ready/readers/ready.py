"""ready.py DB:RUN... [--until S] [-v]: every death of a key: member, killer, what stood ready (own and external, from the death row), how long the member stood
under 40 percent, the healer's state, and the orders, waits and refusals on the member in the seconds before. The last table counts the reasons."""
import sqlite3,json,math,sys,collections as C
HE=(257,256,264,65,105,270,1468); TK=(250,581,104,268,66,73)
OWNSAVE={642:'Divine Shield',45438:'Ice Block',31224:'Cloak',61336:'Survival Instincts',22812:'Barkskin',102558:'Incarnation',50334:'Berserk',48792:'Icebound',55233:'Vampiric Blood',115203:'Fortifying Brew',120954:'Fortifying Brew',118038:'Die by the Sword',5277:'Evasion',108271:'Astral Shift',342245:'Alter Time',498:'Divine Protection',403876:'Divine Protection',235450:'Prismatic Barrier',1966:'Feint',104773:'Unending Resolve',108416:'Dark Pact',22842:'Frenzied Regeneration',55342:'Mirror Image',185311:'Crimson Vial',49039:'Lichborne',1241059:'Celestial Infusion',322507:'Celestial Brew',122278:'Dampen Harm',871:'Shield Wall',12975:'Last Stand',97462:'Rallying Cry',86659:'Guardian of Ancient Kings',31850:'Ardent Defender',47585:'Dispersion',19236:'Desperate Prayer'}
EXT={633:'Lay on Hands',6940:'Sacrifice',1022:'Protection',47788:'Guardian Spirit',33206:'Pain Suppression',102342:'Ironbark',116849:'Life Cocoon',98008:'Spirit Link',204018:'Spellwarding'}
V='-v' in sys.argv; until=10**9
a=[x for x in sys.argv[1:] if x!='-v']
if '--until' in a: i=a.index('--until'); until=float(a[i+1]); del a[i:i+2]
tot=C.Counter(); keys=0; out=[]
def name(m): return OWNSAVE.get(m) or EXT.get(m) or str(m)
for spec in a:
    db,rn=spec.rsplit(':',1); d=sqlite3.connect(f'file:{db}?mode=ro',uri=True); tag=db.split('/')[-1].split('.')[0]; rn=int(rn)
    for k,i,rt,st,en in d.execute('select id,instance_id,route,started_ms,ended_ms from keystone_run where run_id=?',(rn,)).fetchall():
        keys+=1; M={g:(n,s) for g,n,s in d.execute('select guid,name,spec from keystone_member where keystone_run=?',(k,))}
        h=next((g for g in M if M[g][1] in HE),None); byn={v[0]:g for g,v in M.items()}
        rows=[(t,g,json.loads(p)) for t,g,p in d.execute("select t,guid,payload from event_row where run_id=? and instance_id=? and feature='death' and type='died' order by t",(rn,i)).fetchall() if g in M]
        up=[(t,g) for t,g in d.execute("select t,guid from event_row where run_id=? and instance_id=? and feature='death' and type='revived'",(rn,i)).fetchall()]
        for t,g,p in rows:
            if t<st or (t-st)/1000>until: continue
            dead=[x for x in M if x!=g and any(y==x and u<=t for u,y,_ in rows) and max(u for u,y,_ in rows if y==x and u<=t)>max([u for u,y in up if y==x and u<=t] or [0])]
            H=d.execute('select t,hp,max_hp,damage,absorbed,spell,health_removed,source from damage_taken where run_id=? and guid=? and t between ? and ? order by t,id',(rn,g,t-12000,t+200)).fetchall()
            S=d.execute('select t,hp,max_hp,x,y,flags,spell from member_sample where run_id=? and guid=? and t between ? and ? order by t',(rn,g,t-12000,t)).fetchall()
            pts=sorted([(x[0],100*x[1]/max(1,x[2])) for x in S]+[(x[0],100*(x[1])/max(1,x[2])) for x in H if x[0]<t-5])
            low=0
            for u,v in reversed([q for q in pts if q[0]<t-5]):
                if v>=40: break
                low=t-u
            def hp(ms):
                w=[v for u,v in pts if u<=t-ms]; return w[-1] if w else 100
            hs=d.execute('select x,y,hp,max_hp,flags,spell from member_sample where run_id=? and guid=? and t<=? order by t desc limit 1',(rn,h,t-300)).fetchone() if h else None
            dist=math.dist(hs[:2],S[-1][3:5])/100 if hs and S else -1
            rd=p.get('ready') or {}; own=[x[0] for x in rd.get('own',[]) if x[1]==0]; ex=[x[1] for x in rd.get('externals',[]) if x[2]==0 and x[0] not in dead and not(x[0]==g and x[1]==6940)]
            nm=M[g][0]; ev=d.execute("select t,feature,type,payload,guid from event_row where run_id=? and instance_id=? and t between ? and ? and type in ('order','external_wait','full_heal','defensive_order','defensive_hold','defensive_worth','cast_refused','interrupt','blow_heal','defensive') order by t,id",(rn,i,t-6000,t+100)).fetchall()
            keep=[]
            for u,f,ty,pl,eg in ev:
                q=json.loads(pl); on=q.get('target')==nm or (eg==g and ty in('defensive_order','defensive_hold','defensive_worth','defensive','cast_refused'))or q.get('target_guid')==g
                if ty=='order' and not(on and q['kind'] in('external','defensive','blow','cooldown') or q.get('bot')==nm and q['kind'] in('defensive',)): continue
                if ty=='interrupt' and eg!=h: continue
                if on or ty in('order','full_heal','interrupt'): keep.append((u,ty,q,eg))
            forb=d.execute("select t,what from member_aura where run_id=? and guid=? and spell=25771 and t<? order by t desc limit 1",(rn,g,t)).fetchone(); forb=bool(forb and forb[1]!=0 and t-forb[0]<30000) if forb else False
            r=dict(tag=tag,run=rn,key=k,inst=i,route=rt,s=(t-st)/1000,m=nm,spec=M[g][1],tank=M[g][1] in TK,healer=g==h,killer=p.get('killer_name'),spell=H[-1][5] if H else 0,hit=100*(H[-1][6] or 0)/max(1,H[-1][2]) if H else 0,low=low,hp=[hp(x) for x in(3000,1500,500,5)],dist=dist,hdead=h in dead,ndead=len(dead),own=own,ext=ex,forb=forb,hspell=hs[5] if hs else 0,ev=[(round((u-t)/1000,2),ty,q) for u,ty,q,_ in keep])
            out.append(r)
json.dump(out,open('/home/accoleon/wowmidnight-runtime/evidence/i1903ri-ready/work/'+('deaths.json' if until>1e8 else 'deaths-until.json'),'w'))
for r in out:
    print(f"{r['tag']} key {r['key']} i{r['inst']} {(r['route'] or '')[-8:]} {r['s']:7.1f} {r['m']}/{r['spec']}{'T' if r['tank'] else 'H' if r['healer'] else ''} by {r['killer']} {r['spell']} for {r['hit']:.0f}% | hp 3s/1.5/.5/last {'/'.join('%.0f'%x for x in r['hp'])} under40 {r['low']/1000:.1f}s | healer {'DEAD' if r['hdead'] else '%.0fyd casts %s'%(r['dist'],r['hspell'])} dead {r['ndead']}{' FORB' if r['forb'] else ''} | own {[name(x) for x in r['own']]} ext {[name(x) for x in r['ext']]}")
    if V:
        for u,ty,q in r['ev'][-14:]: print('     ',u,ty,{a:b for a,b in q.items() if a in('kind','spell','state','reason','why','need','held','open','endangered','hp_pct','projected_pct','cross_in_ms','answers','waited','result','target','what','left_ms','cast_left_ms','short','land_in_ms')})
print('keys',keys,'deaths',len(out))
