import pickle,sys,os,collections as C
sys.path.insert(0,'/tmp/qw/x/r')
D={'qr':'/home/accoleon/wowmidnight-runtime/evidence/i1903qr/work/p','qf':'/tmp/qw/qf/p'}
KEYS=[(s,k) for s in D for k in('aa','ab','ac','ad','ba','bb','bc','bd')]
def load(s,k): return pickle.load(open(f'{D[s]}/{k}.pkl','rb'))
