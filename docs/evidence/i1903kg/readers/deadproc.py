"""Spells whose bound aura script has proc hooks but which have proc flags and no proc data (server's boot line): their script never runs."""
import re,glob,sys,collections
S={int(x) for x in open('/tmp/kg_nonproc.txt')}
B=collections.defaultdict(list)
for l in open('/tmp/kg_ssn.txt'):
    p=l.split('\t')
    if p[0].lstrip('-').isdigit(): B[abs(int(p[0]))].append(p[1].strip())
src={}
for f in glob.glob('src/server/scripts/**/*.cpp',recursive=True):
    t=open(f,errors='ignore').read()
    ms=list(re.finditer(r'^(?:class|struct) (\w+)[^;]*?\n\{',t,re.M))
    for i,m in enumerate(ms):
        src[m[1]]=(f,t[m.start():ms[i+1].start() if i+1<len(ms) else len(t)])
for s in sorted(S&set(B)):
    for n in B[s]:
        f,c=src.get(n,('?',''))
        if re.search(r'DoCheckProc|AfterProc|OnProc|DoCheckEffectProc|OnEffectProc|AfterEffectProc|DoPrepareProc',c): print(s,n,f.split('/')[-1],re.findall(r'(DoCheckProc|AfterProc|OnProc|DoCheckEffectProc|OnEffectProc|AfterEffectProc) \+=',c))
