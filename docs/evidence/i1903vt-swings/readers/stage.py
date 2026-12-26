"""stage.py ROUND KIND OUT: seven parties of route log-22980036 (letters a to g) and seven of blood (h to n) at +21. KIND snow: as the keys stood when The Hoardmonger
died (i1903ur's parties); sentinel: one gather before Sentinel of Winter (log-22980036: i1903ux's parties, pulls up to 34 dead, cooldowns the median its keys had left as
pull 35 was chosen; blood: i1903tu's parties)."""
import re, sys, sqlite3, json, statistics as st, collections
A='/home/accoleon/wowmidnight/stacks/active/'; rnd,kind,out=sys.argv[1:4]
def blocks(p):
    s=open(p).read(); i=s.index('\nbot ')+1; e=[m.end() for m in re.finditer(r'^party .*\n(?:[ ]+.*\n?)+',s,re.M)]; r=[]
    for x in e: r.append(s[i:x].strip('\n')+'\n'); i=x
    return r
def rename(b,l):
    n=sorted({m[1] for m in re.finditer(r'^bot (\w+)',b,re.M)},key=len,reverse=True)
    suf=len(re.search(r'(ur|tu|u|va|ts)?[a-z]$',n[0])[0])
    for x in n:
        base=re.sub(r'(ur|u)[a-n]$','',x); b=re.sub(rf'\b{x}\b',base+rnd+l,b)
    return b
if kind=='snow':
    B=blocks(A+'i1903ur/tree/docs/evidence/i1903ur-snowfield/set.stage'); L=B[10:14]; P=[L[i%4] for i in range(7)]+B[:7]
else:
    X=blocks(A+'i1903ux/tree/docs/evidence/i1903ux-reach/set.stage')[:7]
    c=sqlite3.connect('file:/home/accoleon/wowmidnight-runtime/i1903vt-work/a/ux.sqlite?mode=ro',uri=True); D=collections.defaultdict(list); n=0
    for kid,s in c.execute('select id,started_ms from keystone_run').fetchall():
        m=dict(c.execute('select guid,name from keystone_member where keystone_run=?',(kid,))); tk=[g for g in m if m[g].startswith('Morvi')][0]
        at=[t for t,p in c.execute("select t,payload from event_row where guid=? and feature='controller' and type='order' and t>? order by t",(tk,s)) if '"route_pull":35' in p]
        if not at: continue
        n+=1
        for g,nm in m.items():
            last={}
            for t,p in c.execute("select t,payload from event_row where guid=? and feature='cooldown' and type='cast' and t between ? and ?",(g,s,at[0])):
                p=json.loads(p)
                if p['cooldown_ms']>=45000: last[p['spell']]=(t+p['cooldown_ms']-at[0])/1000
            for sp,v in last.items(): D[nm[:-2],sp].append(max(0,v))
    cd={k:round(st.median(v+[0]*(n-len(v)))) for k,v in D.items()}; P=[]
    for b in X:
        h=re.search(r'^party (\S+)\n',b,re.M); b=re.sub(r'^  cooldown .*\n','',b,flags=re.M).rstrip('\n')+'\n  cleared 3207\n  pulls_done 34\n'
        P.append(b+''.join(f'  cooldown {x} {sp} {v}\n' for x in h[1].split(',') for (y,sp),v in sorted(cd.items()) if x[:-2]==y and v>0))
    P+=[b for b in blocks(A+'i1903ts/tree/docs/evidence/i1903tu-sentinel/set.stage') if 'keystone_route blood' in b and 'pulls_done 28' in b]
    print('blood parties before the boss',len(P)-7)
    while len(P)<14: P.append(P[len(P)-5])
open(out,'w').write(f'# {kind}: seven parties of route log-22980036 and seven of blood at +21 (readers/stage.py).\n\n'+'\n'.join(rename(b,l) for b,l in zip(P[:14],'abcdefghijklmn')))
