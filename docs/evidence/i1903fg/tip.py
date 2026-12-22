import sys; sys.path.insert(0,'/home/accoleon/wowmidnight/dev-tools/wowdb2'); import wowdb2,pickle,os
if not os.path.exists('tip.pkl'):
    S=wowdb2.open_table('Spell'); print(S.field_names)
    M={r['SpellID']:r['DurationIndex'] for r in wowdb2.open_table('SpellMisc').by_id.values() if not r['DifficultyID']}
    pickle.dump({k:(r['Field3'],r['Field4'],M.get(k)) for k,r in S.by_id.items()},open('tip.pkl','wb'))
from candlist import *
t=pickle.load(open('tip.pkl','rb'))
if __name__=='__main__':
  for s in map(int,sys.argv[1:]):
    print('==',s,name.get(s),'opt',opt.get(s),'src',sorted(src.get(s,['-']))[:2],'inscr',s in scr,procs(s),S.get(s)); print('  D:',t.get(s,('',''))[0]); print('  A:',t.get(s,('',''))[1],'dur',t.get(s,(0,0,0))[2]); print('  E:',[(e[0],e[1],e[2],e[3],e[4],e[6],['%x'%m for m in e[8]]) for e in eff.get(s,[])])
