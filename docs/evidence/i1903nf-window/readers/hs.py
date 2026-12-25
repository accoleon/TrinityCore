_s=open("/tmp/nf/tl.py").read(); exec(_s[:_s.rindex('if __name__')])
import statistics as st
# damage per second in 10 s steps from the last stand, pack-size and Stagger-free; Restoration's damaging casts beside heal casts
for sid,sets in ((268,(("nd","nd.sqlite","ac ah am"),("burst","nf.sqlite","ac ag ak"),("window","win.sqlite","ac ag ak"))),(264,(("nd","nd.sqlite","ab ag al"),("burst","nf.sqlite","ab af aj"),("window","win.sqlite","ab af aj")))):
    for n,db,ks in sets:
        O=m.Ours("/tmp/nf/"+db)
        for k in ks.split():
            P=O.parties(20,{k})[0]; g=[x for x,mm in P.members.items() if mm["spec_id"]==sid][0]; s=P.chains()[m.our_gather_chains(P,8)[0]]["stand"]
            b=[0]*9; hit=set(); al=[0]*9
            for t,a,tg in O.q("select t,amount,target from damage_done where guid=? and run_id=? and t between ? and ? and target in (select id from unit where entry>0)",g,P.run,s-30000,s+60000): b[int((t-s+30000)//10000)%9]+=a/1e4
            gs=",".join(map(str,P.members))
            for t,a in O.q(f"select t,amount from damage_done where guid in ({gs}) and run_id=? and t between ? and ? and target in (select id from unit where entry>0)",P.run,s-30000,s+59999): al[int((t-s+30000)//10000)]+=a/1e4
            print(sid,n,k,"stand",round((s-P.start)/1000,1),"own k/s per 10 s from -30:",[round(x) for x in b],"party",[round(x) for x in al])
