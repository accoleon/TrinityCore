import pickle,sys
sys.path[:0]=['/home/accoleon/wowmidnight/tools/mplus-compare','/home/accoleon/wowmidnight/tools/mplus-run','/home/accoleon/wowmidnight/tools/lib']
import importlib.machinery,importlib.util
def load(name,path):
    l=importlib.machinery.SourceFileLoader(name,path); m=importlib.util.module_from_spec(importlib.util.spec_from_loader(name,l)); sys.modules[name]=m; l.exec_module(m); return m
MC=load('mplus_compare','/home/accoleon/wowmidnight/tools/mplus-compare/mplus-compare')
import timeline,byplace
timeline.MC=MC; byplace.MC=MC
L=timeline.read_log(sys.argv[1],'/home/accoleon/wowmidnight/tools/mplus-run/dungeons/den-of-nalorakk.toml',str(MC.runtime_root()/'cache/warcraftlogs'))
a,b=float(sys.argv[2]),float(sys.argv[3]); lead=float(sys.argv[4]) if len(sys.argv)>4 else 0
for g,m in L['members'].items():
    print('##',m['spec'],m['role'])
    out=[]
    for t,s,tg,_ in L['raw'].get(g,[]):
        if a<=t<b: out.append((t,L['names'].get(s,s)))
    if m['role'] in('tank','healer'): print('  '+' '.join(f'{t-lead:.0f}:{n}' for t,n in out))
    else:
        from collections import Counter
        print('  ',Counter(n for _,n in out).most_common(14))
    if m['role']=='tank':
        p=None
        for q in L['track'][g]:
            if a<=q[0]<b and (p is None or q[0]-p>=5): print(f"   {q[0]-lead:.0f} ({q[1]:.0f},{q[2]:.0f}) {q[3] and round(q[3])}%",end=''); p=q[0]
        print()
