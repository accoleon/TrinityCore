"""Orders of group cooldowns, a tank's Divine Shield and the creature hits on others after it, the death rows of a Spirit of Redemption: points.py DB..."""
import sqlite3,json,collections,sys
for db in sys.argv[1:]:
    c=sqlite3.connect(f'file:{db}?mode=ro',uri=True); print('==',db)
    UE={i:(e,n) for i,e,n in c.execute('select id,entry,name from unit')}
    G=collections.Counter(); 
    for k,i,s0,rt in c.execute('select id,instance_id,started_ms,route from keystone_run where run_id=2 order by route,instance_id').fetchall():
        M={g:(n,s,r) for g,n,s,r in c.execute('select guid,name,spec,role from keystone_member where keystone_run=?',(k,))}
        ids=','.join(map(str,M))
        last={}
        for t,g,p in c.execute(f"select t,guid,payload from event_row where run_id=2 and type='order' and guid in ({ids}) and t between ? and ? order by t",(s0,s0+260000)):
            d=json.loads(p)
            if d.get('kind')=='group_cooldown' and d.get('reason')!='own': last[d['order_id']]=(round((t-s0)/1000,1),d.get('spell'),d.get('state'),d.get('reason'))
        for o in last.values():
            G[(o[1],o[2],o[3])]+=1
            if o[3]=='busy': print('  busy',rt[-8:],i,o)
        for g,(n,s,r) in M.items():
            if s!=66: continue
            S=sorted({t for t,p in c.execute("select t,payload from event_row where run_id=2 and guid=? and t between ? and ? and payload like '%642%'",(g,s0,s0+260000)) if json.loads(p).get('spell') in(642,'642') and json.loads(p).get('state','fired')=='fired'}); S=[(t,) for j,t in enumerate(S) if not j or t-S[j-1]>9000]
            for t, in S:
                H=collections.Counter()
                for tt,v,src in c.execute(f"select t,guid,source from damage_taken where run_id=2 and guid in ({ids}) and guid<>? and spell in(0,1) and t between ? and ?",(g,t,t+4000)):
                    H[(int((tt-t)//1000),M[v][0])]+=1
                print('  Divine Shield',i,round((t-s0)/1000,1),'melee hits on others by second',dict(H))
        for t,g,ty,p in c.execute(f"select t,guid,type,payload from event_row where run_id=2 and type in('died','spirit_ended') and guid in ({ids}) and t between ? and ? order by t",(s0,s0+300000)):
            d=json.loads(p)
            if ty=='spirit_ended' or d.get('via')=='spirit_of_redemption': print('  spirit',rt[-8:],i,round((t-s0)/1000,1),ty,d.get('via'),d.get('spirit_ms'))
    for k,v in sorted(G.items(),key=str): print('  order',k,v)
