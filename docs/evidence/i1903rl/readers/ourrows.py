import sqlite3,json,pickle,re,sys,collections as C
DB='/home/accoleon/.claude-personal/jobs/25936b7b/tmp/%s.sqlite'
R={6:'DK',2:'HP',1:'ARM',7:'ELE',4:'SUB'}
out={}
for db in sys.argv[1:]:
    c=sqlite3.connect('file:%s?mode=ro&immutable=1'%(DB%db),uri=True)
    enc=[x for x in c.execute("select id,instance_id,opened_ms,ended_ms,result from encounter where run_id=2 and name='Nalorakk' order by instance_id,opened_ms")]
    for i,inst,a,b,res in enc:
        # members: guids with encounter rows
        g={x[0]:R[x[1]] for x in c.execute("select guid,class from encounter_player where encounter=?",(i,))}
        q="select t,guid,feature,type,x,y,payload from event where run_id=2 and guid in (%s) and t between ? and ? and type in('taken','cast_verified','order','cast','deadly','external_wait','died','revived','used','stand','aura') order by t,id"%','.join(map(str,g))
        out[f"{db}{inst}p{i}",res,(b-a)/1000]=[((t-a)/1000,g[w],f,ty,x,y,json.loads(p)) for t,w,f,ty,x,y,p in c.execute(q,(a-40000,b+500))]
        print(db,inst,i,(b-a)/1000,res,len(out[f"{db}{inst}p{i}",res,(b-a)/1000]),flush=True)
pickle.dump(out,open('ourrows.pkl','wb'))
