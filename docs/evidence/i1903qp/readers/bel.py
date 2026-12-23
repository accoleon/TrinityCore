from plan import *
import json
def bellows(p):
    out=[]; last=-99
    for x in p['ev']:
        t,n,fe,ty,d=x
        if (fe,ty)==('damage','taken') and d.get('spell') in BEL and d.get('kind')!='periodic':
            if t-last>3: out.append([]); 
            last=t; out[-1].append(x)
    return out
if __name__=='__main__':
    for p in P[:3]:
        for b in bellows(p):
            for x in b:
                d=x[4]; print(p['id'],round(x[0],2),role(x[1]),{k:v for k,v in d.items() if k not in('source','source_guid','source_entry','school','kind','outcome','resisted','staggered','own_absorbed','blocked')})
