# ev.py db guidlist|names t0 t1 inst-enc [exclude]
import sqlite3,sys,pickle
db,inst,enc,t0,t1=sys.argv[1],int(sys.argv[2]),int(sys.argv[3]),float(sys.argv[4]),float(sys.argv[5]); who=sys.argv[6].split(',') if len(sys.argv)>6 else None
n=int(sys.argv[7]) if len(sys.argv)>7 else 0
SP={250:'Blood',65:'Holy',71:'Arms',262:'Ele',261:'Sub'}
P=[p for p in pickle.load(open(db+'.pkl','rb')) if p['inst']==inst and p['enc']==enc][n]
con=sqlite3.connect('file:/home/accoleon/.claude-personal/jobs/25936b7b/tmp/%s.sqlite?mode=ro&immutable=1'%db,uri=True)
g={k:SP[v[0]] for k,v in P['pl'].items() if not who or SP[v[0]] in who}
for r in con.execute("select t,guid,subsystem,feature,type,x,y,payload from event where run_id=2 and guid in (%s) and t between ? and ? and feature not in ('damage','heal','metrics','aura','resource','facing') and type not in ('cast_verified','cast','cast_unverified','entry') order by t"%','.join(map(str,g)),(P['a']+t0*1000,P['a']+t1*1000)):
    print(round((r[0]-P['a'])/1000,2),g[r[1]],r[3]+'.'+r[4],r[5] and round(r[5],1),r[6] and round(r[6],1),r[7][:330])
