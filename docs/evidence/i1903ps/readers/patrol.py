"""patrol.py: the waits of the pull and the gate's walk for a patrol (`Group.pull.patrol_pass`, 1 s and more; `idle` = no creature engaged meanwhile is not asked), and the walks that went on because no wait avoided the patrol: did that creature join within 60 s, deaths in those 60 s."""
import sqlite3,json,sys
c=sqlite3.connect(f'file:{sys.argv[1]}?mode=ro',uri=True); R=c.execute('select max(run_id) from run').fetchone()[0]; st={}; lv={}
for t,p in c.execute("select t,payload from event where run_id=? and feature='run' and type='keystone' order by t",(R,)):
    p=json.loads(p)
    if p.get('result')=='running': st.setdefault(p['group'],t)
eng={g:[] for g in st}; nm=dict(c.execute('select guid,name from bot')); grp={}
for t,gu,p in c.execute("select t,guid,payload from event where run_id=? and feature='pull' and type='engaged' order by t",(R,)):
    p=json.loads(p); eng.get(p['group'],[]).append((t,p.get('spawn_id'))); grp[(nm[gu] or '')[6:]]=p['group']
dead=[(t,grp.get(nm[g][6:])) for t,g in c.execute("select t,guid from event where run_id=? and feature='death' and type='died'",(R,))]
S={}; W=[]; N=[]
for t,p in c.execute("select t,payload from event where run_id=? and type='patrol_pass' order by t",(R,)):
    p=json.loads(p); g=p['group']; w=p.get('walk')
    if g not in st or w=='run_back': continue
    out=lambda a,q:(sum(1 for x,s in eng[g] if s==q.get('spawn_id') and 0<=x-a<=60000)>0, sum(1 for x,h in dead if h==g and 0<=x-a<=60000))
    if p['result']=='holds': S[g,w]=(t,p)
    elif (g,w) in S:
        a,q=S.pop((g,w)); W.append((g[-1],round((a-st[g])/1000),w,q.get('wait_s'),round((t-a)/1000,1),p['result'],q.get('entry'),*out(t,q)))
    elif p['result'].startswith('no_wait'): N.append((g[-1],round((t-st[g])/1000),w,p.get('entry'),*out(t,p)))
print('waits: group, at s, walk, asked s, waited s, end, entry, joined in 60 s, deaths in 60 s')
for x in W:
    if x[4]>=1: print(*x)
print('all waits',round(sum(x[4] for x in W)),'s; over 12 s',sum(1 for x in W if x[4]>12),'of',round(sum(x[4] for x in W if x[4]>12)),'s')
print('no wait avoids:',len(N),'joined',sum(x[4] for x in N),'deaths where joined',sum(x[5] for x in N if x[4]),'deaths where not',sum(x[5] for x in N if not x[4]))
