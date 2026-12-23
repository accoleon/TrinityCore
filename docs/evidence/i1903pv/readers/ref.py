import sys,json,glob,os,importlib.machinery,importlib.util
sys.path.insert(0,'/home/accoleon/wowmidnight/tools/lib'); import wcl
rt='/home/accoleon/wowmidnight-runtime'; w=wcl.GuardedWcl(rt+'/cache/warcraftlogs')
out={}
for f in sorted(glob.glob('/home/accoleon/wowmidnight/docs/reference/mplus/den-of-nalorakk/*.json')):
    d=json.load(open(f)); x=d.get('wcl') or {}
    if x.get('status')!='matched': continue
    s=x['fight_start_ms']-x['report_start_ms']; e=x['fight_end_ms']-x['report_start_ms']; R={}
    for ty in ('Casts','Healing','DamageDone','Deaths'):
        t=s; ev=[]
        if ty=='DamageDone' or ty=='Healing':
            # positions and fight times only: a sample per source is enough
            pass
        while t is not None and t<e:
            q='{reportData{report(code:"%s"){events(dataType:%s,fightIDs:[%d],startTime:%d,endTime:%d,includeResources:true,limit:10000){data nextPageTimestamp}}}}'%(x['report'],ty,x['fight'],t,e)
            r=w.query(q)['reportData']['report']['events']; ev+=r['data']; t=r['nextPageTimestamp']
            if ty=='DamageDone': break
        R[ty]=ev
    p=w.query('{reportData{report(code:"%s"){playerDetails(fightIDs:[%d])}}}'%(x['report'],x['fight']))['reportData']['report']['playerDetails']['data']['playerDetails']
    R['players']={a['id']:(a['type']+'-'+a['specs'][0]['spec'],role) for role,l in p.items() for a in l}; R['start']=s; R['end']=e; R['level']=d['mythic_level']
    out[d['run_id']]=R; print(d['run_id'],{k:len(v) for k,v in R.items() if isinstance(v,(list,dict))},w.live,flush=True)
    if w.live>260: print('stop: live requests'); break
json.dump(out,open('/tmp/pv/ref.json','w')); print(w.points_line())
