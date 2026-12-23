"""gathers per side: clusters of first blows (gap>GAP s starts another)"""
import sys; sys.path.insert(0,'/tmp/qt/docs/evidence/i1903qg/readers'); import lib, collections as C, pickle
GAP=float(sys.argv[2]) if len(sys.argv)>2 else 12
S=lib.load('/tmp/qt/w/S.pkl')
pickle.dump({k:dict(life=s.life,ent=s.ent,boss=s.boss,kill=s.kill,fight=s.fight,n=s.n,alive={i:len(v) for i,v in s.alive.items()}) for k,s in S.items()},open('/tmp/qt/w/lite.pkl','wb'))
