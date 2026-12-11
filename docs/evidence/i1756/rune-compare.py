# usage: cmp.py <encounter id>  - per-bot rune numbers against the reference player
import json,sqlite3,sys,re,collections as C
encs=[int(x) for x in sys.argv[1].split(',')]
db=sqlite3.connect('file:/home/accoleon/wowmidnight-runtime/stacks/active/i1756/logs/worldserver/bots-events.sqlite?mode=ro',uri=True)
stage='/home/accoleon/wowmidnight/stacks/active/i1756/tree/docs/evidence/i1756/nekzali-runes.stage'
label={};ref=None
for l in open(stage):
    if l.startswith('# reference-player: '): ref=l.split(': ',1)[1].strip()
    elif l.startswith('bot '): label[l.split()[1]]=ref
R=json.load(open('/home/accoleon/wowmidnight/docs/reference/wcl/3470-raid-finder-nekzali.json'))
E=json.load(open((sys.argv[2] if len(sys.argv)>2 else '/tmp/i1756s/runeevents.json')))['kills'][0]
rdur=E['duration_s']/60
actor={p['name']:p['actor_id'] for p in R['players']}
SP={1289063:'Echo release',1286970:'UF dmg',1263002:'UF heal',1286716:'Orb dmg',1286721:'Orb heal',1287663:'Ling dmg',1287665:'Ling heal',1287955:'Shell',1287908:'Mend'}
BUF={1287774:'BurningHaste',1287772:'CritPower',1287771:'Masterful',1287770:'Versatile',1287425:'OrbsAura',1287955:'ShellBuff'}
refamt=C.defaultdict(lambda:[0,0])
for e in E['events']:
    if e['type'] in('damage','heal') and e['ability'] in SP:
        try: a=int(e['source'].split('#')[1])
        except: continue
        r=refamt[(a,e['ability'])]; r[0]+=e.get('amount',0)+(e.get('absorbed') or 0); r[1]+=1
Q=','.join(map(str,encs))
dur=0
for enc in encs:
    row=db.execute('select encounter_id,opened_ms,ended_ms,result,name from encounter where id=?',(enc,)).fetchone()
    dur+=(row[2]-row[1])/60000; print('encounter',enc,row,'%.1f s'%((row[2]-row[1])/1000))
players={g:n for g,n in db.execute('select guid,name from encounter_player where encounter in (%s)'%Q)}
ours=C.defaultdict(lambda:[0,0])
for g,s,amt,ab,hits,kind in db.execute('select guid,spell,amount,absorbed,hits,kind from encounter_spell where encounter in (%s) and kind in (\'damage\',\'heal\',\'taken\') and spell in (%s)'%(Q,','.join(map(str,SP)))):
    if s==1287955 and kind!='taken': continue
    if s!=1287955 and kind=='taken': continue
    o=ours[(g,s)]; o[0]+=amt+ab; o[1]+=hits
aur=C.defaultdict(lambda:[0,0,0])
for g,s,app,up,rf in db.execute('select guid,spell,applications,uptime_ms,refreshes from encounter_aura where encounter in (%s) and self=1 and spell in (%s)'%(Q,','.join(map(str,BUF)))):
    a=aur[(g,s)]; a[0]+=app; a[1]+=up; a[2]+=rf
tot=C.Counter()
for g,n in sorted(players.items(), key=lambda x:x[1]):
    lab=label.get(n) or label.get(n[:-1]) 
    if not lab: continue
    aid=actor[lab]
    out=[]
    for s,nm in SP.items():
        o=ours.get((g,s),[0,0]); r=refamt.get((aid,s),[0,0])
        if o[1]==0 and r[1]==0: continue
        tot['ours',s]+=o[0]; tot['ref',s]+=r[0]
        ratio=(o[0]/dur)/(r[0]/rdur) if r[0] else float('nan')
        out.append(f"{nm}: {o[0]/dur:,.0f}/min {o[1]/dur:.1f}hpm vs {r[0]/rdur:,.0f}/min {r[1]/rdur:.1f}hpm x{ratio:.2f}")
    bl={b['spell']:b for b in R['player_buffs'].get(lab,{}).get('auras',[])}
    for s,nm in BUF.items():
        a=aur.get((g,s)); b=bl.get(s)
        if not a and not b: continue
        a=a or [0,0,0]
        ours_pm=(a[0]+a[2])/dur; up=a[1]/(dur*600)
        out.append(f"{nm}: app+refresh {ours_pm:.1f}/min up {up:.0f}% vs {b['per_min'] if b else 0}/min up {b['uptime_pct'] if b else 0}%")
    print(f"{n:12} {lab:24} | "+' | '.join(out))
print('raid rune totals per min (ours vs ref):')
for s,nm in SP.items():
    print(f"  {nm}: {tot['ours',s]/dur:,.0f} vs {tot['ref',s]/rdur:,.0f}")
