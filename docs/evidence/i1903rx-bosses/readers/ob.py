import sqlite3,sys,collections as C,json
sys.path.insert(0,'.')
def q(v,f='%.0f'):
    v=sorted(v); n=len(v)
    return '-' if not v else f%v[n//2]+'('+f%v[n//10]+'..'+f%v[min(n-1,n*9//10)]+')'
if __name__!="__main__": sys.argv=["x","H",""]
b={'H':3207,'S':3208}[sys.argv[1]]
NAMES={1:'Melee',0:'Melee',1235125:'Hearty Bellow',1234681:'Ravenous Bellow',1234734:'Spoiled Supplies',1234846:'Toxic Spores',1235405:'Bonespiked',1297699:'Rotten Supplies',1297701:'Rotten Ground',1235658:'Frozen Tempest',1235549:'Glacial Torment',1296519:'Rumbling Ward',1263590:'Rimeshatter',1265400:'Frostbite',1263597:'Rime Detonation',1235829:"Winter's Shroud",1297749:'FT outside',1235795:'Frostspike',1235641:'Raging Squall',1245593:'Putrid Burst',1234021:'Earthshatter Slam',1235129:'Bonespike Slam',1235635:'Squall impact',1236289:"Blizzard's Wrath"}
agg=C.defaultdict(lambda:C.defaultdict(lambda:dict(h=0,w=0,st=0,raw=[],pc=[],ab=[],dead=0))); M=C.Counter(); N=C.Counter()
for db in (sys.argv[2].split(",") if sys.argv[2] else []):
    d=sqlite3.connect(f'../db/{db}.sqlite')
    for eid,run,inst,a,e in d.execute('select id,run_id,instance_id,opened_ms,ended_ms from encounter where encounter_id=?',(b,)).fetchall():
        ks=d.execute('select level,route from keystone_run where run_id=? and instance_id=? and started_ms<? order by started_ms desc',(run,inst,a)).fetchone()
        if not ks: continue
        key=(ks[1],ks[0]) if len(sys.argv)<4 else sys.argv[3]
        M[key]+=(e-a)/60000; N[key]+=1
        by=C.defaultdict(list)
        for t,g,sp,o,hr,ab,mx,k in d.execute('select t,guid,spell,original,health_removed,absorbed,max_hp,killed from damage_taken where run_id=? and instance_id=? and t between ? and ? order by t',(run,inst,a-1000,e+1000)): by[sp or 0].append((t,g,o or 0,hr or 0,ab or 0,mx or 1,k))
        for sp,hs in by.items():
            A=agg[key][sp]; w=[]
            for h in hs:
                if not w or h[0]-w[-1][0]>1000: w.append((h[0],set()))
                w[-1][1].add(h[1])
            A['h']+=len(hs);A['w']+=len(w);A['st']+=sum(len(x[1]) for x in w)
            A['raw']+=[h[2]/1000 for h in hs];A['pc']+=[100*(h[3]+h[4])/h[5] for h in hs];A['ab']+=[100*h[4]/max(1,h[3]+h[4]) for h in hs];A['dead']+=sum(h[6] or 0 for h in hs)
for k in sorted(agg,key=str):
    print('##',k,'fights',N[k],'min %.1f'%M[k])
    for sp,A in sorted(agg[k].items(),key=lambda x:-sum(x[1]['pc']))[:16]:
        print('  %-18s %8d hits/min %5.1f waves/min %5.2f struck %.1f raw k %s taken%%max %s absorbed%% %s dead %d'%(NAMES.get(sp,sp),sp,A['h']/M[k],A['w']/M[k],A['st']/A['w'],q(A['raw']),q(A['pc']),q(A['ab']),A['dead']))
