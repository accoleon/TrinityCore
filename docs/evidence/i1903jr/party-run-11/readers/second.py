import sqlite3,json,math
for db,R in (('/home/accoleon/wowmidnight-runtime/evidence/i1903jr/unpacked/run11.sqlite',None),):
    c=sqlite3.connect(f'file:{db}?mode=ro',uri=True); n=dict(c.execute('select guid,name from bot')); R=R or c.execute('select max(run_id) from event').fetchone()[0]
    for s in 'va vb vc vd ve vf wa wb wc wd we wf'.split():
        M={g:x[:4] for g,x in n.items() if x[-2:]==s}; q=','.join(map(str,M)); g_={v:g for g,v in M.items()}
        stands=[];seen=set();pl={}
        for t,y,p in c.execute(f"select t,type,payload from event where run_id=? and guid in ({q}) and feature='pull' and type in ('chain','capacity') order by t",(R,)):
            d=json.loads(p)
            if y=='chain' and d['result']=='stand' and d['chain'] not in seen: seen.add(d['chain']); stands.append((t,d['chain']))
            if y=='capacity' and d.get('result')=='decide': pl[d['chain']]=(d.get('route_pulls'),d.get('chosen'),d.get('beside'))
        if len(stands)<2: continue
        S,ch=stands[1]
        def pos(g,t):
            r=c.execute('select x,y from event where run_id=? and guid=? and x is not null and t<=? order by t desc limit 1',(R,g,t)).fetchone(); return r
        yd=round(math.dist(pos(g_['Kuko'],S),pos(g_['Viad'],S)),1)
        hit=[json.loads(p) for p, in c.execute("select payload from event where run_id=? and guid=? and feature='damage' and type='taken' and t between ? and ?",(R,g_['Kuko'],S-5000,S+10000))]
        hp=round(100*sum(h['health_removed']/h['max_hp'] for h in hit if h.get('source_entry') in (241808,241809)))
        died=c.execute("select count(*) from event where run_id=? and guid=? and feature='death' and type='died' and t between ? and ?",(R,g_['Kuko'],S-5000,S+10000)).fetchone()[0]
        print('run',R,s,'chain',ch,'pulls',pl.get(ch),'healer yd from tank at stand',yd,'Matriarch+Yearling damage on healer -5..+10 s',hp,'% max, died',died)
