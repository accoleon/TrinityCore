"""Stays of a party member off the party's floor in a recording: off the mesh, or on a closed small navmesh part.
usage: offfloor.py DB RUN LABEL"""
import sqlite3,sys,json
from collections import Counter,defaultdict
import isl
db,run,label=sys.argv[1],int(sys.argv[2]),sys.argv[3]
r=isl.build();size=r['size'];BIG=300
d=sqlite3.connect('file:%s?mode=ro'%db,uri=True)
names=dict(d.execute('select guid,name from bot'))
cls=dict(d.execute('select guid,class from bot'))
cache={};stays=[];parts=Counter()
def place(x,y,z):
    k=(round(x,1),round(y,1),round(z,1))
    if k not in cache:
        c=isl.near(r,k,2.5,4.0)
        big=[e for e in c if size.get(e[4],0)>=BIG]
        if big and (big[0][0]<=c[0][0]+1.0): cache[k]=('floor',big[0][4])
        elif c: cache[k]=('small',c[0][4])
        else: cache[k]=('off',0)
    return cache[k]
q=d.execute("select t,guid,x,y,z,subsystem,feature,type,case when (subsystem='Travel' or subsystem='Movement') then payload else '' end from event where run_id=? and map=2825 and x is not null and guid in (select guid from bot) order by guid,t,id",(run,))
st=None;lt=None;g=None;mv='?'
def close(t):
    global st
    if st:
        st['end']=t; stays.append(st)
    st=None
for t,guid,x,y,z,s,f,ty,p in q:
    if guid!=g:
        if g is not None: close(lt)
        g=guid;mv='?'
    if s=='Movement' and f=='owner' and ty=='claim': mv=json.loads(p).get('caller','?')
    elif s=='Travel' and f=='steer' and ty=='leg':
        j=json.loads(p); mv='steer:'+j.get('caller','?')+(':'+j['leg_cause'] if j.get('leg_cause','').startswith('floor') else '')
    k,l=place(x,y,z)
    parts[(k,l if k=='floor' else 0)]+=1
    if k=='floor': close(t)
    elif st is None: st=dict(guid=guid,start=t,x=x,y=y,z=z,k=k,l=l,mv=mv,kinds=Counter())
    if st: st['kinds'][k]+=1;st['ex']=(x,y,z)
    lt=t
close(lt)
print(label,'events by part',parts.most_common(8))
for lim in (2,5,15,30,60):
    S=[s for s in stays if s['end']-s['start']>=lim*1000]
    print(label,'stays >=%ds'%lim,len(S),'members',len({s['guid'] for s in S}),'seconds',round(sum(s['end']-s['start'] for s in S)/1000))
L=[s for s in stays if s['end']-s['start']>=5000]
def table(key):
    c=defaultdict(lambda:[0,0])
    for s in L: k=key(s);c[k][0]+=1;c[k][1]+=(s['end']-s['start'])/1000
    return sorted(((k,v[0],round(v[1])) for k,v in c.items()),key=lambda a:-a[2])[:15]
print(label,'by last mover',table(lambda s:s['mv']))
print(label,'by place',table(lambda s:(round(s['ex'][0]/10)*10,round(s['ex'][1]/10)*10,round(s['ex'][2]/5)*5)))
for s in sorted(L,key=lambda s:s['start']-s['end'])[:30]:
    print(label,names[s['guid']],'cls',cls[s['guid']],'start',s['start'],'s',round((s['end']-s['start'])/1000,1),'(%.0f,%.0f,%.0f)'%(s['x'],s['y'],s['z']),'->(%.0f,%.0f,%.0f)'%s['ex'],s['mv'],dict(s['kinds']),'part',s['l'],size.get(s['l']))
