"""accept.py DB...: the three figures of the check, per key and pooled, against log 22980036 and the median of the 15 logs: the Rogue's damage in the first 20 s at the ridge and
the first 10 s at The Hoardmonger; Shadow Blades, Shadow Dance and Secret Technique after the stand against the log's; its damage a second over the staged window."""
from stats import *
LOG='22980036';WIN={'Ridge':20,'The Hoardmonger':10};SPAN={'Ridge':(0,90),'The Hoardmonger':(0,40)};K3=KEY[1:]
def D(S,t0,a,b,g=None): return sum(d[5] for d in S['dmg'] if d[1]==(g or S['g']) and a<=d[0]-t0<b)/1e6
def dk(S): return next((g for g,s in S['spec'].items() if s and 'Blood' in s),None) if 'spec' in S else None
R=C.defaultdict(dict);logs={run:load(run) for run in RUNS}
for run,S in logs.items():
    for t0,n in anchors(S):
        if n in WIN: R[n][run]=(D(S,t0,0,WIN[n]),line(S,t0)['f'],D(S,t0,*SPAN[n])/SPAN[n][1],sum(d[5] for d in S['dmg'] if 0<=d[0]-t0<WIN[n])/1e6)
for n in WIN: print('log',n,'%.1f M'%R[n][LOG][0],R[n][LOG][1],'%.2f M a second'%R[n][LOG][2],'| median of',len(R[n]),'logs %.1f M'%st.median(x[0] for x in R[n].values()),'%.2f M a second'%st.median(x[2] for x in R[n].values()))
for db in sys.argv[1:]:
    Q=C.defaultdict(list)
    for S in oload(db):
        for t0,n in oanchors(S):
            if n not in WIN: continue
            f=line(S,t0)['f'];lg=R[n][LOG];ok=all(f[k] is not None and lg[1][k] is not None and abs(f[k]-lg[1][k])<=1.5 for k in K3)
            Q[n].append((D(S,t0,0,WIN[n]),ok,D(S,t0,*SPAN[n])/SPAN[n][1],D(S,t0,0,WIN[n],S['tank']),f))
            print(f"{os.path.basename(db)} {n} {S['run']}: {Q[n][-1][0]:.1f} M ({Q[n][-1][0]/lg[0]:.2f} of the log) steps {f} within 1.5 s {ok} | {Q[n][-1][2]:.2f} M a second | the tank {Q[n][-1][3]:.1f} M | party {sum(d[5] for d in S['dmg'] if 0<=d[0]-t0<WIN[n])/1e6:.0f} M, log {lg[3]:.0f}")
    for n,q in Q.items(): m=st.median(x[0] for x in q);print('##',os.path.basename(db),n,f"n {len(q)} median {m:.1f} M = {m/R[n][LOG][0]:.2f} of log {LOG}, {m/st.median(x[0] for x in R[n].values()):.2f} of the logs' median; worst {min(x[0] for x in q):.1f}; steps in time {sum(x[1] for x in q)}; {st.median(x[2] for x in q):.2f} M a second; tank {st.median(x[3] for x in q):.1f}")
