import json,sys
d=json.load(open(sys.argv[1]))
for k in d['kills']:
    dur=k['duration_s']; on={}; tot=0.0; apps=0
    for e in k['events']:
        tg=e['target']; t=e['t_s']
        if e['type']=='applybuff':
            on[tg]=t; apps+=1
        elif e['type']=='removebuff' and tg in on:
            tot+=t-on.pop(tg)
    for tg,t in on.items(): tot+=dur-t
    print(f"{k['report']}#{k['fight']} dur {dur:.1f}s applies {apps} target-seconds {tot:.0f} mean targets {tot/dur:.2f} ({100*tot/dur/20:.1f}% of 20 members)")
