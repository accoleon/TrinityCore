"""Where the logged groups drop the Echoes: the bearers' positions at Nalorakk's own 1242887 hits, the Echoes' at their casts."""
import importlib.util, importlib.machinery, sys, json, math, collections, glob, statistics as st
R='/home/accoleon/wowmidnight/'
l=importlib.machinery.SourceFileLoader('mc',R+'tools/mplus-compare/mplus-compare'); s=importlib.util.spec_from_loader('mc',l); mc=importlib.util.module_from_spec(s); sys.modules['mc']=mc; l.exec_module(mc)
cache=mc.WclCache(mc.runtime_root()/'cache'/'warcraftlogs')
runs=sys.argv[1:] or [f.split('/')[-1][:-5] for f in sorted(glob.glob(R+'docs/reference/mplus/den-of-nalorakk/*.json'))]
out={}
for run in runs:
    try:
        ref=mc.resolve_ref(run,cache); act,_=ref.master()
        rec=json.load(open(R+f'docs/reference/mplus/den-of-nalorakk/{run}.json'))
        echo={a for a,v in act.items() if v.get('gameID')==247301}; boss={a for a,v in act.items() if v.get('gameID')==246404}; zul={a for a,v in act.items() if v.get('gameID')==246409}
        ev=ref.events('DamageTaken','Friendlies',check=False)
        m=[e for e in ev if e.get('abilityGameID')==1242887 and e['type']=='damage']
        pos=ref.positions()
        hits=[(ref.fs(e['timestamp']),e['sourceID'] in boss,e['targetID'],e.get('x',0)/100,e.get('y',0)/100,e.get('resourceActor')) for e in m]
        ek=[k for k in pos if int(k.split('.')[0]) in echo]
        print(run,'+%s'%rec.get('level',rec.get('key_level','?')),'maul hits',len(hits),'by boss',sum(h[1] for h in hits),'echo pos keys',len(ek),'boss pos',sum(len(pos[k]) for k in pos if int(k.split('.')[0]) in boss),'zul',sum(len(pos[k]) for k in pos if int(k.split('.')[0]) in zul), 'slash',sum(e.get('abilityGameID')==1255577 and e['type']=='damage' for e in ev),'scream',sum(e.get('abilityGameID')==1262253 for e in ev),'fury hits',sum(e.get('abilityGameID')==1243408 for e in ev))
        out[run]=dict(hits=hits,boss=[p[:4] for k in pos if int(k.split('.')[0]) in boss for p in pos[k]],echo={k:pos[k] for k in ek},fury=[(ref.fs(e['timestamp']),e['targetID'],ref.players().get(e['targetID'],{}).get('spec')) for e in ev if e.get('abilityGameID')==1243408 and e['type']=='damage'],spec={a:p['spec'] for a,p in ref.players().items()})
    except Exception as x: print(run,'-',type(x).__name__,str(x)[:120])
    except SystemExit as x: print(run,'exit',x)
json.dump(out,open('/home/accoleon/wowmidnight-runtime/scratch/i1903pk-refdrops.json','w'))
