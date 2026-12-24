from common import *
# deaths from the snow on inside the 700 s window, each once, by killing ability; and those in the 30 s before a wipe row apart
def tab(sets):
    A=Counter(); W=Counter(); mins=0
    sp=mc.Spells()
    for n,rn in sets:
        for k in keys(n,rn):
            if not k.snow: continue
            lo,hi=k.lo,min(k.hi,k.lo+700000); mins+=max(0,hi-k.snow)/60000
            w=[t for t, in k.q("select t from event_row where run_id=? and instance_id=? and feature='recovery' and payload like '%\"why\":\"wipe\"%' and t between ? and ?",rn,k.inst,lo,hi+30000)]
            last={}
            for t,g,s,a in k.q("select t,guid,spell,source from damage_taken where run_id=? and instance_id=? and killed=1 and t between ? and ? order by t",rn,k.inst,k.snow,hi):
                if g not in k.members: continue
                if g in last and t-last[g]<12000: last[g]=t; continue
                last[g]=t
                try: u=k.unit(a)[1]
                except Exception: u='?'
                c=(sp.name(s) if s else 'melee')+' / '+u+(' (tank)' if k.members[g][1]=='tank' else '')
                (W if any(-30000<x-t<45000 for x in w) else A)[c]+=1
    return A,W,mins
for nm,s in (('lq11+lq12',[x for x in SETS if x[0][-4:] in('lq11','lq12')] or SETS[-2:]),('waves '+' '.join(sys.argv[1:]),[(LIVE,int(a)) for a in sys.argv[1:]])):
    A,W,m=tab(s); print('\n',nm,'%.0f min; single deaths %d, in a wipe %d'%(m,sum(A.values()),sum(W.values())))
    print('   single:',A.most_common(12)); print('   in a wipe:',W.most_common(12))
