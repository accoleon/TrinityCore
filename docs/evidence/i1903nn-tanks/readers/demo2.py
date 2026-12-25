from split import *
import statistics as st
O=pickle.load(open("/tmp/ng/nk.pk","rb")); run="24460440"; spec="Warlock-Demonology"; R=refside(run,hi=1255); N=R['names']; S=set(R['members'].values())
for lab,o in[('log',R)]+[(o['label'],o) for o in O if set(o['members'].values())==S]:
    m=next(x for x,s in o['members'].items() if s==spec); a=stack0(o['hits'])
    print('\n',lab,'stack',a,'(n median nc)')
    ks=('Dreadbite','Blighted Maw','Burning Cleave','Fel Firebolt','Mind Sear','Shadow Nova','Chaos Salvo')
    for t0 in range(-9,75,6):
        out=[]
        for k in ks:
            H=[h for h in o['hits'] if h[1]==m and nm(h[2],N)==k and a+t0<=h[0]<a+t0+6]; nc=[h[3] for h in H if not h[6]]
            sw=len({(round(h[0],1),h[7]) for h in H}) or 1
            out.append(f"{len(H)/sw:4.0f} {st.median(nc)/1e3:5.1f}" if nc else "        -")
        print(f"{t0:4}",'  '.join(out))
    print('     ','  '.join(k[:10] for k in ks))
