import sqlite3,json,re,collections,bisect,statistics
L=json.loads
GUIDE='/home/accoleon/wowmidnight/stacks/active/i1903hz/tree/docs/evidence/i1903ea/guides/den-of-nalorakk.guide'
route={}
for l in open(GUIDE):
    m=re.match(r'route keystone (\d+) spawn ([\d,]+)',l)
    if m:
        for s in m[2].split(','): route[int(s)]=int(m[1])
SETS=[('run3','../run3.sqlite',2,'ta tb td te tf'.split()),('w1','../gt.sqlite',5,['x'+c for c in 'abcdefgh']),('w2','../gt.sqlite',8,['y'+c for c in 'abcdefgh'])]
import os
if os.environ.get('SETS'): SETS=json.loads(os.environ['SETS'])
ROLES=('Viad','Kuko','Tufl','Tret','Saed')
class Party:
    def __init__(s,set_,db,run,suf):
        s.set=set_; s.suf=suf; s.run=run
        s.c=sqlite3.connect(f"file:{db}?mode=ro",uri=True)
        # NAMES: guid -> name of a run whose bots were deleted (the bot table names a reused guid by its last holder)
        named=[(int(g),n) for g,n in json.load(open(os.environ['NAMES'])).items()] if os.environ.get('NAMES') else s.c.execute("select guid,name from bot")
        s.names={g:n for g,n in named if n.endswith(suf) and n[:4] in ROLES}
        s.m=list(s.names); s.q=",".join(map(str,s.m)); s.tank=[g for g,n in s.names.items() if n[:4]=='Viad'][0]
        now=s.c.execute("select max(t) from event where run_id=?",(run,)).fetchone()[0]
        r=s.c.execute(f"select t from event where run_id=? and guid in({s.q}) and feature='stage' and type='afterboss'",(run,)).fetchone()
        if r: s.o=r[0]
        else: s.o=s.c.execute(f"select min(t) from event where run_id=? and guid in({s.q}) and feature='pull' and type='kill' and json_extract(payload,'$.entry')=241812",(run,)).fetchone()[0]
        s.sp=None
        if s.o:
            s.sp=s.c.execute(f"select min(t) from event where run_id=? and guid in({s.q}) and t>=? and feature='damage' and type in('done','white') and json_extract(payload,'$.target')='Sentinel of Winter'",(run,s.o)).fetchone()[0]
        s.e=s.sp or now
    def ev(s,w,a=None,b=None):
        return [(t,g,x,y,ty,L(p)) for t,g,x,y,ty,p in s.c.execute(f"select t,guid,x,y,type,payload from event where run_id=? and guid in({s.q}) and t between ? and ? and {w} order by t,id",(s.run,a if a is not None else s.o,b if b is not None else s.e))]
def parties():
    for st,db,run,sufs in SETS:
        for suf in sufs: yield Party(st,db,run,suf)
