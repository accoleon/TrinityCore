"""Writes each moment a member got a mushroom order in The Hoardmonger's recorded fights as the replay reads it (where the members stood, the orders they held, the mushrooms that stood then and came later): waves.py OUT DB..."""
import sqlite3,sys,json,collections
out=open(sys.argv[1],'w'); tot=mis=nw=0
for db in sys.argv[2:]:
    c=sqlite3.connect('file:%s?mode=ro'%db,uri=True)
    tag=db.split('/')[-2]
    rows=collections.defaultdict(list)
    keys={i:(k,s) for k,i,s in c.execute("select id,instance_id,started_ms from keystone_run")}
    for t,g,x,y,ty,inst,p in c.execute("select t,guid,x,y,type,instance_id,payload from event_row where subsystem='Group' and feature='controller' and type in('order','soak_unasked') and payload like '%1234740%'"):
        p=json.loads(p)
        if ty=='order' and p.get('kind')!='soak': continue
        rows[p.get('instance_id') or inst].append((t,g,x,y,ty,p))
    for inst,rs in rows.items():
        if inst not in keys: continue
        kid,st=keys[inst]
        mem=c.execute("select guid,name,role,class,spec from keystone_member where keystone_run=?",(kid,)).fetchall()
        cs={};hits=[];iss=[];held=collections.defaultdict(list)
        for t,g,x,y,ty,p in rs:
            e=cs.setdefault(p['cast_id'],{'end':[],'xy':None})
            if ty=='soak_unasked': e['end'].append(t+p['remaining_ms']); e['xy']=(p['x'],p['y'])
            else:
                if p['state']=='issued': iss.append(t)
                held[g].append((t,p['state'],p['cast_id']))
                if p['state']=='landed': e.setdefault('done',(t,g))
                if p['state'] in('issued','accepted'): e['end'].append(t+p['land_in_ms'])
                if p['state']=='landed' and e['xy'] is None: e['xy']=(x,y)
                if p.get('hit_in_ms') and p.get('hit_loss_pct',0)>5 and p['state']=='issued': hits.append((t+p['hit_in_ms'],p['hit_loss_pct']))
        good=sorted((min(e['end'])-12000,min(e['end']),i,e['xy']) for i,e in cs.items() if e['end'] and e['xy'])
        tot+=len(cs); mis+=len(cs)-len(good)
        waves=[]
        for g in good:
            if waves and g[0]<max(q[1] for q in waves[-1]): waves[-1].append(g)
            else: waves.append([g])
        for w in waves:
            ids={q[2] for q in w}; first=w[0][0]; last=max(q[1] for q in w)
            for s in [first]+sorted({t-20 for t in iss if first<t<last}):
                left=[q for q in w if 'done' not in cs[q[2]] or cs[q[2]]['done'][0]>s]
                left=[q for q in left if q[1]>s]
                if not left: continue
                end=max(q[1] for q in left)-s; ms=[]; tank=None
                for g,n,role,cl,spec in mem:
                    r=c.execute("select x,y,hp,max_hp from member_sample where guid=? and t<=? order by t desc limit 1",(g,s)).fetchone()
                    if not r or not r[2]: continue
                    R='T' if n.startswith('Morvik') else 'H' if n.startswith('Mabred') else 'R' if n.startswith('Mogrun') else 'M'
                    h=[x for x in held[g] if x[0]<=s]; h=h[-1][2] if h and h[-1][1] in('issued','accepted','fired') else 0
                    td=[d['done'][0] for d in cs.values() if 'done' in d and d['done'][1]==g and s-12000<d['done'][0]<=s]
                    ms.append((g,R,r[0]/100,r[1]/100,100*r[2]/max(r[3],1),n,h,len(td),12000-(s-max(td)) if td else 0))
                    if R=='T': tank=ms[-1]
                if len(ms)<5 or not tank: continue
                h=[q for q in hits if s<q[0]<s+end+3000]; hm=min(h)[0]-s if h else -1; hl=max(q[1] for q in h) if h else 0
                nw+=1
                out.write('W %s-%s-%.2f %d %.2f %.2f %d %.1f\n'%(tag,mem[0][1][-2:],(s-st)/1000,end+200,tank[2],tank[3],hm,min(hl,60)))
                for m in ms: out.write('M %d %s %.2f %.2f %.0f %s %d %d %d\n'%m)
                for q in left: out.write('C %d %.2f %.2f %d %d\n'%(q[2],q[3][0],q[3][1],q[0]-s,q[1]-s))
print('waves',nw,'circles',tot,'without a place',mis)
