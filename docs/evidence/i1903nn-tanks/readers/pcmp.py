from split import *
import statistics as st
for lab,b in [x.split('=') for x in sys.argv[1:]]:
    O=pickle.load(open(b+'.pk','rb'))
    for run in("24460440","24953478"):
        R=refside(run); S=set(R['members'].values()); N=R['names']
        for l,o in ([('log',R)] if lab=='nf' else [])+[(lab+' '+o['label'],o) for o in O if set(o['members'].values())==S and stack0(o['hits']) is not None]:
            m=next(g for g,s in o['members'].items() if s=="Paladin-Holy"); a=stack0(o['hits']); C=Counter(nm(c[2],N) for c in o['casts'] if c[1]==m and a<=c[0]<a+60); T=Counter()
            for h in o['hits']:
                if h[1]==m and a<=h[0]<a+60: T[nm(h[2],N)]+=h[3]/6e4
            keys=('Holy Shock','Judgment','Hammer of Wrath','Shield of the Righteous','Word of Glory','Light of Dawn','Flash of Light','Holy Light','Consecration','Avenging Wrath','Sacred Weapon','Divine Toll','Crusader Strike')
            print(run,f"{l:7}",round(sum(T.values())),{k:C[k] for k in keys if C[k]},'|',{k:round(v) for k,v in T.most_common(5)})
