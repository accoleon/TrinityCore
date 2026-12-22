"""log.py FILE...: the logged Guardians' casts by state: health, enemies fought (damaged by the druid in the last 3 s), Rage, Ironfur stacks."""
import sqlite3,json,sys,bisect,collections as C,statistics as st
N={192081:'Ironfur',77758:'Thrash',8921:'Moonfire',33917:'Mangle',22842:'FrenzReg',6807:'Maul',204066:'LunarBeam',102558:'Incarnation',1269658:'WildGuardian',22812:'Barkskin',61336:'SurvInst',16979:'WildCharge',1261867:'HotW',1261868:'FeralFrenzy',274837:'FF274837',213764:'Swipe',2908:'Soothe',106839:'SkullBash'}
A=C.defaultdict(lambda:C.defaultdict(list)); rate=C.defaultdict(list)
for fn in sys.argv[1:]:
    r=sqlite3.connect(fn)
    D=[(t,tg,json.loads(js).get('targetInstance')) for t,tg,js in r.execute("select t,tgt,js from ev where side='source:DamageDone' and type='damage' order by t")]
    T=[d[0] for d in D]
    # combat time: gaps over 6 s between damage left out
    fight=sum(min(b-a,6000) if b-a<=6000 else 0 for a,b in zip(T,T[1:]))/60000
    def en(t):
        i=bisect.bisect_left(T,t-3000);j=bisect.bisect_right(T,t+500);return len({d[1:] for d in D[i:j]})
    B=C.defaultdict(list)
    for t,ty,ab,js in r.execute("select t,type,ab,js from ev where side='target:Buffs' order by rowid"): B[ab].append((t,ty,json.loads(js).get('stack')))
    def state(ab):
        out=[(0,0)]
        for t,ty,s in B[ab]:
            out.append((t,{'applybuff':1,'removebuff':0}.get(ty,s if s is not None else out[-1][1])))
        return out
    S={a:state(a) for a in(192081,102558,1308176,1308647,22842,213708,93622,204066,1310414)}
    K={a:[x[0] for x in S[a]] for a in S}
    at=lambda a,t:S[a][bisect.bisect_left(K[a],t)-1][1] if t>0 else 0
    n=C.Counter()
    for t,ab,js in r.execute("select t,ab,js from ev where side='source:Casts' and type='cast' order by t"):
        if ab not in N: continue
        j=json.loads(js); e=en(t); n[ab]+=1
        hp=100*j.get('hitPoints',0)/max(1,j.get('maxHitPoints',1)); rg=(j.get('classResources') or [{}])[0]
        rage=rg.get('amount',0)/10 if rg.get('type')==1 else None
        A[ab]['row'].append((hp,e,rage,at(192081,t),at(102558,t),at(1308176,t),at(1308647,t),at(204066,t)))
    for ab in N: rate[ab].append(n[ab]/fight)
    # Ironfur stacks by time over fights with 5+ enemies
    acc=C.Counter();acc2=C.Counter()
    for t in range(T[0],T[-1],500):
        e=en(t)
        if e>=5: acc[min(at(192081,t),8)]+=1
        elif e: acc2[min(at(192081,t),8)]+=1
    p=lambda c:'mean %.2f up %.0f%% '%(sum(k*v for k,v in c.items())/sum(c.values()),100-100*c[0]/sum(c.values()))+' '.join('%d:%.0f%%'%(k,100*c[k]/sum(c.values())) for k in sorted(c))
    print(fn,'combat %.1f min'%fight,'Ironfur 5+:',p(acc),'| 1-4:',p(acc2))
print('casts a minute of combat',*[f.split('.')[0] for f in sys.argv[1:]])
for ab in N: print('  %-13s'%N[ab],' '.join('%6.2f'%x for x in rate[ab]),' mean %.2f'%st.mean(rate[ab]))
def sh(ab,label,fs):
    R=A[ab]['row']; print(label,len(R),' '.join('%s %.0f%%'%(k,100*sum(map(f,R))/len(R)) for k,f in fs) if R else '')
hpf=[('hp>=95',lambda x:x[0]>=95),('80-95',lambda x:80<=x[0]<95),('60-80',lambda x:60<=x[0]<80),('40-60',lambda x:40<=x[0]<60),('<40',lambda x:x[0]<40)]
enf=[('n=1',lambda x:x[1]<=1),('2-4',lambda x:2<=x[1]<=4),('5-9',lambda x:5<=x[1]<=9),('10+',lambda x:x[1]>=10)]
rf=[('rage<20',lambda x:(x[2] or 0)<20),('20-40',lambda x:20<=(x[2] or 0)<40),('40-60',lambda x:40<=(x[2] or 0)<60),('60-80',lambda x:60<=(x[2] or 0)<80),('80+',lambda x:(x[2] or 0)>=80)]
bf=[('Inc',lambda x:x[4]>0),('DreamConduit',lambda x:x[5]>0),('Spirit',lambda x:x[6]>0),('Beam',lambda x:x[7]>0),('IF0',lambda x:x[3]==0),('IF1-2',lambda x:1<=x[3]<=2),('IF3+',lambda x:x[3]>=3)]
for ab in(192081,22842,6807,77758,33917,8921,102558,1269658,204066,22812,16979):
    for f in(hpf,enf,rf,bf): sh(ab,'%-12s'%N[ab],f)
