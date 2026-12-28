import sqlite3,sys,bisect,collections,json
P=1+1
for s in 'fgh':
    d=sqlite3.connect(f'file:zb{s}.sqlite?mode=ro',uri=True)
    spec=dict(d.execute('select distinct guid,spec from keystone_member'))
    keys=d.execute('select instance_id,started_ms,coalesce(ended_ms,started_ms+2000000) from keystone_run').fetchall()
    done=collections.Counter()
    casts=collections.defaultdict(list)
    for g,t in d.execute("select guid,t from event_row where type in ('cast_verified','cast_unverified') order by t"): casts[g].append(t)
    white=collections.defaultdict(list)
    for g,t in d.execute("select guid,t from damage_white order by t"): white[g].append(t)
    stands=collections.defaultdict(list)
    for i,t in d.execute("select instance_id,t from event_row where type='stand' and subsystem<>'Combat' order by t"): stands[i].append(t)
    out=collections.defaultdict(lambda:[0,0.,0,0.,0,0.]);end={}
    for g,t,p,i in d.execute("select guid,t,payload,instance_id from event_row where type='threat_kept' and feature='target' order by t"):
        p=json.loads(p);c=casts[g];n=bisect.bisect_right(c,t);nx=c[n] if n<len(c) else t
        a=max(t,end.get(g,0));gap=min(max(0,nx-a),10000)/1000;end[g]=max(nx,end.get(g,0))
        o=out[spec[g]]
        k=0 if p['kind']=='target' else 2
        o[k]+=1;o[k+1]+=gap
        if gap>1.5:o[4]+=1;o[5]+=gap
    print('zb'+s,'spec: target rows, member-s to next cast a key | cast/area rows, s a key | gaps>1.5 n, s')
    n=len(keys);tot=[0,0]
    nm=collections.Counter(x[0] for x in d.execute('select spec from keystone_member'))
    for q,o in sorted(out.items()):
        m=nm[q];print(' ',q,m,o[0],round(o[1]/m,1),'|',o[2],round(o[3]/m,1),'|',o[4],round(o[5]/m,1));tot[0]+=o[1]/n;tot[1]+=o[3]/n
    print('  member seconds a key',[round(x,1) for x in tot], 'types stand',len(stands))
