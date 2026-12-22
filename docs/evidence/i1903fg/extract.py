import glob,gzip,json,re,sqlite3,os
from multiprocessing import Pool
C="/home/accoleon/wowmidnight-runtime/cache/warcraftlogs"
KEEP={"applybuff","applybuffstack","removebuffstack","removebuff","refreshbuff","cast","resourcechange"}
def one(f):
    out=[];act=[]
    try: d=json.loads(gzip.open(f,"rt").read())
    except Exception: return out,act
    m=re.search(r'code: ?"(\w+)"',d.get("query",""))
    if not m: return out,act
    code=m.group(1)
    def walk(o):
        if isinstance(o,dict):
            if "timestamp" in o and o.get("type") in KEEP:
                cr=o.get("classResources"); 
                out.append((code,o.get("fight"),o["timestamp"],o["type"],o.get("sourceID"),o.get("targetID"),o.get("abilityGameID"),o.get("stack"),
                    json.dumps(cr) if cr and o.get("resourceActor",1)==1 else (json.dumps([o.get("resourceChange"),o.get("resourceChangeType"),o.get("waste")]) if o["type"]=="resourcechange" else None)))
                return
            if o.get("subType") and "id" in o and "name" in o and o.get("type")=="Player": act.append((code,o["id"],o["name"],o["subType"]))
            if o.get("type")=="combatantinfo" and "specID" in o: act.append((code,o.get("sourceID"),"#spec",str(o["specID"])))
            for v in o.values(): walk(v)
        elif isinstance(o,list):
            for v in o: walk(v)
    walk(d.get("data"))
    return out,act
if __name__=="__main__":
    db=sqlite3.connect("/tmp/fg/ev.sqlite"); db.executescript("pragma synchronous=off;drop table if exists ev;drop table if exists actor;create table ev(code,fight,t,type,src,tgt,abil,stack,x);create table actor(code,id,name,cls);")
    with Pool(10) as p:
        for o,a in p.imap_unordered(one,glob.glob(C+"/*.json.gz"),32):
            db.executemany("insert into ev values(?,?,?,?,?,?,?,?,?)",o); db.executemany("insert into actor values(?,?,?,?)",a)
    db.executescript("""create table e as select code,fight,t,type,src,tgt,abil,stack,max(x) x from ev group by code,fight,t,type,src,tgt,abil,stack;drop table ev;create index i1 on e(abil,type);create index i2 on e(code,fight,src,t);
    create table a as select distinct * from actor;drop table actor;"""); db.commit()
    print(db.execute("select type,count(*),count(distinct abil),count(distinct code||fight) from e group by 1").fetchall())
    print(db.execute("select cls,count(distinct code||id) from a group by 1").fetchall())
