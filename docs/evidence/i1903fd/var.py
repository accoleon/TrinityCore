from sim import *
import sys
import os
def table(sets,V,show=True):
    L=load(sets); print(sets,len(L),'tanks, logged deaths',sum(len(r['deaths']) for r in L)); out={}
    for n,kw in V:
        D=[];nf=0
        for r in L:
            d,low,f,tot=run(r,**kw); nf+=f; D+=[(r,x) for x in d]
        c=collections.Counter()
        for r,x in D:
            ms=r['P']['t0']+x['t']*1000; b=any(e[4]<=ms<=(e[5] or 1<<62) for e in r['P']['enc'])
            m=sum(v for k,v in x['cause'].items() if 'enraged' in k)/max(1,sum(x['cause'].values()))
            c['enraged Matriarch' if m>=.3 else 'boss' if b else 'trash']+=1
        out[n]=D; print(f"{n:58s} deaths {len(D):4d} in {nf} fights | {dict(c)}",flush=True)
    return L,out
H=100e3
V=[('merged rules, logged brews, curse as logged',dict(casts='log',heal=H,nocurse=False,leech=.6)),
('  curse at one stack (i1903em)',dict(casts='log',heal=H,leech=.6)),
('  no healer, curse at one stack',dict(casts='log',heal=0,leech=.6)),
('rotation rules for the brews',dict(casts='rules',heal=H,leech=.6)),
('  + Soothe (10 s)',dict(casts='rules',heal=H,leech=.6,soothe=((10.,1),))),
('  + Soothe and Shiv (10 s, 30 s)',dict(casts='rules',heal=H,leech=.6,soothe=((10.,1),(30.,1)))),
('  + healing potion',dict(casts='rules',heal=H,leech=.6,soothe=((10.,1),(30.,1)),potion=True)),
('logged brews + Soothe and Shiv',dict(casts='log',heal=H,leech=.6,soothe=((10.,1),(30.,1))))]
if __name__=='__main__':
    for s in ([['dd','df','dg','dn'],['dj']] if len(sys.argv)<2 else [sys.argv[1:]]): table(s,V)
