"""healer's Astral Shift times from the aura rows; the healer's loss at each bellow with and without it"""
import pickle
from lib import *
def run():
    out=[]
    for db in('r10.sqlite','r11.sqlite'):
        for c,R,i,a,b,res,nm,k0 in pulls(db):
            K=[g for g,n in nm.items() if n[0].startswith('Kuko')][0]
            q=[(t-a)/1000 for t,g,ty,d in ev(c,R,nm,a-15000,b,"payload like '%108271%' and type in('cast','cast_verified','cast_unverified','aura','pressed','used','fired')") if g==K and d.get('spell')==108271 and d.get('what','applied') in('applied','apply')]
            u=[]
            for t in sorted(q):
                if not u or t-u[-1]>20: u.append(t)
            out.append(u)
    return out
if __name__=='__main__':
    A=run(); pickle.dump(A,open('ast.pkl','wb')); G=pickle.load(open('hoard.pkl','rb'))
    for g,a in zip(G,A): print(g['name'],'astral',[round(x,1) for x in a],'loss % in the bellow',[('A' if any(x<=h<=x+12.2 for x in a) else '')+str(round(sum(x[1] for x in g['lossid']['Kuko'] if x[2] in(1234681,1235125) and h-.5<=x[0]<=h+3.5)/11460)) for h,_ in g['phit'] if h<g['n']])
    c=dbs('r11.sqlite') if 'dbs' in globals() else None
else: AST=pickle.load(open('ast.pkl','rb'))
