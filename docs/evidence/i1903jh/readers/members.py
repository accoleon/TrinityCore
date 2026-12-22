"""members.py RUN..: a line per member and gather, from the gather's begin to 15 s after its stand: yards from the stand's tank at the begin, yards walked, seconds stood, yards from the tank at +0/+5/+10, and each
answer of the way lane: result:creature(p: patrol, s: stands; its aggro reach with the margin; +N the seconds until the party fought it, - never in the read) seconds"""
from common import *; from stands import gathers
import re
for run in sys.argv[1:]:
    for (R,s),P in load(run).items():
        ro=roles(P); G={v:g for g,v in ro.items()}; eng=C.defaultdict(list)
        for t,g,k,p,x,y in P['ev']:
            if k in('damage.done','pull.kill','damage.taken'):
                m=re.search(r'"(?:target_|source_)?spawn_id":(\d+)',p)
                if m: eng[int(m[1])].append(t)
        for i,q in enumerate(gathers(P)):
            if not q.get('S'): continue
            S=q['S']; print(f"run {run} {s} gather {i} rp {q.get('rp')} begin {(q['b']-P['T0'])//1000} stand {(S-P['T0'])//1000}")
            for m in('heal','feral','arms','rogue'):
                g=G[m]; tr=[at(P,g,t) for t in range(q['b'],S+15000,500)]; tr=[z for z in tr if z]
                if len(tr)<2: continue
                walk=sum(d2(a,b) for a,b in zip(tr,tr[1:])); stood=sum(d2(a,b)<0.5 for a,b in zip(tr,tr[1:]))/2
                W=[]; op=None
                for t,h,k,p,x,y in P['ev']:
                    if h!=g or k!='way.round' or not q['b']-2000<=t<=S+15000: continue
                    d=json.loads(p)
                    if op: W.append((*op[:-1],(t-op[-1])/1000)); op=None
                    if d['result'] in('hold','back','round','trail','walked'):
                        e=[u for u in eng.get(d['spawn_id'],()) if u>=t]
                        op=(d['result'],d['spawn_id'],'p' if d['patrol'] else 's',round(d['radius_yd'],1),'+%d'%((e[0]-t)//1000) if e else '-',t)
                A=C.OrderedDict()
                for r,sp,pt,rad,en,sec in W: A.setdefault((r,sp),[pt,rad,en,0]); A[r,sp][3]+=sec
                T=G['tank']; f=lambda dt: d2(at(P,g,S+dt),at(P,T,S+dt))
                print(f"   {m:5s} from {d2(at(P,g,q['b']),at(P,T,S)):4.0f} yd, walked {walk:4.0f}, stood {stood:4.1f} s, tank yd {f(0):.0f}/{f(5000):.0f}/{f(10000):.0f}",' '.join(f"{r}:{sp}({v[0]} {v[1]} {v[2]}) {v[3]:.1f}s" for (r,sp),v in A.items()))
