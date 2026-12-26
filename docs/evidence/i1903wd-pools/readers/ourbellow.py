"""ourbellow.py ARCHIVE...: the measures of logbellow.py over our keys"""
import sys,os,json,math,collections,statistics as S,sqlite3,re
R=[]; DE=[]
ROLE={250:'tank',65:'healer',104:'tank',264:'healer'}
for path in sys.argv[1:]:
    c=sqlite3.connect(f'file:{path}?mode=ro',uri=True); lab=os.path.basename(os.path.dirname(path))
    mem={g:(k,n,s,'tank' if s in(250,104,66,73,268,581) else 'healer' if s in(65,264,105,270,256,257,1468) else 'dps') for k,g,n,s in c.execute('select keystone_run,guid,name,spec from keystone_member')}
    ks=collections.defaultdict(list)
    for t,g,p in c.execute("select t,guid,payload from event_row where feature='knockback' and type='started' and payload like '%\"spell\":1235125,%' order by t"):
        if g in mem: ks[mem[g][0]].append((t,g,json.loads(p)))
    for k,v in ks.items():
        gs=[g for g in mem if mem[g][0]==k]; heal=[g for g in gs if mem[g][3]=='healer'][0]
        T={g:{} for g in gs}
        wins=[]
        for t,g,p in v:
            if not wins or t-wins[-1][0]>5000: wins.append((t,{}))
            wins[-1][1][g]=p
        for t,hit in wins:
            pos={g:{(x[0]-t)/1000:(x[1]/100,x[2]/100,x[3],x[4]) for x in c.execute('select t,x,y,hp,max_hp from member_sample where guid=? and t between ? and ?',(g,t-3000,t+14000))} for g in gs}
            def at(g,s):
                a=max((q for q in pos[g] if q<=s),default=None); b=min((q for q in pos[g] if q>s),default=None)
                if a is None or b is None: return None
                u=(s-a)/(b-a); return tuple(pos[g][a][i]+u*(pos[g][b][i]-pos[g][a][i]) for i in(0,1))
            bo=next(iter(hit.values())); bo=(bo['origin_x'],bo['origin_y'])
            for g in gs:
                a,b=at(g,0),at(g,1.1)
                if not a or not b: continue
                row=dict(lab=lab,name=mem[g][1],t=t,spec=mem[g][2],role=mem[g][3],hit=g in hit,thrown=math.dist(a,b),flight=hit.get(g,{}).get('flight_s'),dest=g in hit and math.dist((hit[g]['from_x'],hit[g]['from_y']),(hit[g]['to_x'],hit[g]['to_y'])) or None,boss=math.dist(a,bo),away=math.dist(b,bo)-math.dist(a,bo))
                if g!=heal:
                    ds=[(s/4,math.dist(x,y)) for s in range(-4,49) if (x:=at(g,s/4)) and (y:=at(heal,s/4))]
                    row['pre_h']=ds[0][1] if ds else None; row['max_h']=max((d for s,d in ds if 0<=s<=6),default=None)
                    out=[s for s,d in ds if 0<=s<=6 and d>40]; row['back']=0 if not out else next((s for s,d in ds if s>out[0] and d<=40),99)
                row['c5']=[(round((ct-t)/1000,1),json.loads(cp).get('name') or json.loads(cp).get('spell')) for ct,cp in c.execute("select t,payload from event_row where guid=? and feature='rotation' and type='cast' and t between ? and ?",(g,t-4000,t+5000))]
                R.append(row)
q=lambda v:(len(v),*[round(x,1) for x in(S.median(v),*S.quantiles(v,n=10)[::8],max(v))]) if len(v)>2 else v
print('bellows',len({(r['lab'],r['name'][-2:],r['t']) for r in R}))
print('knock distance planned',q([r['dest'] for r in R if r['dest']]),'flight',collections.Counter(round(r['flight'],1) for r in R if r['flight']))
print('thrown',q([r['thrown'] for r in R]),'not thrown',sum(not r['hit'] for r in R),len(R))
for role in('tank','healer','dps'): print(role,'boss distance before',q([r['boss'] for r in R if r['role']==role]),'thrown',q([r['thrown'] for r in R if r['role']==role]))
for s in {r['spec'] for r in R}: print(s,'boss before',q([r['boss'] for r in R if r['spec']==s]),'healer before',q([r['pre_h'] for r in R if r['spec']==s and r.get('pre_h')]),'largest',q([r['max_h'] for r in R if r['spec']==s and r.get('max_h')]))
H=[r for r in R if r['role']!='healer']
print('to healer before',q([r['pre_h'] for r in H]),'largest',q([r['max_h'] for r in H]),'over 40:',sum(r['max_h']>40 for r in H))
print('back',sorted(r['back'] for r in H if r['back']))
ev=collections.defaultdict(list)
for r in H: ev[r['lab'],r['name'][-2:],r['t']].append(r['back'])
print('per bellow median',S.median([max(v) for v in ev.values()]),sorted(max(v) for v in ev.values())[-20:])
print([ (r['lab'],r['name'],r['back'],round(r['pre_h']),round(r['max_h']),round(r['boss'])) for r in H if r['back']>3])
for role in('tank','healer','dps'):
    c0,c1=collections.Counter(),collections.Counter()
    for r in R:
        if r['role']==role: c0.update({n for s,n in r['c5'] if s<0.2}); c1.update({n for s,n in r['c5'] if s>=0.2})
    print(role,sum(r['role']==role for r in R),'before',c0.most_common(16),'\n  after',c1.most_common(18))
