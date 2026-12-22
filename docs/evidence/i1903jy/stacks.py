#!/usr/bin/env python3
"""stacks.py BINARY LOG [MATCH]: the BOTPERF_STACK lines by call path, names from the binary's symbols"""
import re,subprocess,sys,bisect,collections
b,log=sys.argv[1:3]; want=sys.argv[3] if len(sys.argv)>3 else ''
S=[]
for l in subprocess.run(['nm','-C','--defined-only',b],capture_output=True,text=True).stdout.splitlines():
    p=l.split(None,2)
    if len(p)==3 and p[1] in 'tTwW': S.append((int(p[0],16),re.sub(r'\(.*','',p[2].replace('(anonymous namespace)','anon'))))
S.sort(); K=[a for a,_ in S]
def name(x):
    if x=='~': return '~'
    i=bisect.bisect_right(K,int(x,16)-1)-1
    return S[i][1]
C=collections.Counter(); ex={}
for l in dict.fromkeys(open(log,errors='replace')):
    m=re.search(r'BOTPERF_STACK (\S+(?: map=\d+)?) at_ms=(\d+) run_ms=(\d+)(.*)',l)
    if not m or want not in l: continue
    f=[]
    for x in m[4].split():
        n=name(x)
        if n!='~' or not f or f[-1]!='~': f.append(n)
        if 'Map::Update' in n or 'World::Update' in n: break
    k=m[1]+': '+' < '.join(f); C[k]+=1; ex.setdefault(k,m[2])
for k,n in C.most_common(40): print(n,ex[k],k)
