"""tl.py DB ENC A B: compact timeline: damage taken by members, casts of defensive/heal cooldowns, orders (state issued..landed), deaths"""
import sqlite3,sys,json
DB,enc,a,b=sys.argv[1],int(sys.argv[2]),float(sys.argv[3]),float(sys.argv[4])
c=sqlite3.connect(f'file:{DB}?mode=ro&immutable=1',uri=True)
t0,inst=c.execute('select opened_ms,instance_id from encounter where id=?',(enc,)).fetchone()
tag=('a' if inst<5 else 'b')+'abcd'[(inst-1)%4]
nm={g:{6:'DK ',2:'HP ',1:'ARM',7:'ELE',4:'SUB'}[cl] for g,n,cl in c.execute('select guid,name,class from bot') if n.endswith(tag) and len(n)>6}
CD={498:'DivProt',642:'DivShield',6940:'Sac',1022:'BoP',633:'LoH',31821:'AuraMastery',97462:'Rally',51052:'AMZ',48707:'AMS',118038:'DbtS',108271:'Astral',5277:'Evasion',1966:'Feint',31224:'Cloak',185311:'Vial',20594:'Stoneform',65116:'Stoneform',55233:'VampBlood',48792:'IBF',49028:'DRW',98008:'SLT',108280:'HTT',114052:'Ascend',31884:'Wings',207399:'APT',198103:'EarthEle',432459:'Armament',375576:'DivToll',2825:'BL',32182:'Hero',49039:'Lichborne',194679:'RuneTap',219809:'Tombstone',48743:'DeathPact',108281:'AncGuid',184364:'EnrRegen',202168:'ImpVic',1022:'BoP'}
for t,g,f,ty,x,y,pl in c.execute("select t,guid,feature,type,x,y,payload from event where run_id=2 and t between ? and ? and guid in (%s) and type in ('taken','cast_verified','order','cooldown_plan','external_plan','external_wait','deadly','died','revived','used','resurrect','fire_cd','external_release','followup','slash','cast') order by t,id"%','.join(map(str,nm)),(t0+a*1000,t0+b*1000)):
    p=json.loads(pl); T=(t-t0)/1000; w=nm[g]
    if ty=='taken':
        m=max(1,p.get('max_hp',1)); hr=p.get('health_removed',0)
        if hr/m<.03 and not p.get('killed') and p.get('absorbed',0)/m<.05: continue
        print(f"{T:7.2f} {w} hit {p.get('spell')} {p.get('source','')[:18]:18} -{100*hr/m:3.0f}% abs {100*p.get('absorbed',0)/m:3.0f} -> {100*p['hp']/m:3.0f}% mult {p.get('damage_mult')} at ({x:.0f},{y:.0f}) {'*** KILLED' if p.get('killed') else ''}")
    elif ty=='order':
        if p['kind'] in ('kick','dispel','interrupt','stop'): continue
        print(f"{T:7.2f} {w} ORDER {p['kind']} {p['bot'][:5]} {p.get('spell_name')} {p['state']} {p.get('reason','')} drv {p.get('driver_spell')} due {p.get('due_in_ms')} tgt {nm.get(p.get('target_guid'),p.get('target_guid'))}")
    elif ty in('cast_verified','cast'):
        s=p.get('spell'); 
        if s in CD and ty!='cast' or f=='cooldown': print(f"{T:7.2f} {w} CAST {f}.{ty} {CD.get(s,s)} {p.get('spell_name','')} tgt {nm.get(p.get('target_guid'),'')}")
    elif ty in('died','revived','used','resurrect'): print(f"{T:7.2f} {w} {ty.upper()} {json.dumps(p)[:200]}")
    elif ty=='external_wait': print(f"{T:7.2f} {w} extwait {json.dumps(p)[:200]}")
