# the checks of the saving cooldowns: tank alive at 130 s, what stood ready at each tank death, who got Lay on Hands and Fortifying Brew at what health,
# the Stagger tick before each key's worst moment. Usage: python3 saves.py bots-events.sqlite NAME
import sqlite3,json,sys,bisect,collections as C,statistics as S
db,name=sys.argv[1:3]; d=sqlite3.connect(f'file:{db}?mode=ro',uri=True); run=d.execute('select max(run_id) from keystone_run').fetchone()[0]
TANK={268,250,66,73,104,581}; HEAL={65,256,257,264,270,105,1468}
SAVES={268:{115203:'Fortifying Brew',1241059:'Celestial Infusion'},65:{633:'Lay on Hands',6940:'Blessing of Sacrifice'},257:{47788:'Guardian Spirit'},256:{33206:'Pain Suppression'},
 104:{22812:'Barkskin',61336:'Survival Instincts'},73:{871:'Shield Wall',12975:'Last Stand'},250:{48792:'Icebound Fortitude',55233:'Vampiric Blood'},66:{31850:'Ardent Defender',86659:'Guardian of Ancient Kings',633:'Lay on Hands'},105:{102342:'Ironbark'},270:{116849:'Life Cocoon'}}
un=dict(d.execute('select id,name from unit'))
print('#',name); alive=C.Counter(); keys=C.Counter(); others=C.defaultdict(list); ticks=[]; press=[]
for ki,inst,st,route in d.execute('select id,instance_id,started_ms,route from keystone_run where run_id=? order by 2',(run,)).fetchall():
    M=d.execute('select guid,spec from keystone_member where keystone_run=?',(ki,)).fetchall(); sp=dict(M); tank=next(g for g,s in M if s in TANK); end=st+130000
    HP={g:d.execute('select t,100.0*hp/max_hp from member_sample where run_id=? and guid=? and t between ? and ? order by t',(run,g,st-5000,end+3000)).fetchall() for g in sp}
    def hp(g,t):
        i=bisect.bisect_right([x[0] for x in HP[g]],t)-1; return HP[g][i][1] if i>=0 else 100.0
    dead=[(t,g) for t,g in d.execute(f"select t,guid from damage_taken where run_id=? and killed=1 and guid in({','.join(map(str,sp))}) and t between ? and ? order by t",(run,st,end))]
    td=[t for t,g in dead if g==tank]; keys[route]+=1; alive[route]+=not td
    others[route]+=[(inst,round((t-st)/1000),sp[g]) for t,g in dead]
    used=C.defaultdict(list); cd={}
    for g,t,p in d.execute("select guid,t,payload from event_row where run_id=? and feature='cooldown' and type='cast' and t between ? and ?",(run,st-600000,end)):
        if g in sp: j=json.loads(p); used[g,j['spell']].append(t); cd[g,j['spell']]=j['cooldown_ms']
    # a cast every reader of the archive sees, for what the cooldown rows leave out
    for g,t,p in d.execute("select guid,t,payload from event_row where run_id=? and type in('cast_verified','cast_unverified','full_heal','guard_spent','defensive') and t between ? and ?",(run,st-30000,end)):
        j=json.loads(p)
        if g in sp and j.get('what')!='refused' and j.get('spell') in(633,6940,115203,1241059,119582,115399,47788,33206,22812,61336,871,12975): used[g,j['spell']].append(t)
    for g,t,p in d.execute("select guid,t,payload from event_row where run_id=? and type='order' and payload like '%\"state\":\"fired\"%' and t between ? and ?",(run,st-30000,end)):
        j=json.loads(p)
        if g in sp and j.get('spell') in(633,6940,115203,1241059): used[g,j['spell']].append(t)
    for g,t,p in d.execute("select guid,t,payload from event_row where run_id=? and feature='consumable' and type='used' and t between ? and ?",(run,st-30000,end)):
        if g in sp: used[g,json.loads(p).get('category')].append(t)
    forb=[(t,g,w) for t,g,w in d.execute("select t,guid,what from member_aura where run_id=? and spell=25771 and t between ? and ?",(run,st-60000,end)) if g in sp]
    if route=='log-24460440':
        T=d.execute('select t,health_removed+coalesce(absorbed,0) from damage_taken where run_id=? and guid=? and spell=124255 and t between ? and ? order by t',(run,tank,st+30000,end)).fetchall()
        low=td[0] if td else min((x for x in HP[tank] if x[0]>=st+30000),key=lambda x:x[1])[0]
        v=[x[1]/1000 for x in T if low-3000<=x[0]<=low]; ticks.append(max(v) if v else 0)
        print(f' key {inst}: tank',f'dead {(td[0]-st)/1000:.1f}' if td else 'alive',f'worst moment {(low-st)/1000:.1f} at {0 if td else hp(tank,low):.0f} percent, Stagger tick before it {max(v) if v else 0:.0f}k (peak of the key {max((x[1] for x in T),default=0)/1000:.0f}k)')
    for t in td[:1]:
        out=[]
        for g in sp:
            if g!=tank and sp[g] not in HEAL: continue
            for s,n in {**SAVES.get(sp[g],{}),**({'healthstone':'Healthstone','heal_potion':'health potion'} if g==tank else {})}.items():
                c=cd.get((g,s),{633:600000,6940:120000,115203:360000,1241059:45000,'healthstone':600000,'heal_potion':600000}.get(s,120000)); u=[x for x in used[g,s] if x<=t]
                r='never pressed' if not u else f'pressed {(t-max(u))/1000:.1f} s before'
                if not u or max(u)+c<=t-1500: out.append(f'{n} READY ({r})')
                else: out.append(f'{n} {r}')
            if g!=tank: out.append(f'healer hp {hp(g,t-1000):.0f}'+(' dead' if any(x<t and y==g for x,y in dead) else ''))
        b=[(t-x)/1000 for x in sorted(set(used[tank,119582])) if x<=t]
        print(f'   {route} key {inst} spec {sp[tank]} dead {(t-st)/1000:.1f}: health at -3..0',*[f'{hp(tank,t-1000*k):.0f}' for k in(3,2.5,2,1.5,1,.5)],'|',', '.join(out),'| Purifying Brew s before',[round(x,1) for x in b[-3:]],'| Forbearance on tank',any(g==tank and w=='apply' and t-30000<x<t for x,g,w in forb))
    # presses of the long ones
    for (g,s),L in used.items():
        if s not in(633,115203): continue
        seen=[]
        for t in sorted(L):
            if t<st or (seen and t-seen[-1]<3000): continue
            seen.append(t); tgt=g; pj=None; own=None
            for t2,ty,p in d.execute("select t,type,payload from event_row where run_id=? and guid=? and t between ? and ? and payload like ?",(run,g,t-400,t+400,f'%{s},%')):
                j=json.loads(p)
                if ty=='defensive' and j.get('spell')==s: pj=j.get('projection_pct')
                if ty=='order' and j.get('kind')=='external' and j.get('spell')==s and j.get('projected_pct') is not None: pj=j['projected_pct']
                if ty=='full_heal' and j.get('target_guid'): tgt=j['target_guid']; own=j.get('hp_pct')
                if ty in('external_cast','order') and j.get('spell')==s and j.get('kind','external')=='external' and j.get('target_guid'): tgt=j['target_guid']
            press.append((route,inst,s,round((t-st)/1000,1),sp.get(g),sp.get(tgt,tgt),round(own if own is not None else min(hp(tgt,t-600),hp(tgt,t-100))) if tgt in sp else None,pj))
print('24460440: tank alive',alive['log-24460440'],'of',keys['log-24460440'])
if ticks: print(f'median Stagger tick before the worst moment {S.median(ticks):.0f}k; keys',[round(x) for x in ticks])
for r in sorted(keys):
    if r!='log-24460440': print(r,'deaths',others[r])
print('deaths on the other routes',sum(len(v) for r,v in others.items() if r!='log-24460440'),'; 24460440',len(others['log-24460440']))
print('presses of Lay on Hands 633 and Fortifying Brew 115203: route, key, spell, s, presser, target, health of the target, projection')
for p in press: print('  ',p)
