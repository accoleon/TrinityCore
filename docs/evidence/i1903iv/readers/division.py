"""division.py: the seconds each block takes beyond the reference, divided; the parts of a row sum to its excess.
A fight second is `left out` when only creatures the route leaves out live. The other fight seconds, with their damage D by creatures alive b and the reference's damage a
second r(b) (its boss fights left out): rate = seconds - sum D(b)/r(b) (less damage at the same number alive); health = D / r - its seconds (r: its mean rate in the block);
fewer = sum D(b)/r(b) - D / r, the share of one or two alive apart (`tail`). At +20 the health part is negative: the creatures have less."""
import budget as B, collections as C, json, statistics as st
from offroute import GR
PARTS=['left out','health','fewer, 3+ alive','tail, 1-2 alive','rate at equal number','walk','offering walk+stand','stand','healer','regroup','prepull','patrol','recovery, wipe']
def offsec(P,c):
    sp=dict(c.execute("select json_extract(payload,'$.guid'),json_extract(payload,'$.spawn_id') from event where run_id=? and feature='pull' and type='engaged' and json_extract(payload,'$.instance_id')=?",(B.RUN,P['inst'])))
    on=set(); off=set()
    for a,b,u,e in P['L']:
        if e in B.SUM or (P['hp'][u]<1e6 and e!=B.HB): continue
        (on if e in(B.HB,B.SW,B.NA) or sp.get(u) in B.ROUTE else off).update(range(int(a),int(b)+1))
    P['sp']=sp; return off-on
def main():
    R=B.ref(); PS=B.load(); c=B.sqlite3.connect(f'file:{B.DB}?mode=ro',uri=True); W=[0,1,2,4,5,6,8]
    s_=C.Counter(); d_=C.Counter()
    for i in W:
        x=B.block(R,i); s_.update(x['bin']); d_.update(x['bd'])
    # a creature's last seconds carry little damage in one second: one and two alive are read together
    r=[(d_[0]+d_[1])/(s_[0]+s_[1])]*2+[d_[b]/s_[b] for b in range(2,6)]; r=[max(r[:k+1]) for k in range(6)]
    print('reference damage a second outside its bosses, M, by creatures alive:',[(f'{a}-{z}',round(v/1e6,2),s_[b]) for b,((a,z),v) in enumerate(zip(B.BIN,r))])
    tot=C.defaultdict(lambda:C.defaultdict(list))
    for P in PS:
        O=offsec(P,c); 
        for i in W:
            if P['raw'][i] is None and i!=8 or not len(B.rng(P,i)): continue
            rg=B.rng(P,i); X=B.block(P,i); Y=B.block(R,i); q=C.Counter(); f=[s for s in rg if P['cls'][s]=='fight']; o=[s for s in f if s in O]; n=[s for s in f if s not in O]
            D=C.Counter()
            for s in n: D[B.binof(max(1,P['al'][s]))]+=P['d'][s]
            ideal=sum(D[b]/r[b] for b in D); mean=Y['hp']/max(1,Y['fight']); h=sum(D.values())/mean
            t12=sum(D[b]*(1/r[b]-1/mean) for b in(0,1)); 
            q['left out']=len(o); q['health']=h-Y['fight']; q['tail, 1-2 alive']=t12; q['fewer, 3+ alive']=ideal-h-t12; q['rate at equal number']=len(n)-ideal
            z=X['cls']; q['walk']=z['walk']-(Y['sec']-Y['fight']); q['offering walk+stand']=z['offering walk']+z['offering stand']
            for k in('stand','healer','regroup','prepull','patrol'): q[k]=z[k]
            q['recovery, wipe']=z['dead, top-up']+z['wipe']
            assert abs(sum(q.values())-(X['sec']-Y['sec']))<1,(P['s'],i,sum(q.values()),X['sec']-Y['sec'])
            tot[P['lv'],i]['excess'].append(X['sec']-Y['sec'])
            for k in PARTS: tot[P['lv'],i][k].append(q[k])
    for lv in(20,24):
        print(f'\n+{lv}: mean seconds a party beyond the reference (parties)'); print(f"{'':<24}"+' | '.join(f'{B.BL[i][:14]:>14}' for i in W if tot[lv,i]))
        for k in ['excess']+PARTS: print(f'{k:<24}'+' | '.join(f'{st.mean(tot[lv,i][k]):>11.0f}({len(tot[lv,i][k])})' for i in W if tot[lv,i]))
    print('\nmembers outside bosses: M/s at 3-7 alive, at 8+ alive; seconds of fight without damage by that member (three-second window), of fight seconds')
    for name,G in(('+20',[P for P in PS if P['lv']==20]),('+24',[P for P in PS if P['lv']==24]),('ref',[R])):
        o=C.defaultdict(lambda:[0,0,0,0,0]); 
        for P in G:
            for i in W:
                for s in B.rng(P,i):
                    if P['cls'][s]!='fight': continue
                    for m in P['dm']:
                        v=o[m]; a=P['al'][s]; v[4]+=1; v[3]+=not any(P['dm'][m].get(k) for k in(s-1,s,s+1))
                        if 3<=a<=7: v[0]+=P['dm'][m].get(s,0)
                        elif a>7: v[1]+=P['dm'][m].get(s,0)
        t37=sum(P['cls'][s]=='fight' and 3<=P['al'][s]<=7 for P in G for i in W for s in B.rng(P,i)); t8=sum(P['cls'][s]=='fight' and P['al'][s]>7 for P in G for i in W for s in B.rng(P,i))
        print(name,t37,t8,'s;',{m:(round(v[0]/t37/1e6,2),round(v[1]/max(1,t8)/1e6,2),f'{v[3]//len(G)} of {v[4]//len(G)}') for m,v in o.items()})
    print('\nlong cooldowns (60 s and more) begun outside bosses, by creatures alive: 0 | 1-2 | 3-4 | 5-7 | 8+')
    for lv in(20,24):
        o=C.defaultdict(C.Counter)
        for P in PS:
            if P['lv']!=lv: continue
            bs=set(B.rng(P,3))|set(B.rng(P,7))
            for t,m,sp,cd in P['f']['casts']:
                if cd>=60000 and 0<=t<P['n'] and int(t) not in bs: a=P['al'][int(t)]; o[m][0 if a==0 else 1 if a<3 else 2 if a<5 else 3 if a<8 else 4]+=1
        print(f'+{lv}',{m:[v[k] for k in range(5)] for m,v in o.items()})
    print('\nroute pull to route pull (1-20): next pull in contact before the last one is dead | after, median seconds after')
    for lv in(20,24):
        a=0; g=[]
        for P in PS:
            if P['lv']!=lv: continue
            iv=C.defaultdict(list)
            for x,y,u,e in P['L']:
                k=B.ROUTE.get(P['sp'].get(u)); 
                if k and k<=20 and P['hp'][u]>1e6: iv[k].append((x,y))
            I=sorted((min(x for x,y in v),max(y for x,y in v)) for v in iv.values()); z=I[0][1]
            for x,y in I[1:]:
                if x<=z: a+=1
                else: g.append(x-z)
                z=max(z,y)
        print(f'+{lv}',a,'|',len(g),round(st.median(g)))
    print('\npull.leftover rows by result and why')
    for lv in(20,24):
        n=C.Counter()
        for P in PS:
            if P['lv']==lv:
                for t,d in P['f']['left']: n[(d.get('result'),d.get('why') or d.get('reason') or '')]+=1
        print(f'+{lv}',n.most_common(16))
if __name__=='__main__': main()
