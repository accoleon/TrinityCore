"""Per archive: every keystone party's tank as compact event lists. Usage: collect.py SET. Reads SET.sqlite, writes t_SET.pkl."""
import sqlite3,json,collections,pickle,sys
CLS={10:'tank',7:'healer',1:'arms',4:'outlaw',11:'feral'}
s=sys.argv[1]; c=sqlite3.connect(f'file:{s}.sqlite?mode=ro',uri=True)
bots={g:(n,k) for g,n,k in c.execute('select guid,name,class from bot')}
key={}
for r,g,t,p in c.execute("select run_id,guid,t,payload from event where subsystem='Group' and feature='run' and type='keystone' order by t"):
    p=json.loads(p)
    if p['result']=='running' and (r,g) not in key: key[(r,g)]=(t,p)
enc=c.execute('select id,run_id,instance_id,name,opened_ms,ended_ms,result from encounter where map=2825').fetchall()
AURAS={120954,115176,1241059,132578,215479,450711,195630,325174,383701,1236616,1235057,124273,124274,124275,114052,108280,98008,98007,325092,1263408,974,61295,207498,201633}
out=[]
for (r,g),(t0,p) in key.items():
    suf=bots[g][0][-2:]; mem={CLS[k]:y for y,(n,k) in bots.items() if n[-2:]==suf and k in CLS}
    if 'tank' not in mem: continue
    ids=','.join(map(str,mem.values())); role={y:x for x,y in mem.items()}; T=mem['tank']; tn=f'Player-1-{T:08X}'
    P=dict(set=s,run=r,suf=suf,t0=t0,level=p.get('level'),mem=mem,enc=[e for e in enc if e[1]==r and e[2]==p['instance_id']],hit=[],heal=[],cast=[],clear=[],aura=[],death=[],item=[],pack=[],hpos=[],hcast=[],done=[],other=[])
    for t,y,sub,f,ty,x,yy,pl in c.execute(f"select t,guid,subsystem,feature,type,x,y,payload from event where run_id={r} and guid in ({ids}) and t>={t0} and map=2825 order by t,id"):
        ro=role[y]
        if ro=='healer' and x is not None and (not P['hpos'] or t-P['hpos'][-1][0]>=250): P['hpos'].append((t,x,yy))
        if sub=='Combat' and f=='damage' and type(ty) is str:
            if ro!='tank': continue
            q=json.loads(pl)
            if ty=='taken':
                P['hit'].append((t,q['spell'],q['source_entry'],q['source_guid'][-10:],q['source'],q['outcome'],q['damage'],q['damage_mult'] or 1,q['absorbed'],q['staggered'],q['absorbs'],q['health_removed'],q['hp'],q['max_hp'],q['killed'],q.get('taken_auras'),q['school'],q.get('vers_dr'),q.get('armor'),x,yy,q.get('dodge_pct'),q.get('front'),q['overkill'],q['blocked']))
            elif ty=='stagger_cleared': P['clear'].append((t,q['spell'],q['amount'],q['pool_before'],q['pool_after']))
            elif ty in('done','white'): P['done'].append((t,q.get('spell',0),q.get('amount',q.get('damage',0))))
        elif sub=='Combat' and f=='heal' and ty=='done':
            if tn in pl:
                q=json.loads(pl)
                if q['target_guid']==tn: P['heal'].append((t,ro,q['spell'],q['amount'],q['effective'],q['target_hp'],q['target_max_hp'],q['crit']))
        elif sub=='Combat' and f=='rotation' and ty in('cast_verified','cast_unverified'):
            q=json.loads(pl)
            if ro=='tank': P['cast'].append((t,q['spell'],ty=='cast_verified',x,yy))
            elif ro=='healer': P['hcast'].append((t,q['spell'],q.get('target','')))
        elif sub=='Combat' and f=='cooldown' and ty=='cast':
            q=json.loads(pl); P['other'].append((t,ro,'cd',q['spell'],q['line'],q['cooldown_ms']))
        elif sub=='Combat' and f=='death': P['death'].append((t,ro,ty,json.loads(pl),x,yy))
        elif sub=='Combat' and f=='metrics' and ty=='aura' and ro=='tank':
            q=json.loads(pl)
            if q['spell'] in AURAS: P['aura'].append((t,q['what'],q['spell'],q.get('stacks'),q.get('remaining_ms'),q['caster']))
        elif sub=='Items' and f=='consumable' and ro=='tank': P['item'].append((t,ty,json.loads(pl)))
        elif sub=='Group' and f=='pull' and ty in('stand_pack','capacity','chain','engaged','stand') : 
            q=json.loads(pl); P['pack'].append((t,ty,q) if ty!='stand_pack' else (t,ty,{k:q.get(k) for k in('chain','s','fighting','near','on_tank','tank_hp_pct','tank_moving','stand','step')}))
        elif sub=='Combat' and f=='timeline' and ty=='defensive' and ro=='tank': P['other'].append((t,ro,'tl',json.loads(pl)))
    out.append(P); print(s,r,suf,P['level'],len(P['hit']),sum(1 for d in P['death'] if d[1]=='tank' and d[2]=='died'),flush=True)
pickle.dump(out,open(f't_{s}.pkl','wb'))
