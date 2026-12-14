import json,gzip,sys,glob,os,statistics as st
cache=sys.argv[1]; src=int(sys.argv[2])
ev=[]
for f in sorted(glob.glob(cache+'/*.json.gz'),key=os.path.getmtime)[-6:]:
    d=json.load(gzip.open(f))
    if 'Qd8PDF6ZC7MtLWXG' not in d.get('query',''): continue
    try: ev+=d['data']['reportData']['report']['events']['data']
    except Exception: pass
seen=set();by={}
for e in ev:
    k=(e['timestamp'],e.get('abilityGameID'),e.get('targetID'),e.get('amount'),e['type'])
    if k in seen or e['type']!='damage' or e.get('sourceID')!=src: continue
    seen.add(k); by.setdefault(e['abilityGameID'],[]).append(e)
print("ability hits crit% nc_avg nc_unmit_avg crit_avg critmult")
for a,l in sorted(by.items(),key=lambda x:-sum(e.get('amount',0) for e in x[1])):
    nc=[e for e in l if e.get('hitType')==1]; c=[e for e in l if e.get('hitType')==2]
    na=st.mean([e['amount']+e.get('absorbed',0) for e in nc]) if nc else 0
    nu=st.mean([e.get('unmitigatedAmount',0) for e in nc]) if nc else 0
    ca=st.mean([e['amount']+e.get('absorbed',0) for e in c]) if c else 0
    print(a,len(l),round(100*len(c)/len(l),1),round(na),round(nu),round(ca),round(ca/na,2) if na else '')
