"""The lust schedule (BotLustSchedule, the server's own code through ./replay) over every party of the archives.

A second is offered to the rule when the haste is ready and the party's pack stands: no gather is being drawn, and 70 percent
of the creatures engaged were struck in the last 3 s or 8 s passed since the last one engaged. The pulls ahead come from
the guide's route less the creatures engaged or killed so far; the party's damage, area exponent and size from its last
capacity decision; forced pulls from its last forecast; creature health from the reference log at the same key."""
import subprocess,json,collections,sys,math,bisect
from parties import build
from route import load
HP={241816:24.4e6,241808:31.2e6,241813:27.2e6,241814:24.4e6,241809:6.5e6,245855:40.7e6,245567:3.5e6,250478:27.2e6,241872:29.9e6,241874:23.4e6,241911:24.4e6,241869:54.3e6,241876:25.8e6,244100:178e6,246404:183e6,245145:25.8e6,244889:65e6,245139:24.4e6,245190:21.7e6,241812:198e6,245146:46.2e6,245143:27.2e6,245752:24.4e6}
CARRY=1; LEN=40
class Rule:
    def __init__(s): s.p=subprocess.Popen(['/tmp/ed/replay'],stdin=subprocess.PIPE,stdout=subprocess.PIPE,text=True)
    def ask(s,ready,d1,a,taken,free,now,pulls,elapsed=0,start=-1):
        s.p.stdin.write(f"{ready} {d1} {a} {taken} {free} {elapsed} {start} | {int(now[0])} {int(now[1])} {int(now[2])} {','.join('%.0f'%h for h in now[3])} | "+';'.join(f"{n}:{g}:{w:.0f}:{int(b)}:{int(f)}:{int(m)}:{','.join('%.0f'%h for h in hs)}" for n,g,w,b,f,m,hs in pulls)+'\n'); s.p.stdin.flush()
        f=s.p.stdout.readline().split(); return dict(cast=f[0]=='1',worth=float(f[1]),castw=float(f[2]),holdw=float(f[3]),next=int(f[4]),nextin=float(f[5]),nextw=float(f[6]),potion=f[7]=='1',sec=float(f[8]),left=float(f[9]),pace=float(f[10]),ahead=f[11:])
PULLS,NAMED=load(); SP={s:p['n'] for p in PULLS for s in p['spawns']}
SPAWN_HP=26e6
def ahead(done_spawns,entry_of,forced,bosses_dead):
    out=[];carried=[]
    for p in PULLS:
        if p['boss']:
            if p['n'] in bosses_dead: carried=[]; continue
            out.append((p['n'],0,100,True,False,False,[HP[p['n']]]+carried)); carried=[]; continue
        hs=[HP.get(entry_of.get(s),SPAWN_HP) for s in p['spawns'] if s not in done_spawns]
        if not hs: continue
        if p['into']: carried+=hs; continue
        out.append((p['n'],p['chain'],40,False,p['n'] in forced,p['n'] in NAMED,hs))
    return out
class PartyRec:
    def __init__(s,o):
        s.o=o; s.eng={}
        for t,g,e,sp in o['eng']: s.eng.setdefault(g,(t,e,sp))
        s.kill={g:t for t,g,e,sp in o['kills']}
        s.d=o['dmg']; s.dt=[x[0] for x in s.d]
        # a creature is out of the fight once nothing strikes it for 12 s after its last strike (a reset or its death)
        s.last={}
        for t,g,e,a,k in s.d: s.last[g]=t; s.eng.setdefault(g,(t,e,0))
        s.gather=[];b=None
        for t,j in o['chain']:
            if j['result']=='begin': b=t
            elif j['result'] in('stand','gathered','wipe') and b is not None: s.gather.append((b,t)); b=None
        s.taken=collections.defaultdict(float)
        s.cum=[0]
        for x in s.d: s.cum.append(s.cum[-1]+x[3])
    def dealt(s,a,b): return s.cum[bisect.bisect(s.dt,b)]-s.cum[bisect.bisect_left(s.dt,a)]
    def struck(s,a,b):
        return {(x[1]) for x in s.d[bisect.bisect_left(s.dt,a):bisect.bisect(s.dt,b)] if x[2] in HP}
    def alive(s,t): return [g for g,(a,e,sp) in s.eng.items() if e in HP and a<=t<min(s.kill.get(g,1e9),s.last.get(g,a)+.5)]
    def model(s,t):
        d1,a,taken,forced_now,cr=722e3,.6,0,False,0
        for x,j in s.o['cap']:
            if x>t: break
            if j['result']=='decide':
                d1,a=j['d1'],j['aoe_exp']; forced_now=j['forced']; ch=j['chosen']; taken=0 if ch>=j['ceiling'] or j['forced'] else ch
            elif j['result']=='outcome': forced_now=False
        f=set()
        for x,j in s.o['aheads']:
            if x>t: break
            f={int(y.split(':')[0]) for y in j['forced_pulls'].split()}
        return d1,a,taken,forced_now,f
    def fights(s):
        out=[]
        for t in sorted({int(x) for x in s.dt}):
            if out and t-out[-1][1]<=6: out[-1][1]=t
            else: out.append([t,t])
        return [f for f in out if f[1]-f[0]>=8]
def run(rec,rule,trace=None,lusts=None):
    """The seconds the rule casts at, from the key start to the archive's end; the trace of each fight's first answer."""
    end=max(rec.dt) if rec.dt else 0; casts=[]; ready=0; start=-1; held=0; prev=0; t0=0
    hit=collections.defaultdict(float); i=0
    for t in range(1,int(end)+1):
        while i<len(rec.d) and rec.d[i][0]<=t: hit[rec.d[i][1]]+=rec.d[i][3]; i+=1
        if t<ready: continue
        al=rec.alive(t)
        if not al: continue
        if t-prev>6: held=0
        prev=t
        if any(a<=t<b for a,b in rec.gather): continue
        st=rec.struck(t-3,t)
        newest=max(rec.eng[g][0] for g in al)
        if len([g for g in al if g in st])<.7*len(al) and t-newest<8: continue
        d1,a,taken,forced,fset=rec.model(t)
        seen={sp for g,(x,e,sp) in rec.eng.items() if x<=t}; ent={}
        boss=any(rec.eng[g][1] in(241812,244100,246404) for g in al)
        named=any(SP.get(rec.eng[g][2]) in NAMED for g in al)
        hs=[max(.02,1-hit[g]/HP[rec.eng[g][1]])*HP[rec.eng[g][1]] for g in al]
        r=rule.ask(0,d1,a,taken,-1,(boss,forced,named,hs),ahead(seen,ent,fset,set()),t-t0,start)
        if start<0: start=r['left']+r['sec']; t0=t
        if held and r['worth']<held*1.2: continue
        if trace is not None: trace.append((t,len(al),r,taken,forced))
        held=0 if r['cast'] else max(held,r['worth'])
        if r['cast']: casts.append((t+3,len(al),r)); ready=t+3+600
    return casts
