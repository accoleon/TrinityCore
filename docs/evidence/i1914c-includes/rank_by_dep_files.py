#!/usr/bin/env python3
"""rank.py <build> <tree> : bot headers by (translation units that read them) x (commits that changed them)"""
import os,re,subprocess,sys,collections
B,T=sys.argv[1:3]
def parse(p):
    s=open(p).read().replace('\\\n',' ')
    s=s.split(':',1)[1]
    return {os.path.normpath(x) for x in s.split()}
deps={}
for r,_,f in os.walk(B+'/src/server'):
    for n in f:
        if n.endswith('.d'): deps[os.path.join(r,n)]=parse(os.path.join(r,n))
objs={k:v for k,v in deps.items() if k.endswith('.o.d')}
pch={k:v for k,v in deps.items() if 'cmake_pch' in k}
src=next(x for v in objs.values() for x in v if '/src/server/game/' in x).split('/src/server/')[0]
users=collections.defaultdict(set)
for k,v in objs.items():
    full=set(v)
    for x in v:
        if x.endswith('.pch'):
            for pk,pv in pch.items():
                if pk.endswith(x.split('/build/')[-1]+'.d') : full|=pv
    for x in full:
        if x.startswith(src): users[x[len(src)+1:]].add(k)
log=subprocess.run(['git','-C',T,'log','-200','--no-merges','--name-only','--format=@%h','bots'],capture_output=True,text=True).stdout
commits=[];
for l in log.splitlines():
    if l.startswith('@'): commits.append((l[1:],[]))
    elif l: commits[-1][1].append(l)
ch=collections.Counter(f for _,fs in commits for f in fs)
if __name__=='__main__':
    print('objects',len(objs),'pch',len(pch))
    print('bot headers in a pch:',[ (k,x) for k,v in pch.items() for x in v if '/Bots/' in x])
    rows=[(len(users[h]),ch[h],h) for h in users if h.startswith('src/server/') and h.endswith('.h')]
    print('%-62s %6s %7s %8s'%('header','units','changes','product'))
    for u,c,h in sorted((r for r in rows if '/Bots/' in r[2] or r[1]>=2),key=lambda r:-r[0]*r[1])[:int(sys.argv[3]) if len(sys.argv)>3 else 45]: print('%-62s %6d %7d %8d'%(h[11:],u,c,u*c))
    print('-- widest bot headers');
    for u,c,h in sorted((r for r in rows if '/Bots/' in r[2]),key=lambda r:-r[0])[:25]: print('%-62s %6d %7d %8d'%(h[11:],u,c,u*c))
    tot=[]
    for n in (50,200):
        t=[]
        for _,fs in commits[:n]:
            s=set()
            for f in fs:
                if f.startswith('src/'): s|=users.get(f,set())
            t.append(len(s))
        c=[x for x in t if x]
        print('last',n,'commits: units rebuilt mean %.1f median %d max %d; of %d that touch C++ mean %.1f'%(sum(t)/len(t),sorted(t)[len(t)//2],max(t),len(c),sum(c)/max(1,len(c))))
