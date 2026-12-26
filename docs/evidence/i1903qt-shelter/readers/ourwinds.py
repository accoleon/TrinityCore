"""ourwinds.py [-v] DB[:RUN[:ROUTE]]..: the same for our keys: each member's shelter and the second it is in it, seconds outside, healer to tank per second, members dead between the wind's start and 4 s after it"""
import sys,sqlite3,json,collections as C,os
sys.path.insert(0,os.path.dirname(__file__))
from windlib import *
v='-v' in sys.argv; A=[a for a in sys.argv[1:] if a!='-v']
for f in A:
    f,_,R=f.partition(':'); c=sqlite3.connect(f'file:{f}?mode=ro',uri=True); R=int(R) if R else c.execute('select max(run_id) from keystone_run').fetchone()[0]
    tot=C.Counter(); hist=C.Counter(); print('==',f,R)
    for k,i,s0,rt in c.execute('select id,instance_id,started_ms,route from keystone_run where run_id=? order by instance_id',(R,)).fetchall():
        M={g:(r,sp) for g,r,sp in c.execute('select guid,role,spec from keystone_member where keystone_run=?',(k,))}
        T=next(g for g in M if M[g][0]=='tank'); H=next(g for g in M if M[g][0]=='healer'); W={}
        for t,p in c.execute("select t,payload from event_row where run_id=? and instance_id=? and feature='shelter' and type='hold' order by t",(R,i)):
            p=json.loads(p); W.setdefault(p['cycle'],t-(11200-p['ms_until_calm']))
        ways=C.defaultdict(list)
        for t,g,p in c.execute("select t,guid,payload from event_row where run_id=? and instance_id=? and feature='shelter' and type='target' order by t",(R,i)):
            p=json.loads(p); ways[(p['cycle'] if 'cycle' in p else 0,g)].append((t,p.get('via'),p.get('index'),p.get('eta_ms'),p['ms_until_wind']))
        for q,w in sorted(W.items()):
            P={g:{} for g in M}; dead={}
            for g in M:
                for t,x,y,hp in c.execute('select t,x/100.0,y/100.0,hp from member_sample where run_id=? and guid=? and t between ? and ? order by t',(R,g,w-25000,w+16000)):
                    if hp: P[g][round((t-w)/1e3)]=(x,y)
                    elif P[g] and -10000<t-w<15500 and g not in dead: dead[g]=round((t-w)/1e3,1)
            if not P[T] or not P[H] or T in dead and dead[T]<0 or H in dead and dead[H]<0: continue
            if not (at(P,T,0) and at(P,H,0)): continue
            # the wind that ends with the creature that makes it is not a wind of the ridge
            idx=[x[2] for g in(T,H) for x in ways[(q,g)] if x[2] is not None]
            if 12 in idx: tot['at the Winter Squall, not counted']+=1; continue
            tot['winds']+=1
            D,far,bef,wh=cycle(P,T,H,'')
            same=wh[T][0] is not None and wh[H][0] is not None and PATCH[wh[T][0]][4]==PATCH[wh[H][0]][4]
            both=wh[T][0] is not None and wh[H][0] is not None
            tot['both in one']+=both; tot['same']+=same; tot['far s']+=far; tot['winds far']+=far>0; tot['deaths']+=len(dead); tot['deaths in far winds']+=len(dead)*(far>0); tot['winds with a death']+=bool(dead)
            hist[far]+=1; first=q==1; tot['first winds']+=first; tot['first winds far']+=first and far>0; tot['later winds far']+=(not first) and far>0
            if v or far or dead or (both and not same):
                print(f'  i{i} {rt} cycle {q} at {(w-s0)/1e3:.0f}',' '.join(f'{M[g][0][:4]}{M[g][1]}:{wh[g][0]}@{wh[g][1]}/out{wh[g][2]}' for g in sorted(M,key=lambda g:(g!=T,g!=H))),'| far s',far,'before',bef,'| dead',{M[g][1]:x for g,x in dead.items()},'| yd',' '.join('-' if d is None else str(round(d)) for s,d in D))
                if far or both and not same:
                    for g in(T,H): print('       ',M[g][0],[(round((t-w)/1e3,1),*x) for t,*x in ways[(q-1,g)] + ways[(q,g)] if t>w-45000])
    print('  ',dict(tot),'far seconds per wind',sorted(hist.items()))
