import sys; sys.path.insert(0,'r'); import mj,keys,deaths as D
for s in ("qf","po","no"):
    for P in mj.load("h/"+s):
        if P['lv']!=24: continue
        for e in P['enc']:
            if e[0]=="The Hoardmonger": print(s,P['s'],"PULL %.0f-%.0f len %.0f %s left %.1f"%(e[1],e[2],e[2]-e[1],e[3],e[4] or 0), "deaths",[ (round(t-e[1]),P['mem'][g][:5]) for t,g in keys.build(P)['died'] if e[1]<=t<=e[2]+3])
        for r in D.rows(P):
            if r['sec']!="The Hoardmonger": continue
            e=next(x for x in P['enc'] if x[1]<=r['t']<=x[2]+3)
            pc=lambda v:f"{100*v/r['mx']:.0f}%"
            print("  ",s,P['s'],f"{r['t']:.1f} +{r['t']-e[1]:.0f} {r['who']}{' wipe' if r['wipe'] else ''} by {r['kill']} mx {r['mx']/1e6:.2f}M hp8 {r['hp8']:.0f} |",", ".join(f"{k[0][:14]} {k[1]} x{r['nh'][k]} {pc(v)}" for k,v in r['by'].most_common(5)),"healed",pc(r['healed']),"| tank",r['tank'] and round(r['tank']),"healer",r['healer'] and round(r['healer']),"| ready",r['ready'],"pressed",r['pressed'],"ext",r['ext'],"alive",{k:v for k,v in r['alive'].items() if k!='The Hoardmonger'})
