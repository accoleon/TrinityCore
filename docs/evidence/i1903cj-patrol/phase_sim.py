import sys; sys.path.insert(0,'.')
from phase import *
outs={'SW':[(4159,-5156),(4145,-5133),(4145,-5117),(4162,-5101),(4167,-5095)],'E':[(4237,-5191),(4198,-5175),(4182,-5150),(4182,-5130),(4182,-5105)]}
backs={'line':[(4170,-5093),(4161,-5114),(4166,-5132),(4178,-5167),(4195,-5175),(4231,-5190),(4231,-5207)],
'west':[(4170,-5093),(4153,-5101),(4145,-5110),(4143,-5125),(4150,-5143),(4163,-5160),(4178,-5168),(4195,-5175),(4231,-5190),(4231,-5207)]}
def clear(ph,out,back,sp,R,draw=4.1):
    ko=walk(out,sp); T=ko[-1][0]; kb=walk(back,sp); t=0
    end=T+draw+kb[-1][0]
    while t<=end:
        p=at(ko,t) if t<T else back[0] if t<T+draw else at(kb,t-T-draw)
        if math.dist(p,pat(ph+t))<R: return False
        t+=.5
    return True
for o in outs:
  for R in (16.5,17,17.5,18.5,19.5):
    for sps in ((9,),(7.8,9.2)):
      ws=[]
      for ph in range(0,87,2):
        w=next((d for d in range(0,88,1) if any(all(clear(ph+d,outs[o],b,s,R) for s in sps) for b in backs.values())),None)
        ws.append(w)
      ok=[w for w in ws if w is not None]
      print(o,'R',R,'speeds',sps,'free now %.2f'%(sum(w==0 for w in ok)/len(ws)),'mean wait %.0f max %s'%(sum(ok)/max(1,len(ok)),max(ok,default=None)),ws)
