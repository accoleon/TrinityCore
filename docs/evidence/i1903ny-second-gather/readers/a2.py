"""The first 15 s of the second gather, member by member, beside the own log's best 15 s: damage, creatures struck, casts, seconds between casts over 2 s, metres... python3 a2.py <archive> <run>"""
from base import *
BIG={'Avatar','Colossus Smash','Bladestorm','Arcane Surge','Touch of the Magi','Shadow Blades','Shadow Dance','Secret Technique','Summon Demonic Tyrant','Call Dreadstalkers','Grimoire: Imp Lord','Doom Winds','Ascendance','Feral Spirit','Sundering','Voidform','Power Infusion','Takedown','Boomstick','Primordial Storm','Dark Ascension','Halo','Vampiric Embrace','Demolish','Ravager','Goremaw\'s Bite'}
c=open_db(sys.argv[1]); run=int(sys.argv[2]); done=set()
for n,i,s,rt,M in keys(c,run):
    r=rt[4:]
    if r not in ROUTES: continue
    d,a=logbest(r); R=refs[r]
    if r not in done:
        done.add(r); print('==',r,'log from %d s, %.0fM'%(a,d/1e6))
        for p,(sp,ro) in R['pl'].items():
            if ro!='dps': continue
            ev=[(e[0],e[1],k) for k,u in R['U'].items() for e in u['ev'] if e[4]==p and a<=e[0]<a+15]
            cs=[x for x in casts[r]['casts'] if x[1]==p and x[3]=='cast' and x[2]!=1]
            nm=lambda x: casts[r]['ab'].get(x[2],str(x[2]))
            seen=set(); cc=[]
            for x in cs:
                if (round(x[0],1),nm(x)) in seen: continue
                seen.add((round(x[0],1),nm(x))); cc.append(x)
            print('   LOG %-20s %5.1fM hit/s %3d casts %2d | %s'%(sp,sum(e[1] for e in ev)/1e6,len(ev)/15,sum(a<=x[0]<a+15 for x in cc),' '.join('%+.0f %s'%(x[0]-a,nm(x)) for x in cc if nm(x) in BIG and a-70<=x[0]<a+30)))
    G=gathered(c,run,M)
    if len(G)<2: print(n,'none'); continue
    t=G[1]; S=samples(c,run,M,t-1000,t+16000); tank=[g for g in M if M[g][2]=='tank'][0]
    tot=c.execute("select sum(amount) from damage_done where run_id=? and guid in (%s) and t between ? and ?"%','.join(map(str,M)),(run,t,t+15000)).fetchone()[0]
    print(' ',n,'at %.0f s, %.0fM = %.2f'%((t-s)/1000,tot/1e6,tot/d))
    for g,(nn,sp,ro) in M.items():
        if ro!='dps' : continue
        dm=c.execute("select sum(amount),count(*),count(distinct target) from damage_done where run_id=? and guid=? and t between ? and ?",(run,g,t,t+15000)).fetchone()
        cs=[(x,json.loads(p)) for x,p in c.execute("select t,payload from event_row where run_id=? and guid=? and type='cast_verified' and t between ? and ? order by t",(run,g,t-70000,t+30000))]
        ds=[]
        for k in range(0,16,3):
            A,T=at(S[g],t+k*1000),at(S[tank],t+k*1000); ds.append('x' if not A or not A[4] else '%.0f'%math.hypot(A[1]-T[1],A[2]-T[2]) if T else '?')
        nmo=lambda j:j.get('name') or j.get('spell_name') or spell(j.get('spell'))
        print('     %s %-20s %5.1fM hit/s %3d casts %2d yd %s | %s'%(n,SPEC.get(sp,sp),(dm[0] or 0)/1e6,dm[1]/15,sum(t<=x<t+15000 for x,_ in cs),','.join(ds),' '.join('%+.0f %s'%((x-t)/1000,nmo(j)) for x,j in cs if nmo(j) in BIG)))
