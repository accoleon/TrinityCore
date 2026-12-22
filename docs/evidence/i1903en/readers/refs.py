import importlib.machinery,importlib.util,json,glob,re,sys
p='/home/accoleon/wowmidnight/tools/mplus-compare/mplus-compare'
sys.argv=['x']; sys.path.insert(0,'/home/accoleon/wowmidnight/tools/mplus-compare')
l=importlib.machinery.SourceFileLoader('mc',p); s=importlib.util.spec_from_loader('mc',l); mc=importlib.util.module_from_spec(s); l.exec_module(mc)
cache=mc.WclCache(mc.runtime_root()/'cache'/'warcraftlogs')
def get(sel):
    r=mc.resolve_ref(sel,cache); return r[0] if isinstance(r,tuple) else r
if __name__=='__main__':
    for f in glob.glob('/home/accoleon/wowmidnight/docs/reference/mplus/*/*.json'):
        j=json.load(open(f)); i=f.split('/')[-1][:-5]
        try:
            R=get(i); cov=R.coverage(); pl=R.players(); pos=R.positions()
            h=R.by_role('healer'); n=[len(pos.get(f'{a}.0',[])) for a in pl]
            print(f.split('/')[-2],i,R.label,j.get('mythic_level') or j.get('level'),[pl[x]['spec'] for x in h],'pos',n,{k:v for k,v in cov.items() if k[1]=='Friendlies' and k[0] in('Casts','DamageDone','DamageTaken','Healing')})
        except BaseException as e: print(f.split('/')[-2],i,'FAIL',str(e)[:120])
