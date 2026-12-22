"""What a Leech 143924 pulse returns: every player of the reference with a Leech rating, and the Brewmasters' pulses after an Oxen Fortitude.
Reads pl-CODE-ID.json (fetch.py); writes ox-CODE.json.
Usage: leech.py SCRATCH_DIR"""
import sys
S=sys.argv[1]
import json,collections,bisect
def series(ev):
    ev=sorted(ev); c=[0]
    for _,a in ev: c.append(c[-1]+a)
    return [a for a,_ in ev],c
def W(s,a,b): return s[1][bisect.bisect_right(s[0],b)]-s[1][bisect.bisect_right(s[0],a)]
def go(name,pid,dd,hd,rating,refheal=None):
    k=rating/69.03/100
    L=sorted((h['timestamp'],h.get('amount',0)+h.get('overheal',0),h.get('amount',0)) for h in hd if h['abilityGameID']==143924 and h['sourceID']==pid)
    raw=lambda h:h.get('amount',0)+h.get('overheal',0)
    d=series((x['timestamp'],x.get('amount',0)) for x in dd if x['type']=='damage' and x['sourceID']==pid)
    hs=[h for h in hd if h['type']=='heal' and h['sourceID']==pid and h['abilityGameID']!=143924]
    own=series((h['timestamp'],h.get('amount',0)) for h in hs if h.get('targetID')==pid); oth=series((h['timestamp'],h.get('amount',0)) for h in hs if h.get('targetID')!=pid)
    ownr=series((h['timestamp'],raw(h)) for h in hs if h.get('targetID')==pid); othr=series((h['timestamp'],raw(h)) for h in hs if h.get('targetID')!=pid)
    allt=sorted(d[0]+own[0]+oth[0])
    def quiet(t): i=bisect.bisect_left(allt,t-30); return i>=len(allt) or allt[i]>t+15
    P=[(t-1212,t,l) for t,l,_ in L if quiet(t) and quiet(t-1212)]
    f={'damage+RAW heals on others':lambda a,b:W(d,a,b)+W(othr,a,b),'damage':lambda a,b:W(d,a,b),'damage+eff heals on others':lambda a,b:W(d,a,b)+W(oth,a,b),'damage+own heals':lambda a,b:W(d,a,b)+W(own,a,b),'damage+all effective':lambda a,b:W(d,a,b)+W(own,a,b)+W(oth,a,b),'damage+all raw':lambda a,b:W(d,a,b)+W(ownr,a,b)+W(othr,a,b)}
    print();print(name,'leech %.2f%%'%(100*k),'pulses',len(L),'raw heal %.2fM over %d%%'%(sum(x[1] for x in L)/1e6,100-100*sum(x[2] for x in L)/max(1,sum(x[1] for x in L))),'damage %.0fM own %.0fM others %.0fM'%(d[1][-1]/1e6,own[1][-1]/1e6,oth[1][-1]/1e6),'quiet',len(P))
    for n,g in f.items(): print('    %-24s within 1%% or 2 hp: %d'%(n,sum(abs(k*g(a,b)-l)<=max(2,.01*l) for a,b,l in P)))
C='Rq8vjW6TXLaMwYPA'
for i,n,r in((2,'Feral',318),(3,'Restoration',78),(4,'Arms',90),(5,'Outlaw',314)):
    x=json.load(open(f'{S}/pl-{C}-{i}.json')); go(n,i,x['dd'],x['hd'],r)

import sys
sys.path.insert(0,'/home/accoleon/wowmidnight/tools/lib'); import wcl
w=wcl.GuardedWcl('/home/accoleon/wowmidnight-runtime/cache/warcraftlogs')
for code,f,r in(('Rq8vjW6TXLaMwYPA',1,555),('vR8tTGzc4XkYZJBN',5,555),('GTX9FJpVA7yBbQYc',4,316)):
    o=json.load(open(f'{S}/ref-{code}.json')); T=o['tank'][0]; fi=o['meta']
    ox=w.query('{ reportData { report(code: "%s") { events(dataType: Healing, hostilityType: Friendlies, fightIDs: [%d], startTime: %d, endTime: %d, limit: 10000, abilityID: 1242197, includeResources: true) { data nextPageTimestamp } } } }'%(code,f,fi['startTime'],fi['endTime']))['reportData']['report']['events']['data']
    json.dump(ox,open(f'{S}/ox-{code}.json','w'))
    go('Brewmaster '+code,T,json.load(open(f'{S}/dd-{code}.json')),o['hl']+ox,r)
    L=[(h['timestamp'],h.get('amount',0)+h.get('overheal',0)) for h in o['hl'] if h['abilityGameID']==143924]; dd=series((x['timestamp'],x.get('amount',0)) for x in json.load(open(f'{S}/dd-{code}.json')) if x['type']=='damage' and x['sourceID']==T); k=r/69.03/100
    P=[(next((x for x in L if x[0]>=h['timestamp']-2),None),h) for h in ox]; P=[(l,h) for l,h in P if l and l[0]-h['timestamp']<1180]
    raw=lambda h:h.get('amount',0)+h.get('overheal',0)
    print('   pulses with one Oxen Fortitude',len(P),'pulse less the damage share, over the share of the raw heal, within 6%:',sum(abs((l[1]-k*W(dd,l[0]-1212,l[0]))/(k*raw(h))-1)<.06 for l,h in P),'of the effective heal:',sum(abs((l[1]-k*W(dd,l[0]-1212,l[0]))/max(1,k*h.get('amount',0))-1)<.06 for l,h in P))
