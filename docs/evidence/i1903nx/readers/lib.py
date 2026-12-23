import sys
sys.dont_write_bytecode=True
sys.path.insert(0,'/home/accoleon/wowmidnight/stacks/active/i1903nx/tree/docs/evidence/i1903mw/readers')
import abil,collections as C,statistics as S
mpc=abil.mpc
def ref(rid='26968381'):
    rid,r,end=next(abil.refs([rid])); return r,end
