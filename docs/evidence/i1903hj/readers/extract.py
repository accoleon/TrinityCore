"""Seconds from the stand of the first gather, -20 to +45, for Arms, Outlaw and their party.
extract.py OUT.pkl [--min N] ARCHIVE:RUN[:LABEL] ...   side 'ref' is 26582959 (Rq8vjW6TXLaMwYPA#1)
A side: who{guid:spec}, D (t,g,spell,target,amount,kind,crit), C (t,g,spell,target entry,payload), A (t,g,what,spell,stacks,max_ms,own), pos, extra rows"""
import sys, pickle, sqlite3, json, collections as Co
from lib import *
out={}
r=ref('26582959'); act,ab=r.master(); pl=r.players(); own=r.owner(); ST=31.0
D=[];C=[];A=[]
for e in mpc.ref_damage_events(r,ST-20,ST+45):
    s=e.get('sourceID'); g=s if s in pl else own.get(s)
    if e['type']!='damage' or g is None or e.get('targetID') in pl or e.get('targetID') in own: continue
    if act.get(e['targetID'],{}).get('type')=='Player': continue
    D.append((r.fs(e['timestamp'])-ST,g,0 if e['abilityGameID']==1 else e['abilityGameID'],'%s.%s'%(e['targetID'],e.get('targetInstance') or 0),e.get('amount',0)+e.get('absorbed',0),'periodic' if e.get('tick') else 'spell',e.get('hitType')==2))
for e in r.events('Casts','Friendlies',ST-20,ST+45):
    if e['type']=='cast' and e.get('sourceID') in pl: C.append((r.fs(e['timestamp'])-ST,e['sourceID'],e['abilityGameID'],e.get('targetID'),e))
for e in r.events('Buffs','Friendlies',0,ST+31,check=False):
    t=r.fs(e['timestamp'])-ST
    if t>31: continue
    A.append((t,e.get('targetID'),e['type'],e.get('abilityGameID'),e.get('stack'),None,e.get('sourceID')))
out['ref']=dict(who={g:i['spec'].split('-')[-1] for g,i in pl.items()},D=D,C=C,A=A,names=ab)
SP={'Saed':'Outlaw','Tret':'Arms','Tufl':'Feral','Kuko':'Restoration','Viad':'Brewmaster'}
args=sys.argv[2:]; gmin=4
if args[0]=='--min': gmin=int(args[1]); args=args[2:]
for a in args:
    f,run,*lab=a.split(':'); lab=lab[0] if lab else ''
    c=sqlite3.connect('file:%s?mode=ro'%f,uri=True); nm=dict(c.execute('select guid,name from bot'))
    par=Co.defaultdict(dict)
    keys=Co.defaultdict(set)
    for g,p in c.execute("select guid,payload from event where run_id=? and subsystem='Group' and feature='run' and type='enter'",(run,)):
        if g in nm and nm[g][:4] in SP: par[nm[g][-2:]][g]=SP[nm[g][:4]]
    # chains
    for sfx,who in sorted(par.items()):
        q=','.join(map(str,who)); beg={};stand=None;key=None
        for t,p in c.execute("select t,payload from event where run_id=? and guid in (%s) and subsystem='Group' and feature='run' and type='keystone' order by t"%q,(run,)):
            if json.loads(p)['result']=='running' and key is None: key=t
        for t,p in c.execute("select t,payload from event where run_id=? and guid in (%s) and subsystem='Group' and feature='pull' and type='chain' order by t"%q,(run,)):
            d=json.loads(p); ch=d.get('chain')
            if key and t<key: continue
            if d.get('result')=='begin': beg[ch]=(t,d.get('pack'))
            if d.get('result')=='stand' and ch in beg and (beg[ch][1] or 0)>=gmin: stand=t; b=beg[ch]; break
        if stand is None: print(lab+sfx,'no stand'); continue
        s=dict(who=who,D=[],C=[],A=[],X=[],stand=(stand-(key or stand))/1000,begin=(b[0]-stand)/1000,pack=b[1])
        for t,g,F,y,p,x,yy in c.execute("select t,guid,feature,type,payload,x,y from event where run_id=? and guid in (%s) and t between ? and ? order by t"%q,(run,stand-60000,stand+45000)):
            d=json.loads(p); u=(t-stand)/1000; k=F+'.'+y
            if k=='damage.done':
                if d['target_entry'] and u>-20: s['D'].append((u,g,0 if d['kind']=='melee' else d['spell'],d['target_guid'],d['amount'],d['kind'],bool(d['crit'])))
            elif k=='metrics.aura': s['A'].append((u,g,d['what'],d['spell'],d.get('stacks'),d.get('max_duration_ms'),d.get('caster')==nm[g]))
            elif k in('rotation.cast_verified','rotation.cast_unverified'):
                if d.get('why') in mpc.NOT_CAST: continue
                s['C'].append((u-d.get('read_ms',300)/1000,g,d['spell'],d.get('target_entry'),dict(d,k=k)))
            elif F in('heal',) : continue
            else: s['X'].append((u,g,k,d,x,yy))
        out[lab+sfx]=s; print(lab+sfx,'stand',s['stand'],'pack',s['pack'],len(s['D']),len(s['C']),len(s['A']),Co.Counter(x[2] for x in s['X']).most_common(4))
pickle.dump(out,open(sys.argv[1],'wb'))
