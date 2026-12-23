exec(open('rog6.py').read().split("def run(")[0])
import sys, statistics
st_m=statistics.median
for rid in sys.argv[1:]:
    try:
        r=m.resolve_ref(rid,c); pl=r.players(); act,names=r.master(); p=next(i for i,q in pl.items() if 'Paladin-Holy' in q['spec'])
        al=sorted((e for e in m.ref_damage_events(r,0,1e9) if e.get('sourceID')==p),key=lambda e:e['timestamp'])
    except Exception as x: print(rid,repr(x)[:120]); continue
    dm=[e for e in al if e['abilityGameID']==81297]
    by=C.defaultdict(list)
    for e in dm: by[e['targetID'],e.get('targetInstance',0)].append(e['timestamp'])
    st=sorted({a for T in by.values() for a,b in zip(T,T[1:]) if 3<=b-a<=15}); S0=[]
    for t in st:
        if not S0 or t-S0[-1]>40: S0.append(t)
    ca=sorted((e for e in r.events('Casts') if e.get('sourceID')==p and e['type']=='cast'),key=lambda e:e['timestamp'])
    o=[]; used=set()
    for a in (275773,1241413,20473,415091,85673):
        ct=[e['timestamp'] for e in ca if e['abilityGameID']==a]; off=[]
        for t in ct:
            n=[s-t for s in S0 if -30<=s-t<=700]
            if n: off.append(n[0]); 
            if n and a in(275773,1241413): used.add(t+n[0])
        o.append(f"{names.get(a)} {len(ct)} casts, start within 0.7 s {len(off)}, offsets {[round(sorted(off)[int(len(off)*q)]) for q in(.1,.5,.9)] if off else '-'}")
    print(rid,len(S0),'starts, by neither Judgment nor Hammer',len(S0)-len(used),' | '.join(o))
