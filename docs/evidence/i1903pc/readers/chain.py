# Blows of over half a member's health by a cast with a cast bar: what the timeline's cast_bar entry had for the member
# (full, halved, absent) and whether the kick planner had found no kicker for that cast before it landed.
import sys,collections; sys.path.insert(0,'readers'); sys.dont_write_bytecode=True
import mj
C=collections.defaultdict(collections.Counter)
for s in('no','nb','mj'):
    for P in mj.load('pk/'+s):
        ev=P['ev']
        for i,e in enumerate(ev):
            if not(e[2]=='damage' and e[3]=='taken' and e[4]['spell'] in(1297778,1241214,1246847,1246687,1246957) and mj.role(P['mem'].get(e[1],'x'))!='tank'): continue
            d=e[4]; f=(d['damage']+d['absorbed'])/d['max_hp']
            if f<.5: continue
            g=int(d['source_guid'][-10:],16); w=[x for x in ev[max(0,i-1500):i] if e[0]-4.6<x[0]<e[0]]
            un=[x for x in w if x[3]=='kick_unassigned' and x[4]['caster_guid']==g and x[4]['spell']==d['spell']]
            en=[x for x in w if x[2]=='timeline' and x[3]=='entry' and x[4]['source']=='cast_bar' and x[4]['caster_guid']==g and x[4]['spell']==d['spell']]
            nm=None
            for x in ev:
                if x[1]==e[1] and x[2]=='recovery' : break
            t=en[-1][4]['targets'] if en else ''
            C[d['spell']]['entry: '+('none' if not en else ('halved' if 'halved' in t else 'full'))+', '+str(len(t.split(';')) if t else 0)+' target, unassigned '+str(bool(un))]+=1
for k,v in C.items(): print(k,dict(v))
