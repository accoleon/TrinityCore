import importlib.machinery, importlib.util, sys
ROOT="/home/accoleon/wowmidnight"
loader = importlib.machinery.SourceFileLoader("stage_library", ROOT+"/tools/stage-library/stage-library")
s_ = importlib.util.spec_from_loader("stage_library", loader); sl = importlib.util.module_from_spec(s_); sys.modules["stage_library"]=sl; loader.exec_module(sl)
T=sl.Talents(sl.DB2_DIR); tab=T._table
defn={r.id:r.get("TraitDefinitionID") for r in tab("TraitNodeEntry").records}
dspell={r.id:(r.get("SpellID"),r.get("OverridesSpellID"),r.get("OverrideName") if hasattr(r,'get') else '') for r in tab("TraitDefinition").records}
names={r.id:r.get("Name") for r in tab("SpellName").records}
def nm(e):
    s=dspell.get(defn.get(e),(0,0,''))
    return "%s %s%s"%(s[0],names.get(s[0],'?'), (" (overrides %s)"%s[1]) if s[1] else "")
def run(sid,old,new):
    a=T.decode(old,sid)["nodes"]; b=T.decode(new,sid)["nodes"]
    print("== spec",sid,"hero old",T.decode(old,sid)["hero_subtree"],"new",T.decode(new,sid)["hero_subtree"])
    for n in sorted(set(a)|set(b)):
        if a.get(n)!=b.get(n):
            sub=T.node[n][2]
            print(" node %6d sub%-4s old: %-55s new: %s"%(n,sub, (nm(a[n][0])+" r%d"%a[n][1]) if n in a else "-", (nm(b[n][0])+" r%d"%b[n][1]) if n in b else "-"))
    if len(sys.argv)>1:
      print(" -- new hero nodes")
      for n,(e,r) in b.items():
        if T.node[n][2]: print("   ",n,nm(e),r)
run(265,'CkQAAAAAAAAAAAAAAAAAAAAAAwMzMzoZhhZmZmlBAAYmZZ2mZmlxAAjllBGwAmhtADbDAAAzAAAYmhZmxgZYmZmZGDmZmZAAzAD','CkQAAAAAAAAAAAAAAAAAAAAAAwMmZGNbMMzMzsMAAAzMLzyMzsMGAwCMwsY0YGAzCYZAAAYGAAYmBzMjxsZmhZGzMjBzMzAAMDMA')
run(269,'C0QAAAAAAAAAAAAAAAAAAAAAAMzYAMGbzMz2MAAAAAAAAAAAALDzEmxywAmxwMzMDz2wMMLzEAwiZ2mZGzMzMAA2AgZZWamZmFAMwMDAswAGwA','C0QAAAAAAAAAAAAAAAAAAAAAAMzYM2GGsMzMbzAAAAAAAAAAAAsMMaGzwwALzYYmZmhZbYGmFTAALmZbmZMmZGAALmllZZMBAAMGAzAMWGAzMzmLA')
