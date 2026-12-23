import sys, collections as C; sys.path.insert(0,'/tmp/rc/ev/i1903qz/readers'); import mj
for d,lab in (('/tmp/rc/pz','qz'),('/tmp/rc/pr','qr')):
    T=0;c=C.Counter()
    for P in mj.load(d):
        hl=[g for g,s in P['mem'].items() if s=='Holy'][0]
        for x in [x for x in P["enc"] if x[0]=="Nalorakk"]:
            T+=x[2]-x[1]
            for e in P['ev']:
                if x[1]<e[0]<=x[2] and e[1]==hl and e[2:4]==('controller','order') and e[4].get('state')=='landed' and e[4].get('spell') in(498,642,6940): c[e[4]['spell_name'],e[4].get('driver_spell')]+=1
    print(lab,'minutes',round(T/60,1),{f'{a[0]} for {a[1]}':f'{b} ({b/T*60:.2f}/min)' for a,b in sorted(c.items(),key=str)})
