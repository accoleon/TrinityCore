"""Boss swings (landed or avoided) round each cast's begin: count per half second from -1.5 s; seven +24 logs (pickles of i1903la: argument 1) and our pulls (run 3)."""
import pickle,glob,sys,sqlite3,json
from collections import Counter
S={241812:{1235072:'pile',1235075:'pile',1235076:'pile',1234233:'Supplies',1235125:'Bellow',1234681:'Bellow',1235129:'Slam',1234021:'Slam'},
   244100:{1235548:'Torment',1235623:'Squall',1235783:'Frostspike',1235656:'Tempest'},
   246404:{1242860:'Maul',1297792:'Onslaught',1297797:'Slam',1243011:'Fury',1243002:'FuryAura'}}
INST={1234233,1243011,1243002}
SPAN={'Supplies':13,'Tempest':16,'Onslaught':14,'Fury':12,'FuryAura':12}
def hist(ev,sw):
    out={}
    for k in dict.fromkeys(n for _,n in ev):
        c=Counter()
        for t,n in ev:
            if n==k:
                for s in sw:
                    d=(s-t)/1000
                    if -1.5<=d<SPAN.get(k,8): c[int((d+10)*2)/2-10]+=1
        out[k]=(sum(n==k for _,n in ev),dict(sorted(c.items())))
    return out
def add(T,o):
    for k,(n,c) in o.items():
        a=T.setdefault(k,[0,Counter()]); a[0]+=n; a[1].update(c)
for b in S:
    L={};O={}
    for p in glob.glob(sys.argv[1]+'/**/*.pkl',recursive=True):
        D=pickle.load(open(p,'rb'));A=D['actors'];g=lambda i:(A.get(i) or {}).get('gameID')
        sw=[e['timestamp'] for e in D['DamageTakenF'] if e['abilityGameID']==1 and g(e.get('sourceID'))==b]
        ev=[(e['timestamp'],S[b][e['abilityGameID']]) for e in D['CastsE'] if g(e.get('sourceID'))==b and e['abilityGameID'] in S[b] and (e['type']=='begincast' or e['abilityGameID'] in INST)]
        add(L,hist(ev,sw))
    c=sqlite3.connect("file:/home/accoleon/.claude-personal/jobs/25936b7b/tmp/no.sqlite?mode=ro",uri=True)
    enc={241812:3207,244100:3208,246404:3209}[b]
    for i,inst,lo,hi in c.execute("select id,instance_id,opened_ms,ended_ms from encounter where run_id=3 and encounter_id=? and result='kill'",(enc,)).fetchall():
        ps=[g for g,in c.execute("select guid from encounter_player where encounter=?",(i,))]
        sw=[t for t,p in c.execute(f"select t,payload from event where run_id=3 and feature='damage' and type='taken' and t between ? and ? and guid in ({','.join(map(str,ps))})",(lo,hi)) if f'"source_entry":{b}' in p and '"kind":"melee"' in p]
        ev=[]
        for t,p in c.execute("select t,payload from event where run_id=3 and type='enemy_cast_begin' and t between ? and ?",(lo,hi)):
            d=json.loads(p)
            if d["instance_id"]==inst and d["caster_entry"]==b and d["spell"] in S[b]: ev.append((t,S[b][d["spell"]]))
        if b==241812:   # Supplies is instant: 40.1 s steps from 30.3 s
            ev+= [(lo+30300+40100*n,'Supplies') for n in range(8) if lo+30300+40100*n<hi]
        add(O,hist(ev,sw))
    for k in L:
        print(b,k); print("   logs",L[k][0],dict(sorted(L[k][1].items()))); 
        if k in O: print("   ours",O[k][0],dict(sorted(O[k][1].items())))
