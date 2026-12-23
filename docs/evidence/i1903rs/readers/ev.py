import sqlite3,json,pickle
P='/home/accoleon/wowmidnight-runtime/evidence/i1903rg/work/%s.sqlite'
S=None
def con(tag='rg'): return sqlite3.connect(f'file:{P%tag}?immutable=1',uri=True)
def side(k):
    global S
    if S is None: S=pickle.load(open('rg.pkl','rb'))
    return S[k]
def rows(k,where='1',a=-60,b=9999):
    s=side(k); c=con(k[:2]); run=2 if k[:2]=='rg' else 1
    g=','.join(map(str,s['members'])); 
    for t,gu,su,f,ty,by,x,y,z,p in c.execute(f"select t,guid,subsystem,feature,type,by,x,y,z,payload from event where run_id={run} and guid in ({g}) and t between ? and ? and ({where}) order by t,id",(s['start']+a*1000,s['start']+b*1000)):
        yield (t-s['start'])/1000,s['members'][gu][0],f'{su}.{f}.{ty}',by,x,y,z,json.loads(p)
