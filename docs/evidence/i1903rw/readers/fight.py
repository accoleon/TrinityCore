import sqlite3,json,sys,collections
db=sqlite3.connect("file:/home/accoleon/.claude-personal/jobs/25936b7b/tmp/ro.sqlite?mode=ro",uri=True)
names=dict(db.execute("select guid,name from bot"))
k=sys.argv[1]; t0=int(sys.argv[2]); a,b=float(sys.argv[3])*1000,float(sys.argv[4])*1000
mind=float(sys.argv[5]) if len(sys.argv)>5 else 0.08
R={'Kedrel':'TANK','Braeva':'HEAL','Braevb':'HEAL','Gouglo':'ELE ','Gelvei':'ARMS','Tethou':'ROG '}
sp={}
for t,g,ty,f,p in db.execute("select t,guid,type,feature,payload from event where run_id=2 and t between ? and ? and (type in('taken','died') or feature='cooldown' or (feature='heal' and type='done') or (feature='rotation' and type in('external_cast')) or type='defensive' or type='raid_cooldown_cast')",(t0+a,t0+b)):
    n=names.get(g,'?')
    if not n.endswith(k): continue
    j=json.loads(p); w=(t-t0)/1000
    r=R.get(n[:6],n)
    if ty=='taken':
        if j['kind']=='melee' and r=='TANK' and j['damage']<0.2*j['max_hp']: continue
        if j['damage']+j['absorbed']<mind*j['max_hp']: continue
        print(f"{w:7.2f} {r} took {j['spell']:>8} {j['source'][:16]:16} dmg {100*j['damage']/j['max_hp']:.0f}% abs {100*j['absorbed']/j['max_hp']:.0f}% orig {j['original']/1e6:.2f}M hp-> {100*(j['hp'])/j['max_hp']:.0f}% {'KILLED' if j['killed'] else ''}")
    elif ty=='died': print(f"{w:7.2f} {r} DIED")
    elif f=='heal' :
        if j['effective']>0.12*j['target_max_hp'] : print(f"{w:7.2f}    {r} heals {j['target'][:6]} {j['spell']} {100*j['effective']/j['target_max_hp']:.0f}% -> {j['target_hp_pct']:.0f}%")
    elif f=='cooldown' and ty=='cast': print(f"{w:7.2f}    {r} CD {j['spell']}")
    elif ty=='external_cast': print(f"{w:7.2f}    {r} EXT {j['spell']} -> {j['target']}")
