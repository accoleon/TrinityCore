import pickle,math,collections
from collections import Counter,defaultdict
from norm import at
import refs_lib as R
nm=R.mc.Spells().name
G=[g for g in pickle.load(open('gathers.pkl','rb')) if g['side']=='logs' and g['stand'] and g['stand']-g['contact']>=5]
P={}
for f in {g['id'] for g in G}:
    r=pickle.load(open(f'log-{f}.pkl','rb')); a=r['a']; A=r['actors']; Q={}
    for dt in('DamageDone','DamageTaken'):
        for e in r['ev'][dt]:
            if e['type']!='damage': continue
            if dt=='DamageDone': k=(e['targetID'],e.get('targetInstance',0)); own=e['sourceID'] if e['sourceID'] in r['spec'] else A.get(e['sourceID'],{}).get('petOwner'); who=r['spec'].get(own)
            else: k=(e.get('sourceID'),e.get('sourceInstance',0)); who='took:'+str(r['spec'].get(e.get('targetID')))
            t=(e['timestamp']-a)/1000
            if k not in Q or t<Q[k][0]: Q[k]=(t,who,e['abilityGameID'])
    P[f]=Q
q=lambda x,p=.5:round(sorted(x)[int(len(x)*p)],1) if x else None
C=Counter();D=defaultdict(list);N=0; grip=[];cmd=[];who=Counter();byfirst=defaultdict(Counter); size=defaultdict(Counter)
def dist(g,k,t):
    p=at(g['track'],t); z=[x for x in g['pos'].get(k,[]) if abs(x[0]-t)<1]
    return math.dist(p,min(z,key=lambda x:abs(x[0]-t))[1:3]) if p and z else None
for g in G:
    ks=sorted((k for k in g['first'] if g['first'][k]<=g['stand']+.5),key=lambda k:g['first'][k]); pk=[]
    for k in ks:
        t=g['first'][k]
        if pk and t-pk[-1][0]<=1.5: pk[-1][1].append(k)
        else: pk.append((t,[k]))
    for i,(t,kk) in enumerate(pk):
        N+=1; f=P[g['id']][kk[0]]
        ds=[x for k in kk if (x:=dist(g,k,t)) is not None]
        # the tank's cast that met it: last tag-like cast in the 1.5 s before (or 0.2 after)
        c=[nm(x[1]) for x in g['casts'] if t-1.5<=x[0]<=t+.2 and x[1] in(195292,43265,50842,49576,56222,206930,433895,195182,49998)]
        o=next((n for n in ("Death Grip","Dark Command","Death's Caress","Death and Decay","Blood Boil") if n in c),'melee/none')
        C[o]+=1; size[('3+' if len(kk)>=3 else '1-2')][o]+=1
        if ds: D[o].append(min(ds))
        byfirst['first pack' if i==0 else 'last' if i==len(pk)-1 else 'middle'][o]+=1
    for c in g['casts']:
        if c[1] in(49576,56222) and g['contact']-1.5<=c[0]<g['stand']:
            k=(c[2].get('targetID'),c[2].get('targetInstance',0)); d=dist(g,k,c[0]); 
            d2=dist(g,k,c[0]) if d is not None else None
            fut=[x for x in g['pos'].get(k,[]) if 0<=x[0]-c[0]<3]
            (grip if c[1]==49576 else cmd).append((round(c[0]-g['contact'],1),round(g['stand']-c[0],1),d and round(d),g['ent'].get(k)))
print('packs met',N,'in',len(G),'gathers'); print({k:(v,f'{100*v//N}%','nearest creature yd p25/50/75',q(D[k],.25),q(D[k]),q(D[k],.75)) for k,v in C.most_common()})
for k in byfirst: print(k,dict(byfirst[k]))
for k in size: print(k,dict(size[k]))
actor={}
W=R.mc
import subprocess,json
print('grip targets',Counter(x[3] for x in grip).most_common(8)); print('command targets',Counter(x[3] for x in cmd).most_common(8))
print('grip: seconds before stand p25/50/75',q([x[1] for x in grip],.25),q([x[1] for x in grip]),q([x[1] for x in grip],.75),'command',q([x[1] for x in cmd],.25),q([x[1] for x in cmd]))
T=[g['stand']-g['contact'] for g in G]
print('share of grips in last 5 s',round(sum(x[1]<=5 for x in grip)/len(grip),2),'in first 2 s',round(sum(x[0]<=2 for x in grip)/len(grip),2), 'grip per gather',round(len(grip)/len(G),2),'command',round(len(cmd)/len(G),2))
