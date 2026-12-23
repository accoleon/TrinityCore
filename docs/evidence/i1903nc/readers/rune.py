"""rune.py PICKLES: strikes of 1286970 by any member on a creature no member had fought (its first `pull.engaged` row is at most 0.05 s before the strike and nothing of the party struck it in the 3 s before)."""
import pickle,os,sys,collections as C
for f in sorted(os.listdir(sys.argv[1])):
    P=pickle.load(open(sys.argv[1]+'/'+f,'rb')); hit={}; rows=[]; n=0
    for i,(t,g,a,b,q,x,z) in enumerate(P['ev']):
        if a!='damage' or b!='done' or g not in P['mem']: continue
        k=q.get('target_guid')
        if q.get('spell')==1286970:
            n+=1
            same=[e[4].get('spell') for e in P['ev'][max(0,i-25):i+25] if e[2]=='damage' and e[3]=='done' and e[4].get('target_guid')==k and abs(e[0]-t)<.06 and e[4].get('spell') not in(1286970,1310209,1310088,1287663)]
            if k not in hit and not same: rows.append((round(t,1),P['mem'][g],q.get('target')))
        hit[k]=t
    print(P['s'],P['lv'],'rune strikes',n,'first strike of the party on its target, alone',len(rows),rows)
