"""The wait of area damage for creatures that run at the tank: refusals of area casts over a creature that is already fighting (`pull.open_refused`, in_combat), by member
and key, with how far the creature stood from the tank and how long until the tank first damaged it; the leaps refused for a creature of no pull. waits.py DB..."""
import sys,collections as C,statistics as st;from sides import *
for d in sys.argv[1:]:
    for r in ('blood','log-23320902'):
        n=0;Y=[];H=[];K=C.Counter();W=C.Counter();keysn=0;ref=0
        for S in keys(d,r):
            keysn+=1;first={};g2u={v[2]:u for u,v in S['unit'].items()}
            for x in S['dealt']:
                if x[1]==S['tank']: first.setdefault(x[2],x[0])
            for t,g,f,ty,p in S['ev']:
                if (f,ty)==('pull','open_refused') and p.get('in_combat') and p.get('role')!='tank':
                    n+=1;ref+=p['refused'];Y.append(p['tank_yd']);K[S['members'][g][1],p['kind']]+=1
                    h=first.get(g2u.get(p['target_guid']));H.append(h-t if h else 99)
                if ty=='move_ability' and p.get('result')=='wakes_unpulled': W[S['members'][g][2],p['name']]+=1
        if keysn: print(d,r,'keys',keysn,'| rows a key %.1f, casts refused a key %.1f'%(n/keysn,ref/keysn),'| yards to the tank median',round(st.median(Y),1) if Y else '-','| tank strikes it after s, median',round(st.median(H),2) if H else '-','struck before already',sum(h<0 for h in H),'|',K.most_common(8),'| leaps refused',dict(W))
