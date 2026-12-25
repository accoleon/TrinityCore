# ridge and snow field: what the members take per second (non-tank, % of nothing: M), pulses and hits by spell, ours beside the logs; Cryo Surge's carry time. usage: spells.py DB RUN
import sys,json,sqlite3,pickle,collections as C,statistics as S
from parts import *
refs={r['run']:r for r in pickle.load(open('/home/accoleon/wowmidnight-runtime/evidence/i1903nm-spirit/work/refs.pkl','rb'))}
SP={1239871:'CryoSplash',1239860:'Cryo',1296519:'RumblWard',1241464:'GlacTomb',1240280:'Pulverize',1309964:'Squall1309964',1252825:'HarshWinds',1265400:'Frostfang1265400',0:'melee',1:'melee',1309919:'Mauler1309919'}
def show(n,dur,hits):
    # hits: (t,tank,amount,spell)
    o=[]
    for s in(1239871,1296519,1241464,1240280,1309964,1252825,1265400,0):
        h=[x for x in hits if (x[3] or 0) in ((0,1) if s==0 else (s,)) and not x[1]]
        ev=sorted({round(x[0]*2) for x in h})
        o.append(f"{SP[s]} {sum(x[2] for x in h)/dur/1e3:.0f}k/s h{len(h)*60/dur:.0f} m{len(h)/max(1,len(ev)):.1f}")
    print(f"  {n} {dur:.0f}s all {sum(x[2] for x in hits if not x[1])/dur/1e3:.0f}k/s tank {sum(x[2] for x in hits if x[1])/dur/1e3:.0f}k/s | "+' | '.join(o))
if __name__=='__main__':
    for db,run in [a.split(':') for a in sys.argv[1:]]:
        d=sqlite3.connect(f"file:{db}?mode=ro",uri=True); run=int(run)
        for pi,pn in((2,'snow field'),(3,'ridge')):
            print('=====',db,pn); last=None
            for inst,route,st in d.execute("select instance_id,route,started_ms from keystone_run where run_id=? order by route,instance_id",(run,)).fetchall():
                r=refs[logrun(route)]
                if route!=last:
                    L=log(route,refs); a,z=L['b'][pi],L['b'][pi+1]
                    print(route); show('LOG',z-a,[(h[0],h[1],h[2],h[4]) for u in r['U'].values() for h in u['hit'] if a<=h[0]<z]); last=route
                x=ours(d,run,inst,route,st)
                if not x or x['b'][pi] is None: continue
                a=x['b'][pi]; z=x['b'][pi+1] or x['now']
                tank=d.execute("select m.guid from keystone_member m join keystone_run k on k.id=m.keystone_run where k.run_id=? and k.instance_id=? and role='tank'",(run,inst)).fetchone()[0]
                show(str(inst),z-a,[((t-st)/1000,g==tank,(am or 0)+(ab or 0),sp) for t,g,am,ab,sp in d.execute("select t,guid,damage,absorbed,spell from damage_taken where run_id=? and instance_id=? and t between ? and ? and source is not null",(run,inst,st+a*1000,st+z*1000))])
