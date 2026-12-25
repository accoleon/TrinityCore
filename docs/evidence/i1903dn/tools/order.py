# Per party copy: every Effigy's landing, end, and age at the first death of the party (and of each death), and the maximum health there.
import sqlite3,sys,statistics as st
def load(db,until=130):
    q=sqlite3.connect(f"file:{db}?mode=ro",uri=True); Q=lambda s,*a:q.execute(s,a).fetchall(); out=[]
    for kr,inst,s0,route in Q("select id,instance_id,started_ms,route from keystone_run order by route,id"):
        M=[g for g, in Q("select guid from keystone_member where keystone_run=?",kr)]
        full={g:(Q("select max(max_hp) from member_sample where guid=? and t between ? and ?",g,s0,s0+until*1000)[0][0] or 1) for g in M}
        D=[]
        for g in M:
            prev=None
            for t,hp,mx in Q("select t,hp,max_hp from member_sample where guid=? and t between ? and ? order by t",g,s0,s0+until*1000):
                if prev and prev[0]>0 and hp==0: D.append(((t-s0)/1000,g,round(prev[1]/full[g],2)))
                prev=(hp,mx)
        E=[]
        for x, in Q("select id from unit where entry=245567"):
            a,b=Q("select min(t),max(t) from creature_sample where instance_id=? and unit=? and t between ? and ?",inst,x,s0,s0+until*1000)[0]
            if a: E.append(((a-s0)/1000,(b-s0)/1000))
        out.append((inst,route[-8:],sorted(D),sorted(E)))
    return out
if __name__=="__main__":
    tot=[0,0,0,0]
    for db in sys.argv[1:]:
        print("==",db)
        for inst,route,D,E in load(db):
            f=D[0][0] if D else None
            old=[round(f-a) for a,b in E if f and a<=f<=b+1]
            before=max([b-a for a,b in E if not f or b<f] or [0])
            print(f"i{inst} {route} deaths {len(D)} first {f} living Effigies' age then {old} longest dead before it {before:.0f} | lives",[(round(a),round(b-a)) for a,b in E],"| max health at deaths",[d[2] for d in D])
            tot[0 if not D else 1 if any(o>=12 for o in old) or before>17 else 2 if old else 3]+=1
    print("copies: no death %d; first death with an Effigy 12 s old or one that lived over 17 s before %d; with a younger one alive %d; with none alive %d"%tuple(tot))
