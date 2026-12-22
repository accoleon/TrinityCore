import glob,gzip,json,re,pickle
from multiprocessing import Pool
C="/home/accoleon/wowmidnight-runtime/cache/warcraftlogs"
def one(f):
    out=[]
    s=gzip.open(f,"rt").read()
    if '"heal"' not in s and '"damage"' not in s: return out
    m=re.search(r'code: ?\\?"(\w+)',s[:6000])
    if not m: return out
    c=m.group(1)
    def w(o):
        if isinstance(o,dict):
            if o.get("type") in("heal","damage") and o.get("abilityGameID") in (61295,1064,77472,5221,106785,22568,391401):
                out.append((c,o.get("fight"),o["timestamp"],o["sourceID"],o.get("targetID"),o["abilityGameID"],o["type"],o.get("amount"),o.get("absorbed",0),o.get("overheal",0),o.get("unmitigatedAmount"),o.get("hitType"),bool(o.get("tick")),o.get("buffs"))); return
            for v in o.values(): w(v)
        elif isinstance(o,list):
            for v in o: w(v)
    w(json.loads(s)["data"]); return out
if __name__=='__main__':
    with Pool(10) as p: L=sorted({x for l in p.imap_unordered(one,glob.glob(C+"/*.json.gz"),64) for x in l},key=str)
    pickle.dump(L,open('/tmp/fg/hits.pkl','wb'))
    import collections; print(len(L),collections.Counter((x[5],x[6],x[12]) for x in L), [x for x in L if x[5]==61295][:3])
