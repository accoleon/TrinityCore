import sys; sys.path.insert(0,'/tmp/gy'); from rl import *
import statistics as S
w=lambda a:(a+math.pi)%(2*math.pi)-math.pi
n=Counter()
for x in ['26582959','27596246','27681167','27700909','22980036','22537757']:
    r,act,ab,pl,tk,df,de,ca,ce,h,own,t0=load(x)
    for k,q in r.pages.items():
        if 'events(' not in q: continue
        for e in (r.cache.page(k)['data']['reportData']['report'].get('events') or {}).get('data') or []:
            if e.get('abilityGameID') in(1604,50259): n[x,act.get(e.get('targetID'),{}).get('name'),e['type']]+=1
    # member lead: distance of each member to the tank's stand (its position at t=12..20 s after last draw), second by second
    if x=='26582959':
        d=defaultdict(list)
        for e in df:
            if e.get('targetID')!=tk or e['abilityGameID']!=1 or e['hitType'] not in(1,2) or 'x' not in e: continue
            a=r.near(f"{e['sourceID']}.{e.get('sourceInstance',0)}",r.fs(e['timestamp']),.7)
            if not a: continue
            an=abs(math.degrees(w(math.atan2(a[2]-e['y']/100,a[1]-e['x']/100)+e['facing']/100)))
            d['behind' if an>110 else 'front' if an<70 else 'side'].append(e.get('absorbed',0)/max(1,e.get('amount',0)+e.get('absorbed',0)))
        print('stagger share',{k:(len(v),round(S.median(v),2)) for k,v in d.items()})
print('daze',n)
