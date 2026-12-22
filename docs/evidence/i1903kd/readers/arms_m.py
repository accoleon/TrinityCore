import pickle,collections as C,json
O=pickle.load(open('casts2.pkl','rb')); NM={7384:'Overpower',12294:'MortalStrike',281000:'Execute',163201:'Execute',5308:'Execute',1269383:'HeroicStrike',1464:'Slam',845:'Cleave',167105:'ColSmash',446035:'Bladestorm',107574:'Avatar',100:'Charge',260708:'Sweeping',6552:'Pummel',23920:'Reflect',772:'Rend',1680:'WW',52174:'Leap',107570:'StormBolt'}
WIN={'26582959':{'Sentinel':(923,1140),'Nanea':(1301,1397),'Nalorakk':(1438,1646)},'nMqTCFLx9XH31vG6#14':{'Sentinel':(987,1240),'Nanea':(1436,1552),'Nalorakk':(1598,1829)}}
T=C.defaultdict(lambda:[C.Counter(),0.])
for ref,ws in WIN.items():
    for w,(a,b) in ws.items():
        n=C.Counter(); bl=-9
        for t,e in O[ref]:
            if not a<=t<=b: continue
            s=e['abilityGameID']
            if s==446035: bl=t
            if s==12294 and t-bl<4.6 and t>bl: n['MS in Bladestorm']+=1; continue
            if s in NM: n[NM[s]]+=1
        L=(b-a)/60; print(ref[:6],w,{k:round(v/L,1) for k,v in n.most_common(18)})
