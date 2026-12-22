"""hazwhy.py DIR DB:RUN SUFFIX..: Nanea's first fight: every avoid row of the melee members by what/source/spell, and the hazard legs with their second after the last Earthquake cast begin"""
import sys
D=sys.argv.pop(1); sys.path.insert(0,D+'/r'); from heart import *
for s in sys.argv[2:]:
    P=party(s); P['end']+=300e3 if not P['na'] else 0; R=rows(P,['damage','avoid','steer'])
    z=[t for t,m,f,ty,d,x,y in R if f=='damage' and d.get('target_entry')==244889]; a,b=z[0],z[-1]
    q=[(t-P['T'])/1e3 for t,p in c.execute("select t,payload from event where run_id=? and feature='timeline' and type='enemy_cast_begin' and t between ? and ? and payload like '%\"spell\":1296722,%'",(r,P['T'],P['T']+b*1000)) if json.loads(p)['instance_id']==P['inst']]
    N=C.Counter(); L=C.Counter()
    for t,m,f,ty,d,x,y in R:
        if not a<=t<=b or m[:4]=='Kuko': continue
        if f=='avoid': N[(d.get('what'),d.get('source'),d.get('spell') or d.get('spell_id'))]+=1
        if f=='steer' and ty=='leg' and d['caller']=='hazard':
            e=[t-u for u in q if t>=u]; L[int(e[-1]) if e else -1]+=1
    print(s,round(b-a),'s | rows',N.most_common(14)); print('   hazard legs by second after the cast begin',sorted(L.items()))
