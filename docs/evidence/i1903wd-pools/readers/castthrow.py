"""castthrow.py ARCHIVE...: casts under way as Hearty Bellow lands: how many are finished within the flight (1 s) and how many broken, the logs beside ours"""
import pickle,glob,collections,sys,sqlite3
C=collections.Counter(); ex=[]
for f in glob.glob('logs/*.pkl'):
    d=pickle.load(open(f,'rb')); pl=d['players']
    H=[e['t'] for e in d['EnemyCasts'] if e['type']=='cast' and e['abilityGameID']==1235125]
    by=collections.defaultdict(list)
    for e in d['Casts']:
        if e.get('sourceID') in pl and e['abilityGameID']!=1: by[e['sourceID']].append((e['t'],e['type'],e['abilityGameID']))
    for p,v in by.items():
        v.sort()
        for t in H:
            b=[x for x in v if t-2.5<x[0]<t-.05 and x[1]=='begincast']
            if not b: continue
            b=b[-1]; done=[x for x in v if x[1]=='cast' and x[2]==b[2] and b[0]<x[0]]
            if done and done[0][0]<=t: continue
            e=done[0][0]-t if done else 99
            nxt=[x for x in v if x[1]=='begincast' and x[2]==b[2] and b[0]<x[0]]
            ok=e<1.0 and not(nxt and nxt[0][0]<done[0][0])
            C['finished in flight' if ok else 'broken']+=1; ex.append((d['ab'].get(b[2]),round(b[0]-t,2),round(e,2),ok))
print('logs',C,ex[:40])
for a in sys.argv[1:]:
    c=sqlite3.connect(a); N=collections.Counter()
    for t,g in c.execute("select t,guid from event_row where feature='knockback' and type='started' and payload like '%\"spell\":1235125,%'").fetchall():
        s=c.execute('select t,spell from member_sample where guid=? and t between ? and ? order by t',(g,t-700,t+1500)).fetchall()
        pre=[x for x in s if x[0]<=t]; post=[x for x in s if x[0]>t+50]
        if pre and pre[-1][1]: N['casting before',('same after %d'%(round((post[0][0]-t)/100)*100) if post and post[0][1]==pre[-1][1] else 'gone')]+=1
    print(a,N)
