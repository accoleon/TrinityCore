"""The check of the wave from the first ridge blow to Sentinel of Winter's pull: seconds, damage a second, deaths with killer and the healing or defensives still ready, long Cryo Surges, members in a shelter out of their healer's reach of a fighting tank, and the refusals to leave."""
import base,sec,mark,cure2,math,sys,json,statistics as st
d=sys.argv[1];rows=[];tot=[]
for S in base.keys(d,force='-f' in sys.argv):
    o=S['from'];M=S['members'];T=S['to']-o;R=sec.seconds(S);dm=sum(r['dmg'] for r in R)/max(1,len(R))/1e6;m=mark.marks(S) or {}
    dead=[(t-o,g) for t,g in S['dead'] if t<=S['to']]
    lng=[]
    for x in cure2.surges(S):
        if x[1] and o<=x[0]<=S['to']:
            h=[r for r in S['taken'] if r[4]==1239871 and r[1]==x[2] and x[0]<=r[0]<=x[1]+.3];low=min([r[8]/r[9] for r in h if r[8] is not None and r[9]] or [1])
            if len(h)>4 and low<.6: lng.append((round(x[0]-o),M[x[2]][1],len(h),f"{low:.0%}"))
    far=0
    for s in range(0,int(T),1):
        a=sec.at(S,S['tank'],o+s);b=sec.at(S,S['healer'],o+s)
        if a and any(u for u in M if u!=S['tank'] and (p:=sec.at(S,u,o+s)) and math.dist(p,a)>40): far+=1
    rows.append((S['label'],round(T),dm,len(dead),S['boss']));tot.append(T if S['boss'] else 9e9)
    print(S['label'],f"first blow at {o:.0f} s, to Sentinel {T:.0f} s{'' if S['boss'] else ' NOT PULLED'}, {dm:.2f} M/s",{k:round(v) for k,v in m.items() if v is not None and k in('stand','under3','avatar','next')},'far >40 yd of the tank',far,'s; long surges',lng)
    for t,g in dead:
        h=[r for r in S['taken'] if r[1]==g and r[0]<=o+t+.2][-3:]
        cds=[json.dumps(e[4])[:0] for e in S['ev'] if 0]
        print('    dead',round(t,1),M[g][1],'last hits',[(round(r[0]-o,1),S['unit'].get(r[2],(0,'?'))[1],r[4],round(r[5]/1e3)) for r in h])
c=[x for x in rows if not x[3]]
print('keys',len(rows),'without a death',len(c),'wipes',sum(x[3]>=5 for x in rows),'median seconds',st.median(tot),'of those without a death',st.median([x[1] for x in c]) if c else None,'mean M/s',round(st.mean(x[2] for x in rows),2),'median M/s',round(st.median(x[2] for x in rows),2),'without a death',round(st.mean(x[2] for x in c),2) if c else None)
