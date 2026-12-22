"""si.py DB:RUN SPELL ...: each first pull's uses of a member's own defensive: o ordered (`defensive_order`), r by its own row, with the health then."""
import sys,sqlite3,json
db,run=sys.argv[1].split(':');c=sqlite3.connect(f'file:{db}?mode=ro',uri=True)
for sp in map(int,sys.argv[2:]):
    for e,i,o,z,res in c.execute("select id,instance_id,opened_ms,ended_ms,result from encounter where run_id=? and encounter_id=3207 order by opened_ms",(run,)).fetchall():
        who=dict(c.execute('select guid,name from encounter_player where encounter=?',(e,)));U=[]
        for g,n in who.items():
            for t,y,p in c.execute("select t,type,payload from event where run_id=? and guid=? and t between ? and ? and ((type='defensive_order') or type='cast_verified' or type='aura' or type='defensive')",(run,g,o-10000,z)):
                d=json.loads(p)
                if d.get('spell')!=sp: continue
                x=(t-o)/1000
                if y=='aura' and d.get('action') not in('apply','applied',None): continue
                k={'defensive_order':'o','cast_verified':'r','aura':'a','defensive':'d'}[y]
                if U and x-U[-1][0]<5:
                    U[-1][1].add(k)
                else: U.append([x,{k},n[:4],d.get('hp_pct')])
        print(sp,next(iter(who.values()))[-2:],res,' '.join(f"{x:.0f}{'o' if 'o' in k else 'r'}" for x,k,n,h in U))
