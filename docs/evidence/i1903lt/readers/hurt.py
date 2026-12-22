"""hurt.py EVENTS START SECONDS [NAME]: per group of three (NAME prefix: only those paladins' casts), casts a minute per paladin split by the lowest member's health at the cast (from the hits the members take)."""
import sqlite3,json,sys,collections as C,bisect
c=sqlite3.connect(f'file:{sys.argv[1]}?mode=ro',uri=True); n=dict(c.execute('select guid,name from bot')); a=int(sys.argv[2]); b=a+int(sys.argv[3])*1000
hp=C.defaultdict(dict); prev={}; B=C.defaultdict(C.Counter); T=C.Counter(); nm={20473:'Holy Shock',275773:'Judgment',1241413:'Hammer of Wrath',19750:'Flash of Light',82326:'Holy Light',415091:'Shield of the Righteous',85673:'Word of Glory'}; dead=C.Counter()
for t,g,f,p in c.execute("select t,guid,feature,payload from event where t between ? and ? and (feature='rotation' and type like 'cast_%verified' or feature='damage' and type='taken') order by t",(a,b)):
    x=n.get(g,'')
    if not x.startswith('Braevw'): continue
    e=json.loads(p); G=x[-1]
    if f=='damage':
        if e.get('max_hp'): hp[G][x]=100*e['hp']/e['max_hp']
        dead[G]+=bool(e.get('killed'))
    elif e['spell'] in nm and (len(sys.argv)<5 or x.startswith(sys.argv[4])):
        if x in prev:
            t0,s,k=prev[x]
            if t-t0<4000: T[k]+=(t-t0)/1000; B[k][nm[s]]+=1
        lo=min(hp[G].values()) if hp[G] else 100
        prev[x]=(t,e['spell'],'>=97' if lo>=97 else '90-97' if lo>=90 else '75-90' if lo>=75 else '50-75' if lo>=50 else '<50')
for k in('>=97','90-97','75-90','50-75','<50'):
    if T[k]: print(k,'paladin seconds',round(T[k]),{s:round(v*60/T[k],1) for s,v in B[k].most_common()})
print('deaths',dict(dead))
