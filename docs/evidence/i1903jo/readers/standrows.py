"""standrows.py REF.pkl PKL..: first cast 0..60 s after second 0 of the cooldowns with rows on the stand's clock, and when the clock stopped before the correction (the gather's end)"""
import sys; sys.path.insert(0,'rd')
from common import *
W={115203:'Fortifying Brew',444995:'Surging Totem',378081:"Nature's Swiftness"}
def row(n,Q):
    o={}
    for x in sorted(Q['casts']):
        if x[2] in W and 0<=x[0]<60: o.setdefault(W[x[2]],[]).append(round(x[0]))
    for t,m,k,d in Q.get('other',[]):
        if k=='cooldown.cast' and d.get('spell') in W and -25<=t<60 and round(t) not in o.get(W[d['spell']],[]): o.setdefault(W[d['spell']],[]).append(round(t))
    e=[round(t,1) for t,m,k,d in Q.get('other',[]) if m=='tank' and k=='pull.chain' and d.get('result')in('gathered','timeout') and t>=-.1]
    print('  ',n,'gather ended',e[0] if e else '-',o)
row('ref',pickle.load(open(sys.argv[1],'rb')))
for f in sys.argv[2:]:
    print(f)
    for n,Q in pickle.load(open(f,'rb')).items(): row(n,Q)
