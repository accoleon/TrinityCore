"""replay of the rogue's stored combo points: takes a key from our builder and finisher casts, what one more stored point per take is worth.
A take: a builder outside a kill with stored points (share of builders that took in the log 26968381, 0.84), or a finisher that refills
the bar. Each take stores one point: 15 percent for a clone at the next take (clone damage a hit cluster of the attack it is on), and one
combo point more for the finishers (damage per combo point), bounded by the energy a finisher and builder need."""
import sys,bisect,collections as C,statistics as st; sys.path.insert(0,'qg'); import lib
S=lib.load('qz.pkl'); G=lib.groups(S)
B={53,1752,197835,185438,426591,114014,703}; F={196819,319175,280719,441776}
CL={1269205,1269565,1269560,1269209,1269336,1269340}; CLF={1269205,1269565,1269560}
FD={196819,319175,280720,282449,328082,319190,462241,462242,462243,462244,462247,462248,1269205,1269565,1269560,1309309,386081}
for g,ss in G.items():
    if g.startswith('log'): continue
    nb=nf=0; cd=C.Counter(); cn=C.Counter(); fd=0; tot=0; blade=0
    for x in ss:
        nb+=sum(s in B for t,s in x.s['c']['Subtlety']); nf+=sum(s in F for t,s in x.s['c']['Subtlety'])
        last={}
        for d in x.s['d']:
            if d[1]!='Subtlety': continue
            tot+=d[3]
            if d[2] in FD: fd+=d[3]
            if d[2] in CL:
                if d[0]-last.get(d[2],-9)>.35: cn[d[2]]+=1
                last[d[2]]=d[0]; cd[d[2]]+=d[3]
    n=len(ss); nb/=n; nf/=n; fd/=n*1e6; tot/=n*1e6
    ncl=sum(cn[a] for a in CLF)/n; clF=sum(cd[a] for a in CLF)/max(1,sum(cn[a] for a in CLF))/1e6; clB=sum(cd[a] for a in CL-CLF)/max(1,sum(cn[a] for a in CL-CLF))/1e6
    tb=.84*nb; tf=.55*nf; takes=tb+tf
    # the added point goes to a builder's take or a finisher's take in proportion
    clones=takes*.15*(tb*clB+tf*clF)/takes
    cp=nf*6.6; perCp=fd/cp           # damage per combo point spent, clones and echoes included
    # one more finisher (6.6 points) replaces builders: it still needs its energy (35 less 6.6 x 5 back); points only
    pts=takes*perCp
    print(f"{g}: builders {nb:.0f} finishers {nf:.0f} takes {takes:.0f} | clone worth finisher {clF:.2f}M builder {clB:.2f}M | rogue {tot:.0f}M of which finishers {fd:.0f}M, {perCp*1e3:.0f}k a point | clones +{clones:.1f}M, points +{takes:.0f} of {cp:.0f} = up to +{pts:.0f}M, energy +{takes*5:.0f}")
