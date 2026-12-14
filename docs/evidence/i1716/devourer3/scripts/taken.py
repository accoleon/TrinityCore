import re,sys,json,gzip,glob,os,statistics as st
ids={1279200,1245455,1214595,1239127,1246160,1217610,1246169,473662,1225823,1225827,1246168,1245414,1213649,1221162}
tk={}
for l in open(sys.argv[1],errors='replace'):
    if 'DmgTaken victim' not in l: continue
    m=re.search(r'victim (\d+) spell (\d+) type \d+ in (\d+) takenMod ([\d.]+)',l)
    if m and int(m.group(2)) in ids and m.group(1)=='248475' or (m and int(m.group(2)) in ids):
        tk.setdefault(int(m.group(2)),[]).append(float(m.group(4)))
cache='/home/accoleon/wowmidnight-runtime/cache/warcraftlogs'
ref={};seen=set()
for f in sorted(glob.glob(cache+'/*.json.gz'),key=os.path.getmtime)[-14:]:
    d=json.load(gzip.open(f))
    if 'Qd8PDF6ZC7MtLWXG' not in d.get('query',''): continue
    for e in d['data']['reportData']['report']['events']['data']:
        k=(e['timestamp'],e.get('abilityGameID'),e.get('targetID'),e.get('amount'))
        if e['type']!='damage' or e.get('sourceID')!=295 or k in seen or e.get('hitType')!=1 or not e.get('unmitigatedAmount'): continue
        seen.add(k); ref.setdefault(e['abilityGameID'],[]).append((e['amount']+e.get('absorbed',0))/e['unmitigatedAmount'])
for s in sorted(ids):
    a=tk.get(s,[]); r=ref.get(s,[])
    print(s, 'ours takenMod', len(a), round(st.mean(a),3) if a else '-', ' ref amount/unmitigated(noncrit)', len(r), round(st.mean(r),3) if r else '-')
