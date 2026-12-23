"""cal3.py: the tank's lowest health and Purgatory in each decided gather of two sets, beside its projected part; per member the projected and recorded first deaths."""
import pickle,math,re,collections as C,json
for name,R in(('qr','/home/accoleon/wowmidnight-runtime/evidence/i1903qr/work/p/'),('qf','/tmp/qx/qfp/')):
    J=pickle.load(open('/tmp/qx/joins'+('' if name=='qr' else 'qf')+'.pkl','rb')); low=C.Counter(); pur=0; seen=set(); ex=0;n=0; one=0
    for k in 'aa ab ac ad ba bb bc bd'.split():
        P=pickle.load(open(R+k+'.pkl','rb')); T=[g for g,x in P['mem'].items() if x=='Blood'][0]
        tk=[(e[0],e[4]) for e in P['ev'] if e[1]==T and e[2]=='damage' and e[3]=='taken']
        if not one: print(json.dumps(tk[50][1])[:500]); one=1
        pg=[e[0] for e in P['ev'] if '116888' in json.dumps(e[4]) and e[2] in('metrics','heal','cooldown','aura','timeline')]
        tt=sorted({round(t/5) for t in pg}); print(name,k,'Purgatory rows at',[x*5 for x in tt][:20])
        for o in J:
            if o['key']!=k or o['chance'] is None or o['boss'] or (k,round(o['t']/6)) in seen: continue
            seen.add((k,round(o['t']/6)))
            m=re.search(r':t:[^:]*:[^:]*:(\d+)%',o['mem']); p=int(m[1])/100 if m else 0; ex+=-math.log1p(-p); n+=1
            h=[100*(d.get('hp_after',d.get('health_after',d.get('hp',1e9))))/d['max_hp'] for t,d in tk if o['t']<=t<o['t1'] and d.get('max_hp')]
            if h: low['<10' if min(h)<10 else '<20' if min(h)<20 else '<35' if min(h)<35 else '<50' if min(h)<50 else '>50']+=1
    print(name,'gathers',n,'tank expected %.1f'%ex,'lowest health %',dict(low))
