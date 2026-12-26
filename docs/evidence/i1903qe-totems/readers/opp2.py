# area spells cast around a member with a Volatile / Magma Totem within 6 yd of the member: were they on it
import pickle,collections as C,math,bisect
from log import q,key,REFS
AREA={81297:'Consecration',319175:'Black Powder',319190:'Black Powder',50622:'Bladestorm',192090:'Thrash',77758:'Thrash',197835:'Shuriken Storm',123725:'Breath of Fire',22482:'Blade Flurry',459497:'Nimble Flurry',52212:'Death and Decay',378597:'Acid Rain',414613:'Lunar Beam',387621:'Dragonfire Brew',196733:'Special Delivery',7268:'Arcane Missiles',449569:'Meteorite',1301618:'',845:'Cleave',1680:'Whirlwind',106830:'Thrash',213771:'Swipe',106785:'Swipe',188443:'Chain Lightning',187874:'Crash Lightning'}
R=C.defaultdict(lambda:[0,0,0]); far=[]
for x in REFS:
    d=pickle.load(open(f'log-{x}.pkl','rb')); T=d['T']; act=d['act']; pl=d['pl']; fs=lambda e:(e['timestamp']-d['zero'])/1000; ab=d['ab']; P=d['pos']
    gid=lambda i:(act.get(i) or {}).get('gameID')
    ev=[e for e in T['DamageDone','Friendlies'] if e['type']=='damage']; ts=[fs(e) for e in ev]
    def near(k,t):
        L=P.get(k) or []; j=bisect.bisect(L,[t]); b=[z for z in L[max(0,j-1):j+1] if abs(z[0]-t)<=.7]
        return min(b,key=lambda z:abs(z[0]-t)) if b else None
    for g,c in ((248666,1246820),(272074,1309925)):
        cs=sorted(fs(e) for e in T['Casts','Enemies'] if e.get('abilityGameID')==c and e['type']=='cast')
        loc={}
        for e in ev:
            if gid(e.get('targetID'))==g and 'x' in e and e.get('resourceActor')==2: loc.setdefault(key(e,'target'),(e['x']/100,e['y']/100))
        for e in T['Deaths','Enemies']:
            k=key(e,'target')
            if gid(k[0])!=g or k not in loc: continue
            b=fs(e); u=[z for z in cs if z<=b]
            if not u or b-u[-1]>40: continue
            a=u[-1]; w=C.defaultdict(set)
            for z in ev[bisect.bisect(ts,a+.3):bisect.bisect(ts,b)]:
                if z.get('abilityGameID') in AREA and z.get('sourceID') in pl: w[z['sourceID'],z['abilityGameID'],round(fs(z),1)].add(key(z,'target'))
            for (sid,sp,t),tg in w.items():
                p=near(f'{sid}.0',t)
                if p:
                    dd=math.hypot(p[1]-loc[k][0],p[2]-loc[k][1])
                    if dd<=6: r=R[g,sp,ab.get(sp)]; r[0]+=1; r[1]+=k in tg
for k,v in sorted(R.items(),key=lambda z:(z[0][0],-z[1][0])): print(k,'casts within 6 yd of the totem',v[0],'struck it',v[1])
