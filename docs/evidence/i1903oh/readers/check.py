# The tank of each key of route log-24460440 from the stand to its death or second 125: casts a minute, gaps, stretches over 2 s without a
# cast, filler Tiger Palms with a Keg Smash charge, deaths. args: sqlite
import sys; from d import *; from sum import casts
import statistics as st
KS,BOK,TP,BOF=121253,205523,100780,115181
GCDS={KS,BOK,TP,BOF,1241059,322109,132578,322101,325153,116847,123986,115078,119381,322729}
REACH=8.0   # yards, centre to centre: melee range with the combat reaches of a player and of the smaller creatures
def allcasts(k,T,a,b):
    x=casts(k,T,a,b)
    for s in (KS,BOK,TP):       # a strike whose verification was dropped shows in its damage alone
        for (t,) in c.execute("select distinct t from damage_done where run_id=? and guid=? and spell=? and t between ? and ?",(k['run'],T,s,k['s']+int(a*1000),k['s']+int(b*1000)+900)).fetchall():
            h=(t-k['s'])/1000
            if not any(q==s and -0.3<h-p<1.3 for p,q in x): x.append((h-(0.5 if s==KS else 0),s))
    return sorted(p for p in x if a<=p[0]<=b)
def near(k,T,a,b):
    """share of the seconds of a stretch with a living creature that fights in reach"""
    pos=c.execute("select t,x,y from member_sample where run_id=? and guid=? and t between ? and ? order by t",(k['run'],T,k['s']+int(a*1000),k['s']+int(b*1000))).fetchall()
    n=0
    for t,x,y in pos:
        q=c.execute("select min((x-?)*(x-?)+(y-?)*(y-?)) from creature_sample where run_id=? and instance_id=? and t between ? and ? and hp>0 and target is not null and target!=0",(x,x,y,y,k['run'],k['inst'],t-600,t+600)).fetchone()[0]
        n+=q is not None and (q**.5)/100<=REACH
    return n,len(pos)
def main():
    rows=[]
    for k in keys():
        T=[g for g in k['M'] if k['M'][g][2]=='tank'][0]
        D=sorted((e[0],k['M'][e[1]][0]) for e in ev(k,['died'],0,125) if e[1] in k['M'])
        if not D: D=sorted((e[0],k['M'][e[1]][0]) for e in ev(k,['death'],0,125) if e[1] in k['M'])
        died=min([t for t,n in D if n==k['M'][T][0]] or [999]); end=min(died,125)
        stand=[e[0] for e in ev(k,['chain'],5,140,T) if e[5].get('result')=='stand']
        if not stand: print(k['name'],'no stand; deaths',D); continue
        stand=stand[0]; dur=(end-stand)/60
        x=allcasts(k,T,stand,end); n=C.Counter(s for _,s in x)
        ks=[a for a,s in x if s==KS]; gaps=[(round(q-p,1),round(p,1)) for p,q in zip(ks,ks[1:]+[end]) if q-p>9]
        g=sorted([stand]+[a for a,s in x if s in GCDS]+[end]); sil=[]
        for p,q in zip(g,g[1:]):
            if q-p<=2.0: continue
            i,m=near(k,T,p+0.9,q)
            stun=[s for (s,) in c.execute("select distinct spell from member_aura where run_id=? and guid=? and what=0 and t between ? and ?",(k['run'],T,k['s']+int(p*1000)-1500,k['s']+int(q*1000)))]
            r=C.Counter(e[5]['answer'] for e in ev(k,['tank_relief'],p-1,q,T)); no=C.Counter(e[5]['gate'] for e in ev(k,['cast'],p,q,T) if e[5].get('what')=='not_cast')
            chan=[s for a,s in x if a==p]
            sil.append('%.1f+%.1f reach %d/%d after %s %s%s'%(p,q-p,i,m,chan,dict(r) or '',dict(no) or ''))
        fil=[(round(e[0],1),e[5]['keg_charges']) for e in ev(k,['cast'],stand,end,T) if e[5].get('what')=='filler']
        rows.append((n[KS]/dur,n[BOF]/dur,n[BOK]/dur,n[TP]/dur,max([q-p for p,q in zip(ks,ks[1:])] or [99]),len(sil),end-stand,sum(1 for f in fil if f[1]>0)))
        print(k['name'],'stand %.1f end %.1f | a minute: Keg Smash %.1f Breath of Fire %.1f Blackout Kick %.1f Tiger Palm %.1f | Keg Smash gaps over 9 s (length, from) %s'%(stand,end,n[KS]/dur,n[BOF]/dur,n[BOK]/dur,n[TP]/dur,gaps))
        for s in sil: print('   silent',s)
        print('   fillers (second, Keg Smash charges)',fil,'| deaths before 125 s',D)
    T=sum(r[6] for r in rows)/60
    print('pooled over %.0f s: Keg Smash %.1f Breath of Fire %.1f Blackout Kick %.1f Tiger Palm %.1f a minute; silent stretches %d; fillers with a charge %d'%(T*60,*[sum(r[i]*r[6]/60 for r in rows)/T for i in range(4)],sum(r[5] for r in rows),sum(r[7] for r in rows)))
if __name__=='__main__': main()
