# vsum.py DIR: old.txt and new.txt of volley.cpp beside the recorded volleys: per volley the lowest health of the four at the bellow, Toxic Spores' loss, stacks and bearers.
import sys,collections,statistics as st
D=sys.argv[1]; M=['T','H','E','A','S']
def rd(f):
    R=collections.defaultdict(list)
    for l in open(f):
        w=l.split(); mm=[list(map(float,x.split(':'))) for x in w[5:10]]
        R[(w[1],int(w[2]),int(w[3]))].append((mm,int(w[10])))
    return R
O,N=rd(D+'/old.txt'),rd(D+'/new.txt')
def s(r):
    lo=[];loss=[];tl=[];g=[];tg=[];br=[];mis=[];ref=[];mem=[[] for _ in range(4)]; dn=0
    for mm,mi in r:
        al=[m for m in mm[1:] if m[0]!=1]
        if al: lo.append(min(max(0,m[3]) for m in al))
        dn+=sum(m[0]==2 for m in al)
        for k,m in enumerate(mm[1:]):
            if m[0]!=1: mem[k].append(max(0,m[3]))
        loss.append(sum(m[4] for m in al)); tl.append(mm[0][4]); g.append(sum(m[5] for m in al)); tg.append(mm[0][5]); br.append(sum(m[5]>0 for m in al)); mis.append(mi); ref.append(sum(m[6] for m in mm))
    q=lambda v,f:sorted(v)[int(len(v)*f)] if v else -1
    return dict(lo=st.mean(lo) if lo else -1,p10=q(lo,.1),loss=st.mean(loss),tank=st.mean(tl),g=st.mean(g),br=st.mean(br),tg=st.mean(tg),mis=st.mean(mis),ref=st.mean(ref),dn=dn/len(r),mem=[round(st.mean(v)) if v else None for v in mem],lossv=loss)
tot=collections.defaultdict(list)
for k in O:
    a,b=s(O[k]),s(N[k]); mm=O[k][0][0]; rec=[m[1] for m in mm[1:] if m[0]!=1]; chk=[m[2] for m in mm[1:] if m[0]!=1]
    print(f"{k[0]:8} b{k[1]} {k[2]:2} rec lowest {min(rec) if rec else -1:4.0f} (re-run {min(chk) if chk else -1:4.0f}) | before {a['lo']:4.0f} p10 {a['p10']:4.0f} {a['mem']} loss {a['loss']:4.0f} tank {a['tank']:4.0f} g {a['g']:.1f} br {a['br']:.1f} dn {a['dn']:.2f} | after {b['lo']:4.0f} p10 {b['p10']:4.0f} {b['mem']} loss {b['loss']:4.0f} tank {b['tank']:4.0f} g {b['g']:.1f} br {b['br']:.1f} im {b['ref']:.1f} dn {b['dn']:.2f} missed {a['mis']:.2f}/{b['mis']:.2f}")
    for t,x in(('b',a),('a',b)):
        for y in('lo','p10','loss','tank','g','tg','ref','br','mis','dn'): tot[t,k[2],y].append(x[y])
for c in(6,12):
    for t in 'ba': print(c,'before' if t=='b' else 'after ',{y:round(st.mean(tot[t,c,y]),2) for y in('lo','p10','loss','tank','g','tg','ref','br','mis','dn')},'n',len(tot[t,c,'lo']))
