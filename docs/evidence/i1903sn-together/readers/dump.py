import sys; sys.path.insert(0,sys.argv[0].rsplit('/',1)[0]); from lib import *
# dump.py DB kid from to [namepart|-] features(comma) 
db=op(sys.argv[1]); R,K=keys(db); kid,a,b=int(sys.argv[2]),float(sys.argv[3]),float(sys.argv[4]); who=sys.argv[5]; fs=set(sys.argv[6].split(',')); neg=set(sys.argv[7].split(',')) if len(sys.argv)>7 else set()
k=[x for x in K if x[0]==kid][0]; _,inst,st,route,lvl,M=k
q=",".join(map(str,M))
for t,g,s,f,ty,p,x,y in db.execute(f"select t,guid,subsystem,feature,type,payload,x,y from event_row where run_id=? and guid in ({q}) and t between ? and ? order by t,id",(R,st+a*1000,st+b*1000)):
    if who!='-' and who not in M[g][0]: continue
    if ('*' in fs or f in fs or f+'.'+ty in fs) and f not in neg and f+'.'+ty not in neg:
        j={k:v for k,v in json.loads(p).items() if k not in('group','instance_id')}
        print(f"{(t-st)/1000:7.2f} {M[g][1][:4]}{M[g][2]:4} ({x or 0:.0f},{y or 0:.0f}) {f}.{ty} "+json.dumps(j)[:420])
