"""refspread.py: over the logged +22 to +25 runs, the named target of every single-target cast of a damage dealer while a Spirit of Hunger
and one of its Starvation Effigies stand: shares by specialization, who strikes an effigy, when, for how long, and changes of target a minute."""
import sys,os,json,glob,importlib.machinery,importlib.util,collections as C,statistics as S
from pathlib import Path
ROOT=Path('/home/accoleon/wowmidnight'); sys.path[:0]=[str(ROOT/'tools/lib'),str(ROOT/'dev-tools/wowdb2')]
l=importlib.machinery.SourceFileLoader('mpc',str(ROOT/'tools/mplus-compare/mplus-compare')); s=importlib.util.spec_from_loader('mpc',l); mpc=importlib.util.module_from_spec(s); l.exec_module(mpc)
ST={'Mortal Strike','Overpower','Execute','Slam','Colossus Smash','Rend','Eviscerate','Backstab','Shadowstrike','Rupture','Secret Technique',"Goremaw's Bite",'Gloomblade',
 'Lightning Bolt','Chain Lightning','Lava Burst','Earth Shock','Elemental Blast','Flame Shock','Tempest','Lava Beam'}
NM={'Spirit of Hunger':'Spirit','Starvation Effigy':'Effigy','Earthwhisper Tender':'Tender'}
R=ROOT/'.claude/worktrees/mplus-refs-den/docs/reference/mplus/den-of-nalorakk'
cache=mpc.WclCache(mpc.runtime_root()/'cache'/'warcraftlogs')
share=C.defaultdict(C.Counter); inE=C.defaultdict(C.Counter); sw=C.defaultdict(lambda:[0,0.0]); visits=C.defaultdict(list); eff=[]; vis_long=C.defaultdict(list)
for f in sorted(R.glob('*.json')):
    d=json.load(open(f))
    if not 18<=(d.get('mythic_level') or 0)<=25 or d['wcl'].get('status')!='matched': continue
    try:
        r=mpc.resolve_ref(f"{d['wcl']['report']}#{d['wcl']['fight']}",cache); pl=r.players(); end=r.fs(r.end_ms) if r.end_ms else 2400
        act,ab=r.master(); dm=mpc.ref_player_damage(r,0,end); casts=mpc.ref_player_casts(r,0,end)
    except (mpc.Fail,OSError) as e: print('skip',f.stem,d['mythic_level'],str(e)[:90]); continue
    life={}
    for v in dm.values():
        for x in v:
            a=life.setdefault(x[5],[x[0],x[0],0]); a[0]=min(a[0],x[0]); a[1]=max(a[1],x[0]); a[2]+=x[2]
    nm=lambda k: act.get(int(k.split('.')[0]),{}).get('name')
    sp=[(v[0],v[1]) for k,v in life.items() if nm(k)=='Spirit of Hunger' and v[2]>2e5]
    ef={k:v for k,v in life.items() if nm(k)=='Starvation Effigy' and v[2]>2e5}
    specs=[p['spec'] for p in pl.values() if p['role']=='damage' or p['role'] not in('tank','healer')]
    print(f.stem,'+%d'%d['mythic_level'],'spirits',len(sp),'effigies',len(ef),specs)
    for a,p in pl.items():
        rows=[]
        for t,sid,tg,e in casts.get(a,[]):
            if ab.get(sid) in ST and tg is not None and act.get(tg,{}).get('type')!='Player':
                rows.append((t,f"{tg}.{e.get('targetInstance',0)}",NM.get(act.get(tg,{}).get('name'),'other')))
        sc=p['spec']
        for lo,hi in sp:
            w=[x for x in rows if lo<=x[0]<=hi]
            if len(w)<4: continue
            for x in w: share[sc][x[2]]+=1
            sw[sc][0]+=sum(1 for x,y in zip(w,w[1:]) if x[1]!=y[1]); sw[sc][1]+=w[-1][0]-w[0][0]
        for k,(lo,hi,_) in ef.items():
            if not any(x<=lo<=y for x,y in sp): continue
            w=[x for x in rows if lo-1<=x[0]<=hi]
            if not w: continue
            for x in w: inE[sc][x[2] if x[2]!='Effigy' or x[1]==k else 'Effigy2']+=1
            # visits: maximal runs of casts on it
            run=None; vs=[]
            for x in w:
                if x[1]==k: run=[x[0],x[0],1] if run is None else [run[0],x[0],run[2]+1]
                elif run: vs.append((*run,'left')); run=None
            if run: vs.append((*run,'end'))
            visits[sc].append((len(vs),[ (a0-lo,b0-a0,n,h) for a0,b0,n,h in vs],hi-lo))
print('\nshare of single-target casts while a Spirit lives, changes of target a minute')
for s_,c in sorted(share.items(),key=lambda x:-sum(x[1].values())):
    t=sum(c.values()); print(f"{s_:24} n {t:4} "+' '.join(f'{k} {100*v/t:.0f}%' for k,v in c.most_common()),'| changes/min %.1f'%(60*sw[s_][0]/max(1,sw[s_][1])))
print('\nwhile an effigy stands: share of casts; effigies struck; visits per struck effigy; first cast on it after its first hit; casts and seconds a visit; left before its last hit')
for s_,c in sorted(inE.items(),key=lambda x:-sum(x[1].values())):
    t=sum(c.values()); v=visits[s_]; st=[x for x in v if x[0]]; al=[y for x in st for y in x[1]]
    print(f"{s_:24} n {t:4} effigy {100*c['Effigy']/t:3.0f}% struck {len(st)}/{len(v)}",'visits/struck %.2f first +%.1f casts/visit med %.0f sec med %.1f left alive %d/%d'%(sum(x[0] for x in st)/len(st),S.median(x[1][0][0] for x in st),S.median(y[2] for y in al),S.median(y[1] for y in al),sum(y[3]=='left' for y in al),len(al)) if st else '')
