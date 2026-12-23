"""ev.py: load(): the six keys with one paladin guid each (the one with events)"""
import sys,collections as C
sys.dont_write_bytecode=True
sys.path.insert(0,'/home/accoleon/wowmidnight/stacks/active/i1903nr/tree/docs/evidence/i1903mj/readers')
import mj
def load(d='nb'):
    for P in mj.load(d):
        n=C.Counter(e[1] for e in P['ev']); P['mem']={g:v for g,v in P['mem'].items() if n[g]>1000}; P['g']=next(g for g,v in P['mem'].items() if v=='Holy'); yield P
