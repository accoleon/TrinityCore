"""harm.py: damage taken a second of its life by entry (net of absorbs), on the tank and on the others, over a member's maximum health; ours +24 and the logs' +24, with the spells of the Mystic"""
import pickle,json,sqlite3,collections as C,lib,glob
S=lib.load('S.pkl'); E=(245139,245143,245145,245146,245190,241814,241872,248666)
L=pickle.load(open('S.pkl','rb'))
c=sqlite3.connect('file:/home/accoleon/wowmidnight-runtime/evidence/i1903rg/work/rg.sqlite?mode=ro&immutable=1',uri=True)
mh={}
for tag in('rga','rgb'):
    sec=C.Counter(); tk=C.Counter(); ot=C.Counter(); sp=C.Counter()
    for k in S:
        if k[:3]!=tag: continue
        s=S[k]; mem=L[k]['members']
        for i,al in s.alive.items():
            if s.inboss[i]: continue
            for g in al: sec[s.ent[g]]+=1
        t0,t1=L[k]['start'],L[k]['start']+L[k]['end']*1000
        for g,(q,nm) in mem.items():
            for p, in c.execute("select payload from event where run_id=2 and guid=? and feature='damage' and type='taken' and t between ? and ?",(g,t0,t1)):
                d=json.loads(p); e=d.get('source_entry')
                if e not in E: continue
                a=(d.get('damage') or 0)+(d.get('absorbed') or 0)
                if not a: a=d.get('amount') or 0
                (tk if q=='Blood' else ot)[e]+=a
                sp[e,d.get('spell') or 0,'tank' if q=='Blood' else 'others']+=a
    print(tag,{e:'tank %dk others %dk a s, %d s'%(tk[e]/sec[e]/1e3,ot[e]/sec[e]/1e3,sec[e]) for e in E if sec[e]})
    print('   spells',{k:round(v/sec[k[0]]/1e3) for k,v in sp.items() if k[0] in(245139,245143)})
print(c.execute("select payload from event where run_id=2 and feature='damage' and type='taken' and payload like '%245139%' limit 2").fetchall())
D='/home/accoleon/wowmidnight-runtime/evidence/i1903rp/'
for f in sorted(glob.glob(D+'log-*.pkl')):
    X=pickle.load(open(f,'rb')); act=X['actors']; sp=X['spec']; ent=lambda i:act.get(i,{}).get('gameID',0)
    if X['lv']<24: continue
    life={}
    for e in X['ev']['DamageDone']:
        if e.get('type')=='damage' and ent(e.get('targetID')) in E:
            v=life.setdefault((e['targetID'],e.get('targetInstance',0)),[e['timestamp'],e['timestamp']]); v[1]=e['timestamp']
    sec=C.Counter(); tk=C.Counter(); ot=C.Counter()
    for (i,_),v in life.items(): sec[ent(i)]+=(v[1]-v[0])/1000
    for e in X['ev']['DamageTaken']:
        if e.get('type')=='damage' and e.get('targetID') in sp and ent(e.get('sourceID')) in E:
            (tk if sp[e['targetID']]=='Blood' else ot)[ent(e['sourceID'])]+=e.get('amount',0)+e.get('absorbed',0)
    print(X['lv'],X['code'][:6],{e:'%dk/%dk'%(tk[e]/sec[e]/1e3,ot[e]/sec[e]/1e3) for e in E if sec[e]>20})
