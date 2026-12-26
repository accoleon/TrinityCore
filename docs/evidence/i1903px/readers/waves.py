"""health before each Spoiled Supplies wave (first hits of a wave), logs and ours; and before each bellow"""
from split import *
import sqlite3,collections
from logb import series,at
def q(v,p): v=sorted(v); return v[min(len(v)-1,int(len(v)*p))] if v else None
def cluster(ts,gap):
    w=[]
    for t in sorted(ts):
        if not w or t-w[-1]>gap: w.append(t)
    return w
def show(n,H):
    al=[h for _,_,h in H]; print(f"{n:28s} n {len(al):4d} p10 {q(al,.1):3.0f} p25 {q(al,.25):3.0f} med {q(al,.5):3.0f} | by wave of three",' '.join(f"{k}:{q([h for a,b,h in H if a==k],.1):.0f}" for k in(1,2,3) if any(a==k for a,_,_ in H)))
if __name__=='__main__':
    for run in ('23320902','24460440','23351536','24953478','22537757','27648502'):
        lay,r,d,s,L=log(run); lo,hi=s.boss[3207]; P=r.players(); hp=series(r,lo,hi)
        T=[r.fs(e['timestamp']) for e in r.events('DamageTaken','Friendlies',lo,hi,check=False) if e['abilityGameID']==1234734 and e['targetID'] in P]
        H=[]; first=None
        for w in cluster(T,.9):
            if first is None or w-first>12: first=w
            k=1+round((w-first)/2.2)
            for g in P: H.append((k,g,at(hp[g],w-.15)[1]))
        show('LOG '+run,H)
    for S in sys.argv[1:]:
        c=sqlite3.connect(S if '/' in S else f'/tmp/px/{S}/ev.sqlite'); tot=[]
        for kid,run,inst,route,t0 in c.execute('select id,run_id,instance_id,route,started_ms from keystone_run').fetchall():
            H=[]
            for o,z in c.execute('select opened_ms,ended_ms from encounter where instance_id=? and run_id=? and encounter_id=3207',(inst,run)).fetchall():
                T=[t for t, in c.execute('select t from damage_taken where run_id=? and instance_id=? and spell=1234734 and t between ? and ?',(run,inst,o,z))]
                mem=[g for g, in c.execute('select guid from keystone_member where keystone_run=?',(kid,))]; first=None
                for w in cluster(T,900):
                    if first is None or w-first>12000: first=w
                    k=1+round((w-first)/2200)
                    for g in mem:
                        x=c.execute('select hp*100.0/max_hp from member_sample where guid=? and run_id=? and t<? order by t desc limit 1',(g,run,w-100)).fetchone()
                        if x and x[0]>0: H.append((k,g,x[0]))
            if H: show(f'{S[-12:]} {kid} {route}',H); tot+=H
        show(S[-12:]+' all',tot)
