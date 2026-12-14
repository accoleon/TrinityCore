import json,gzip,glob,os,sqlite3,sys
cache='/home/accoleon/wowmidnight-runtime/cache/warcraftlogs'
ev=[];seen=set()
for f in sorted(glob.glob(cache+'/*.json.gz'),key=os.path.getmtime)[-12:]:
    d=json.load(gzip.open(f))
    if 'Qd8PDF6ZC7MtLWXG' not in d.get('query','') or 'fightIDs: [22]' not in d['query']: continue
    for e in d['data']['reportData']['report']['events']['data']:
        k=(e['timestamp'],e.get('abilityGameID'),e.get('targetID'),e.get('amount'),e['type'])
        if e['type']!='damage' or e.get('sourceID')!=295 or k in seen: continue
        seen.add(k); ev.append(e)
ref={}
for e in ev:
    r=ref.setdefault(e['abilityGameID'],[0,0,0,0.0,0.0])
    a=e['amount']+e.get('absorbed',0); r[0]+=a; r[1]+=1
    if e['hitType']==2: r[2]+=1
    else: r[3]+=e.get('unmitigatedAmount',0); r[4]+=a
db=sqlite3.connect('file:'+sys.argv[1]+'?mode=ro',uri=True)
ours={}
for enc,name in [x.split(':') for x in sys.argv[2:]]:
    g=db.execute("select guid,active_ms from encounter_player where encounter=? and name=?",(int(enc),name)).fetchone()
    for sp,amt,ab,hits,crits in db.execute("select spell,amount,absorbed,hits,crits from encounter_spell where encounter=? and guid=? and kind='damage'",(int(enc),g[0])):
        o=ours.setdefault(sp,{}); o[enc]=(amt+ab,hits,crits)
encs=[x.split(':')[0] for x in sys.argv[2:]]
dur_ref=191.6
print("spell      ref_amt hits crit%  nc_avg | "+" | ".join(f"enc{e} amt ratio hits crit% nc_est" for e in encs))
for sp in sorted(set(ref)|set(ours),key=lambda s:-ref.get(s,[0])[0]):
    r=ref.get(sp,[0,0,0,0,0]); nc=r[4]/max(1,r[1]-r[2])
    line=f"{sp:8d} {r[0]:9d} {r[1]:4d} {100*r[2]/max(1,r[1]):5.1f} {nc:7.0f} |"
    for e in encs:
        o=ours.get(sp,{}).get(e)
        if not o: line+="    -                         |"; continue
        est=o[0]/max(1,(o[1]-o[2])+o[2]*2.5) if o[1] else 0
        line+=f" {o[0]:9d} {o[0]/max(1,r[0]):5.2f} {o[1]:4d} {100*o[2]/max(1,o[1]):5.1f} {est:7.0f} |"
    print(line)
