"""Per archive: the parties, every death and revival, and each healer death's window (25 s before to 2 s after, all members). Writes d_<set>.pkl."""
import sqlite3,json,collections,pickle,sys
CLS={10:'tank',7:'healer',1:'arms',4:'outlaw',11:'feral'}
SKIP={'Group.controller.order','Travel.steer.leg'}
def main(s):
    c=sqlite3.connect(f'file:{s}.sqlite?mode=ro',uri=True)
    bots={g:(n,k) for g,n,k in c.execute('select guid,name,class from bot')}
    key={}
    for r,g,t,p in c.execute("select run_id,guid,t,payload from event where subsystem='Group' and feature='run' and type='keystone' order by t"):
        p=json.loads(p)
        if p['result']=='running' and (r,g) not in key: key[(r,g)]=(t,p)
    enc=c.execute('select id,run_id,instance_id,name,opened_ms,ended_ms,result from encounter where map=2825').fetchall()
    out=[]
    for (r,g),(t0,p) in key.items():
        suf=bots[g][0][-2:]; mem={CLS[k]:y for y,(n,k) in bots.items() if n[-2:]==suf and k in CLS}
        ids=','.join(map(str,mem.values())); role={y:x for x,y in mem.items()}
        q=lambda w,a=(): c.execute(f"select t,guid,subsystem||'.'||feature||'.'||type,x,y,z,payload from event where run_id={r} and guid in ({ids}) and t>={t0} and map=2825 and {w} order by t,id",a).fetchall()
        D=[(t,role[y],k.split('.')[-1],json.loads(pl)) for t,y,k,_,_,_,pl in q("subsystem='Combat' and feature='death' and type in('died','revived')")]
        pers=[(t,role[y],k,json.loads(pl)) for t,y,k,_,_,_,pl in q("((subsystem='Combat' and feature in('rotation','cooldown') and type in('cast_verified','cast')) or (subsystem='Items' and feature='consumable'))") if role[y]=='healer']
        fight=[t for t, in c.execute(f"select t from event where run_id={r} and guid in ({ids}) and t>={t0} and map=2825 and subsystem='Combat' and feature='damage' and type in('taken','done') order by t")]
        P=dict(set=s,run=r,suf=suf,t0=t0,key=p,mem=mem,deaths=D,pers=pers,fight=fight,enc=[e for e in enc if e[1]==r and e[2]==p['instance_id']],win=[])
        for t,ro,ty,pl in D:
            if ro=='healer' and ty=='died':
                W=[(a,role[y],k,x,yy,z,json.loads(b)) for a,y,k,x,yy,z,b in q(f"t between {t-25000} and {t+2000}") if k not in SKIP]
                P['win'].append((t,pl,W))
        out.append(P); print(s,r,suf,p.get('level'),len(D),len(P['win']),flush=True)
    pickle.dump(out,open(f'd_{s}.pkl','wb'))
main(sys.argv[1])
