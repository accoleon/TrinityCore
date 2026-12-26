"""unseen.py ARCHIVE [SERVER_LOG]: the Raging Squall casts of a Server.log whose circles were never announced to their party, and the snapshot of another party that was open at that time."""
import sqlite3,sys,json,re,collections
c=sqlite3.connect(f'file:{sys.argv[1]}?mode=ro',uri=True); r,=c.execute('select max(run_id) from keystone_run').fetchone()
S=[(t,json.loads(p)) for t,p in c.execute("select t,payload from event_row where run_id=? and feature='avoid' and type='hazard' and payload like '%spot_snapshot%'",(r,))]
S=[(t,p['instance']) for t,p in S if p['trigger_spell_id']==1235623]
C=[(int(m[1]),int(m[2])) for m in re.finditer(r'\[(\d+)\] Sentinel of Winter \S+ instance (\d+): event Raging Squall spell 1235623 result 0',open(sys.argv[2],errors='replace').read())]
# the log's clock against the archive's: the offset most pairs agree on
off=collections.Counter(round((t-m)/100) for t,i in S for m,j in C if i==j).most_common(1)[0][0]*100
miss=[(m,j) for m,j in C if not any(i==j and abs(t-m-off)<3000 for t,i in S)]
print('casts',len(C),'announced',len(C)-len(miss),'never announced',len(miss))
z=dict(c.execute('select instance_id,started_ms from keystone_run where run_id=?',(r,)))
for m,j in miss:
    h=c.execute('select count(*) from damage_taken where run_id=? and instance_id=? and spell=1235635 and t between ? and ?',(r,j,m+off,m+off+4500)).fetchone()[0]
    print(' instance',j,'second',round((m+off-z[j])/1000,1),'members struck',h,'| open snapshots of other parties',[(i,round((t-m-off)/1000,1)) for t,i in S if i!=j and -4000<t-m-off<3000])
