import json,sys
sys.path.insert(0,'/home/accoleon/wowmidnight/tools/lib'); sys.path.insert(0,'/home/accoleon/wowmidnight/stacks/active/i1903pb/tree/docs/evidence/i1903al')
import wcl, recon
w=wcl.GuardedWcl(recon.CACHE,offline=False,reserve=300,wait=False,log=lambda m:print(m,file=sys.stderr))
L=json.load(open('logs.json')); out={}
WIN={'26968381':(845,1060),'22537757':(815,910),'23320902':(789,852),'23351536':(730,822),'24460440':(794,980),'24953478':(718,803),'27648502':(742,844),'27677950':(760,985)}
for run,(a,b) in WIN.items():
    r=L[run]; s=r['t0']+a*1000; e=r['t0']+b*1000; ev=[]
    while True:
        q='{ reportData { report(code: "%s") { events(fightIDs: [%s], dataType: DamageDone, hostilityType: Friendlies, startTime: %d, endTime: %d, limit: 10000) { nextPageTimestamp data } } } }'%(r['code'],r['fight'],s,e)
        x=w.query(q)['reportData']['report']['events']; ev+=x['data']
        if not x.get('nextPageTimestamp'): break
        s=x['nextPageTimestamp']
    out[run]=ev; print(run,len(ev))
json.dump(out,open('logs_dd.json','w')); print(w.snap)
