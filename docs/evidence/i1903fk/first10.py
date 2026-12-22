import sys,collections,json; sys.path.insert(0, '../i1903ev')
import hoardlib as h, math
for spec,ids in (('/tmp/fk/dj5.sqlite:8,9',(28,31,41,43,33,37)),('/tmp/fk/dd.sqlite:5',(4,18,21))):
    con,runs=h.connect(spec)
    for p in h.pulls(con,runs):
        if p['id'] not in ids: continue
        print('\npull',p['id'],p['party'])
        bg=[g for g,s in p['members'].items()]
        q=con.execute("select t,feature,type,payload from event where guid in (%s) and t between ? and ? and ((feature='pull' and type in ('carry','prepull')) or type in ('boss_pulled')) order by t"%','.join(map(str,bg)),(p['start']-60000,p['start']+15000)).fetchall()
        for t,f,ty,pl in q:
            x=json.loads(pl); print('   %.1f %s'%((t-p['start'])/1000,ty),{k:x[k] for k in ('result','why','carried_alive','seconds','boss_yd','creatures','member') if k in x})
        for spec_ in ('Arms','Feral','Outlaw','Resto','Brew'):
            g=[x for x,s in p['members'].items() if s==spec_][0]
            r=con.execute("select t,x,y,subsystem,feature,type,payload from event where guid=? and t between ? and ? order by t",(g,p['start']-8000,p['start']+12000)).fetchall()
            pos=[(round((t-p['start'])/1000),round(x),round(y)) for t,x,y,*_ in r if x]
            pp=[]; 
            for a in pos:
                if not pp or a[0]>=pp[-1][0]+3: pp.append(a)
            c=[(round((t-p['start'])/1000,1),(json.loads(pl).get('spell'))) for t,x,y,s,f,ty,pl in r if (f,ty)==('rotation','cast')]
            o=collections.Counter((f,ty,json.loads(pl).get('why') or json.loads(pl).get('reason') or json.loads(pl).get('result')) for t,x,y,s,f,ty,pl in r if (f,ty) not in (('rotation','cast'),('damage','done'),('heal','done'),('damage','white'),('damage','taken'),('rotation','cast_verified'),('metrics','aura')) and t<p['start']+10000 and t>p['start']-2000)
            print('  ',spec_,'pos',' '.join('%d(%d,%d)'%a for a in pp),'\n        casts',c[:22],'\n        ',[(a,n) for a,n in o.most_common(7)])
