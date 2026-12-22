"""Healer deaths of the whole runs under each Astral Shift rule set, both played by the same proxy: recorded deaths that stay + new deaths where a logged Astral Shift is no longer up. fix.pkl: swings that landed inside 1 s after the tank's Provoke on their creature go to the tank."""
import whole; from whole import *
FIX=pickle.load(open('fix.pkl','rb'))
import replay
base=replay.newsize
def withfix(x):
    F=set(FIX.get(x['n'],[]))
    return lambda q,y: 0 if q['spell']==0 and q.get('_t') in F else base(q,y)
def main():
    for nm,F,sets in (('dd df dg dn','hd.pkl',SETS),('dj (held out)','hd_dj.pkl',['dj'])):
        DD=pickle.load(open(F,'rb')); K={(d['set'],d['run'],d['suf']):d for d in DD}
        for d in DD: d['L']=[a for a,q in d['as_']]; d['cur']=shifts(d,True); d['gated']=shifts(d,False)
        X=load(sets); o={x['n']:order(x) for x in X}
        for x in X: x['d']=K[(x['s'],x['P']['run'],x['P']['suf'])]
        print('==',nm,len(X),'recorded deaths, first',sum(v=='first' for v in o.values()))
        for pol in ('L','cur','gated'):
            for pot in (0,1):
                new=0
                for d in DD:
                    for a in d['L']:
                        if any(a-1000<=t<=a+13000 for t in d['deaths']): continue
                        new+=bool(walk(d,d[pol],a,a+13000,pot)[0])
                P=(.25,.5,0) if pot else None; l=[];lf=[]
                for x in X:
                    replay.newsize=base; r=play(x,x['d'][pol],x['d']['L'],P); l+= [x['n']] if r else []
                    if nm[0:2]=='dd':
                        replay.newsize=withfix(x); r=play(x,x['d'][pol],x['d']['L'],P); lf+= [x['n']] if r else []
                    replay.newsize=base
                f=lambda l:f"{len(l)} (first {sum(o[n]=='first' for n in l)})"
                print({'L':'logged shifts','cur':'proxy, stand row','gated':'proxy, no stand row'}[pol],'+ potion' if pot else '','| recorded deaths left',f(l),'| and the taunt at once',f(lf) if lf or nm[0:2]=='dd' else 'n/a','| new',new,'| first left',[n for n in (lf or l) if o[n]=='first'],flush=True)

if __name__=='__main__': main()
