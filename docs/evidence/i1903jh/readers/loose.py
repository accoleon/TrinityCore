"""loose.py RUN..: per gather of the first 1100 s: every hit a member that is not the tank took from a creature from begin to stand +5 s (melee and spells aimed), grouped by member; and the creature: was it drawn in this gather, how long before, the tank's yards then."""
from common import *
from stands import gathers
for run in sys.argv[1:]:
    D=load(run); tot=C.Counter(); dead=0; allh=[]
    for (R,s),P in D.items():
        ro=roles(P); G={v:g for g,v in ro.items()}
        eng={}
        for q in gathers(P): q['eng']={}
        Q=gathers(P)
        rows=[(t,g,k,json.loads(p)) for t,g,k,p,x,y in P['ev'] if k in('damage.taken','pull.engaged','death.died')]
        for i,q in enumerate(Q):
            b,S=q['b'],q['S']; e={}
            for t,g,k,d in rows:
                if k=='pull.engaged' and b-3000<=t<=S+6000: e.setdefault(d['guid'],t)
            per=C.defaultdict(list)
            for t,g,k,d in rows:
                if k=='damage.taken' and g!=G['tank'] and b<=t<=S+5000 and d.get('source_entry') and not (d.get('spell') or d.get('spell_id')):
                    per[g].append((t,100*d['health_removed']/d['max_hp'],d.get('source_guid'),d['source_entry']))
            for g,h in per.items():
                died=any(k=='death.died' and gg==g and b<=t<=S+12000 for t,gg,k,d in rows)
                f=h[0]; pct=sum(x[1] for x in h)
                if pct<20 and not died: continue
                src=C.Counter(x[3] for x in h); ed=[ (f[0]-e[x[2]])/1000 for x in h if x[2] in e]
                print(run,s,i,'rp',q['rp'],'stand+%.1f'%((f[0]-S)/1000),ro[g],'%.0f%%'%pct,dict(src),'tank yd %.0f'%d2(at(P,g,f[0]),at(P,G['tank'],f[0])),'drawn %s s before'%(round(min(ed),1) if ed else '-'),'in combat before gather' if any(x[2] not in e for x in h) else '','DIED' if died else '')
                tot[ro[g]]+=pct; dead+=died
    print(run,'totals % health',{k:round(v) for k,v in tot.items()},'deaths',dead)
