"""The damage missing in the first 15 s of the second gather, split by route and member. A damage dealer's 15 s are seconds at the pack x casts a second there x creatures struck a cast x
damage a hit; the missing amount goes to the four by the logarithm of their ratios. Damage a hit is 'cooldown' for a member whose large cooldown of the log's 15 s was pressed over 4 s
later than in the log or not at all, else 'hit'. At the pack: alive and within 15 yd (melee) or 40 yd of it. python3 split.py <archive> <run>"""
from base import *
MELEE={71,261,263,255}
KEY={71:('Avatar','Colossus Smash'),62:('Arcane Surge',),261:('Shadow Blades',),266:('Summon Demonic Tyrant',),263:('Ascendance','Doom Winds'),255:('Takedown',),258:('Voidform',)}
LS={'Warrior-Arms':71,'Mage-Arcane':62,'Rogue-Subtlety':261,'Warlock-Demonology':266,'Shaman-Enhancement':263,'Hunter-Survival':255,'Priest-Shadow':258}
c=open_db(sys.argv[1]); run=int(sys.argv[2]); L={}
for r in ROUTES:
    d,a=logbest(r)
    for p,(sp,ro) in refs[r]['pl'].items():
        if ro!='dps': continue
        ev=[e for u in refs[r]['U'].values() for e in u['ev'] if e[4]==p and a<=e[0]<a+15 and e[1]>0]
        nm=lambda x: casts[r]['ab'].get(x[2],str(x[2]))
        cs={(round(x[0],1),nm(x)) for x in casts[r]['casts'] if x[1]==p and x[3]=='cast' and x[2]!=1 and a<=x[0]<a+15}
        k={q:min((x[0]-a for x in casts[r]['casts'] if x[1]==p and nm(x)==q and x[3]=='cast' and a-15<=x[0]<a+15),default=None) for q in KEY[LS[sp]]}
        L[r,LS[sp]]=(sum(e[1] for e in ev)/1e6,len(ev),len(cs),k)
tot=C.defaultdict(lambda:C.defaultdict(list)); per={}
for n,i,s,rt,M in keys(c,run):
    r=rt[4:]
    if r not in ROUTES: continue
    G=gathered(c,run,M)
    if len(G)<2: continue
    t=G[1]; S=samples(c,run,M,t-1000,t+16000); tank=[g for g in M if M[g][2]=='tank'][0]; row=C.Counter()
    for g,(nn,sp,ro) in M.items():
        if ro=='healer' or ro=='tank': continue
        dm,h=c.execute("select coalesce(sum(amount),0)/1e6,count(*) from damage_done where run_id=? and guid=? and amount>0 and t between ? and ?",(run,g,t,t+15000)).fetchone()
        cs=[(x,json.loads(p)) for x,p in c.execute("select t,payload from event_row where run_id=? and guid=? and type='cast_verified' and t between ? and ? order by t",(run,g,t-15000,t+15000))]
        nc=max(.5,sum(x>=t for x,_ in cs)); near=0
        for k in range(15):
            A,T=at(S[g],t+k*1000),at(S[tank],t+k*1000); near+=bool(A and A[4] and T and math.hypot(A[1]-T[1],A[2]-T[2])<=(15 if sp in MELEE else 40))
        ld,lh,lc,lk=L[r,sp]; near=max(near,.5)
        late=False
        for q,z in lk.items():
            if z is None: continue
            o=min(((x-t)/1000 for x,j in cs if spell(j['spell'])==q),default=99); late|=o>max(z,0)+4
        f={'away':near/15,'casts':min(1.5,(nc/near)/(lc/15)),'targets':max(.02,(h/nc))/(lh/lc),}
        f['hit']=max(dm,.05)/ld/(f['away']*f['casts']*f['targets']); miss=ld-max(dm,.05); den=math.log(ld/max(dm,.05)) or 1e-9
        for k,v in f.items():
            z=miss*-math.log(v)/den if abs(den)>.03 else 0
            row['cooldown' if k=='hit' and late else k]+=z
        row['all']+=miss; row['late_n']+=late
    per[r,n]=row
print('missing of the damage dealers, M: at the pack too short | large cooldown late or absent | fewer casts | fewer creatures a cast | damage a hit; members with a late cooldown')
for r in ROUTES:
    v=[x for (q,_),x in per.items() if q==r]
    ld=sum(L[k][0] for k in L if k[0]==r)
    for (q,n),x in per.items():
        if q==r: print('  ',r,n,' '.join('%s %6.1f'%(k,x[k]) for k in('all','away','cooldown','casts','targets','hit')),'late',x['late_n'])
    print(r,'log %.0fM, mean of %d:'%(ld,len(v)),' '.join('%s %5.1f'%(k,sum(x[k] for x in v)/len(v)) for k in('all','away','cooldown','casts','targets','hit')))
v=list(per.values()); print('all keys',' '.join('%s %5.1f'%(k,sum(x[k] for x in v)/len(v)) for k in('all','away','cooldown','casts','targets','hit')))
