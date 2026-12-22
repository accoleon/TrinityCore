"""Our Mythic archives: slashes logged, against player entries into a centre distance of an armed Echo."""
import re,sqlite3,math,collections,bisect,sys
D="ours/"
def run(log,db,rid):
    c=sqlite3.connect(D+db); names={n:g for g,n in c.execute("select guid,name from bot")}
    enc={r[1]:r for r in c.execute("select id,instance_id,opened_ms,ended_ms from encounter where run_id=?",(rid,))}
    eng={};drop=collections.defaultdict(dict);fur=collections.defaultdict(list);sl=collections.defaultdict(list);van={}
    for l in open(D+log,errors="replace"):
        m=re.search(r"\[(\d+)\] i(\d+) (.*)",l)
        if not m: continue
        ms,i,s=int(m[1]),int(m[2]),m[3]
        if "Nalorakk: engaged" in s: eng[i]=ms; drop[i]={};fur[i]=[];sl[i]=[]
        x=re.search(r"mark expires on (\w+) at \(([-\d.]+), ([-\d.]+)\).*Echo of Nalorakk (\S+)",s)
        if x: drop[i][x[4]]=[ms,float(x[2]),float(x[3]),None,x[1]]
        if "sends" in s and "Echoes" in s: fur[i].append([ms,ms+30000])
        if "channel ends" in s and fur[i]: fur[i][-1][1]=ms
        x=re.search(r"Echo of Nalorakk (\S+): Spectral Slash 1255577 on (\w+)",s)
        if x: sl[i].append((ms,x[1],x[2]))
        x=re.search(r"Echo of Nalorakk (\S+) vanishes",s)
        if x and x[1] in drop[i]: drop[i][x[1]][3]=ms
    for i,e in sorted(enc.items()):
        if i not in eng: continue
        off=e[2]-eng[i]
        g=[r[0] for r in c.execute("select guid from encounter_player where encounter=?",(e[0],))]
        out={}
        near=[]
        for R in(3.0,3.5,7.5):
            n=0;who=collections.Counter()
            for G in g:
                P=c.execute("select t,x,y from event where run_id=? and guid=? and x is not null and t between ? and ? order by t",(rid,G,e[2],e[3])).fetchall(); T=[p[0] for p in P]
                for k,(ms,ex,ey,v,b) in drop[i].items():
                    a=ms+off+2100; z=(v+off if v else e[3]); inside=False
                    t=a
                    while t<z:
                        if any(x<=t-off<=y for x,y in fur[i]): inside=False; t+=250; continue
                        j=bisect.bisect_right(T,t)
                        if 0<j<len(P) and T[j]-T[j-1]<1500:
                            f=(t-T[j-1])/max(1,T[j]-T[j-1]); d=math.hypot(P[j-1][1]+f*(P[j][1]-P[j-1][1])-ex,P[j-1][2]+f*(P[j][2]-P[j-1][2])-ey)
                            if d<=R and not inside:
                                n+=1
                                if R==3.0:
                                    nm=[x for x,y in names.items() if y==G][0]
                                    ev=c.execute("select t,feature,substr(payload,1,150) from event where run_id=? and guid=? and t between ? and ? and feature in('avoid','encounter','owner','posture','spacing') and payload not like '%reach_seen%' and payload not like '%arena_sample%' and payload not like '%geometry%' order by t desc limit 4",(rid,G,t-3500,t)).fetchall()
                                    print("  enc",e[0],nm,"at +%.1f"%((t-e[2])/1000),"echo age %.1f"%((t-off-ms)/1000),"OWN" if b==nm else "","d=%.1f"%d); [print("       %+.1f %s %s"%((q[0]-t)/1000,q[1],q[2])) for q in ev[::-1]]
                            inside=d<=R
                        t+=250
            out[R]=n
        tk=dict(c.execute("select spell,sum(amount+absorbed) from encounter_spell where encounter=? and kind like '%taken%' group by spell",(e[0],)).fetchall())
        hits=c.execute("select sum(hits) from encounter_spell where encounter=? and kind like '%taken%' and spell=1255577",(e[0],)).fetchone()[0]
        T=sum(tk.values()) or 1
        print(log,"enc",e[0],f"{(e[3]-e[2])/1000:.0f}s slashes {len(sl[i])} ticks {hits} share {100*tk.get(1255577,0)/T:.1f}% | entries within centre 3.0/3.5/7.5 yd:",out)
run("j1.log","j.sqlite",2);run("j2.log","j.sqlite",3)
