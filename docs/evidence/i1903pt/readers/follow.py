# The members' walk behind the puller over the recorded tank walks of the gathers that stand at the puller: the wait point's rule
# and the steps are the code's; whether a trail point stands clear is not recorded and counts as clear.
from plib import *
SP=7.0
def sim(track,start,keep_walk,pause,gap):
    trail=[track[0][1:]];wait=trail[0];wi=0;pick=-9;p=start;dest=None;stop=0;out=[]
    for i,(t,x,y) in enumerate(track):
        if d2(x,y,*trail[-1])>=3: trail.append((x,y))
        mv=i and d2(x,y,*track[i-1][1:])>.25
        if t-pick>=.5:
            pick=t
            if d2(x,y,*wait)>(keep_walk if mv else 24):
                for j in range(len(trail)-1,wi,-1):
                    if d2(x,y,*trail[j])>=12: wait=trail[j];wi=j;break
        # the member
        if d2(*p,*wait)>6 or dest:
            left=d2(*p,*dest) if dest else 0
            if (not dest and t>=stop) or (dest and gap and left<=4):
                k=min(range(wi+1),key=lambda i:(d2(*p,*trail[i])>=8,-i if d2(*p,*trail[i])<8 else d2(*p,*trail[i])))
                while k<wi and d2(*p,*trail[k])<8: k+=1
                q=trail[k] if d2(*p,*wait)>8 else wait
                if not dest or d2(*p,*q)>left+3: dest=q
            if dest:
                l=d2(*p,*dest);s=SP*.1
                if l<=s: p=dest;dest=None;stop=t+pause
                else: p=(p[0]+(dest[0]-p[0])*s/l,p[1]+(dest[1]-p[1])*s/l)
        out.append(d2(*p,x,y))
    return out
G=C.defaultdict(list);E=C.defaultdict(list)
for k,P in PR.items():
    T=P['m']['DeathKnight-Blood'];b=None;kind=None
    for t,c in P['chain']:
        if c['result']=='begin': b=t
        if c['result']=='stand_plan': kind=c['kind']
        if c['result']=='stand' and b and kind=='tank' and 5000<t-b<60000:
            tr=[];z=b
            while z<=t:
                a=pos(T,z,1200)
                if a: tr.append(((z-b)/1000,*a))
                z+=100
            if len(tr)<40: b=None;continue
            for s in('Paladin-Holy','Shaman-Elemental','Warrior-Arms','Rogue-Subtlety'):
                p=pos(P['m'][s],b,1500)
                if not p or d2(*p,*tr[0][1:])>60: continue
                rec=[d2(*q,x,y) for ti,x,y in tr[40::10] for q in [pos(P['m'][s],b+ti*1000,800)] if q]
                G[s,'recorded']+=rec
                e=pos(P['m'][s],t,1200)
                if e: E[s,'recorded'].append(d2(*e,*tr[-1][1:]))
                for nm,a in(('old rule',(24,.3,False)),('leaves at 15 yd',(15,.3,False)),('leaves at 15 yd, steps joined',(15,0,True))):
                    o=sim(tr,p,*a);G[s,nm]+=o[40::10];E[s,nm].append(o[-1])
            b=None
for s in('Paladin-Holy','Shaman-Elemental','Warrior-Arms','Rogue-Subtlety'):
    for nm in('recorded','old rule','leaves at 15 yd','leaves at 15 yd, steps joined'):
        v=G[s,nm];e=E[s,nm];print('%-17s %-30s yd behind from 4 s on: quartiles %s; at the stand (%d): %s'%(s,nm,[round(x) for x in S.quantiles(v,n=4)],len(e),[round(x) for x in S.quantiles(e,n=4)]))
