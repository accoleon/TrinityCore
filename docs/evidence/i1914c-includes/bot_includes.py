#!/usr/bin/env python3
"""g.py <tree> [cmd ...]: include graph of the bot headers, by name."""
import os,re,subprocess,sys,collections
T=sys.argv[1]
inc=re.compile(r'^\s*#\s*include\s*"([^"]+)"',re.M)
files={}
for r,_,f in (x for d in ('/src/server',) for x in os.walk(T+d)):
    for n in f:
        if n.endswith(('.h','.cpp')): files[os.path.join(r,n)[len(T)+1:]]=None
byname=collections.defaultdict(list)
for p in files: byname[os.path.basename(p)].append(p)
direct={}
for p in files:
    d=[]
    for i in inc.findall(open(T+'/'+p,errors='replace').read()):
        c=byname.get(os.path.basename(i),[])
        c=[x for x in c if x.endswith('/'+i)] or c
        if len(c)>1: c=[x for x in c if os.path.dirname(x)==os.path.dirname(p)] or [x for x in c if '/game/' in x][:1] or c[:1]
        d+=c[:1]
    direct[p]=d
def reach(p,cut=None):
    s=set();st=[p]
    while st:
        x=st.pop()
        for y in direct[x]:
            if y not in s and (cut is None or (x,y)!=cut): s.add(y);st.append(y)
    return s
PCH=reach('src/server/game/PrecompiledHeaders/gamePCH.h')
cpps=[p for p in files if p.endswith('.cpp')]
def users():
    u=collections.defaultdict(set)
    for c in cpps:
        for h in reach(c): u[h].add(c)
        for h in PCH:
            if '/game/' in c or '/scripts/' in c: u[h].add(c)
        u[c].add(c)
    return u
def log(n=200,ref='c9d1e9124b6'):
    o=subprocess.run(['git','-C',T,'log','-%d'%n,'--no-merges','--name-only','--format=@%h',ref],capture_output=True,text=True).stdout
    c=[]
    for l in o.splitlines():
        if l.startswith('@'): c.append((l[1:],[]))
        elif l: c[-1][1].append(l)
    return c
B='src/server/game/Bots/'
if __name__=='__main__':
    U=users();C=log();ch=collections.Counter(f for _,fs in C for f in fs)
    a=sys.argv[2:]
    if not a or a[0]=='rank':
        rows=sorted(((len(U[h])*ch[h],len(U[h]),ch[h],h) for h in files if h.startswith(B) and h.endswith('.h')),reverse=True)
        for p,u,c,h in rows[:int(a[1]) if len(a)>1 else 40]: print('%-40s %4d %3d %5d'%(h[len(B):],u,c,p))
        print('sum of products',sum(r[0] for r in rows))
        for n in (50,200):
            t=[len(set().union(*[U.get(f,set()) for f in fs])) if fs else 0 for _,fs in C[:n]]
            print('last',n,'mean %.1f median %d max %d'%(sum(t)/n,sorted(t)[n//2],max(t)))
    elif a[0]=='who':
        for h in a[1:]:
            p=B+h
            print('==',h,'units',len(U[p]),'includes:',' '.join(os.path.basename(x) for x in direct[p]))
            print('  included by:',' '.join(sorted(os.path.basename(x) for x in files if p in direct[x])))
    elif a[0]=='cuts':
        # value of removing one header->header edge, summed over change-weighted headers
        base=sum(len(U[h])*ch[h] for h in files if '/Bots/' in h and h.endswith('.h'))
        res=[]
        R={c:reach(c) for c in cpps}
        for x in files:
            if not x.endswith('.h') or not ('/Bots/' in x ): continue
            for y in set(direct[x]):
                if '/Bots/' not in y: continue
                g=0
                for c in U[x]:
                    r=reach(c,(x,y))
                    g+=sum(ch[h] for h in R[c]-r)
                if g: res.append((g,os.path.basename(x),os.path.basename(y)))
        for r in sorted(res,reverse=True)[:int(a[1]) if len(a)>1 else 60]: print('%6d %s -> %s'%r)
