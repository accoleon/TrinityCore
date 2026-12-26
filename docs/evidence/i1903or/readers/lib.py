import importlib.util,importlib.machinery,sys,json,glob
W='/home/accoleon/wowmidnight/'; sys.path[:0]=[W+'tools/lib',W+'tools/mplus-compare']
l=importlib.machinery.SourceFileLoader('mc',W+'tools/mplus-compare/mplus-compare'); s=importlib.util.spec_from_loader('mc',l); mc=importlib.util.module_from_spec(s); sys.modules['mc']=mc; l.exec_module(mc)
cache=mc.WclCache('/home/accoleon/wowmidnight-runtime/cache/warcraftlogs')
def pal():
    out=[]
    for f in sorted(glob.glob(W+'docs/reference/mplus/den-of-nalorakk/*.json')):
        j=json.load(open(f))
        if j['mythic_level']>=18 and any(p['spec']=='Holy' and p['class']=='Paladin' for p in j['roster']) and j['wcl'].get('report'): out.append(str(j['run_id']))
    return out
