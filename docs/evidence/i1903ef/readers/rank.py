"""The deaths the full replay of i1903dy leaves (66), each missing state put right on its own and in turn, on every non-tank member. Best
cases: the state is right from the first tick, no healing is counted. `reach`: only the members the healer (alive, within 40 yd, casting) could reach."""
import pickle,collections,cursesim as C
S={(z['set'],z['run'],z['party'],z['g'],z['t0']):z for z in C.S}
def reach(z): return (z['dist'] or 0)<=40 and any(-6.9<=c[0]<0 for c in z['casts'])
src=open('replay.py').read()
src=src.replace("S=0; lowest=1;","S,om=FIX(k,x); S*=M; VS=S; lowest=1;").replace("hit=p['health_removed']+p['overkill']","hit=(p['health_removed']+p['overkill'])*(om if p['spell']!=1238725 else 1); S+=(p['health_removed']+p['overkill'])*(1-om) if p['spell']!=1238725 else 0; VS+=(p['health_removed'])*(1-om) if p['spell']!=1238725 else 0").replace("S=max(0,min(S,(p['max_hp'] or M)-p['hp']))if not p['killed'] else S","S=max(VS,min(S,(p['max_hp'] or M)+VS-p['hp'])) if not p['killed'] else S").replace("h=min(p['max_hp'] or M,","h=min((p['max_hp'] or M)+VS,")
def fix(what):
    def f(k,x):
        z=S[(k[0],k[1],k[2],x['g'],x['t0'])]; s=C.stacks(z['m1']); add=0; om=1
        if s:
            st=s[0] if 'curse' not in what else 0
            if 'curse2' in what: st=min(1,s[0])
            now=(1-.15*s[0])*(1 if s[1] else .909); want=(1-.15*st)*(1 if s[1] or 'vigor' in what or ('vigorR' in what and reach(z)) else .909)
            add+=max(0,want-now)
        if 'health' in what and z['h1'] is not None and z['m1']: add+=max(0,z['m1']-z['h1'])
        if 'other' in what: om=0
        return add,om
    return f
def run(*w):
    out=[]
    for a in((0,0,0),(1,1,1)):
        ns={'__name__':'x','FIX':fix(w)}; exec(src,ns); out.append(ns['run'](lambda k:True,*a)[2])
    return out
print(f"{'state put right':58} deaths left of 119: alone | with the three answers of i1903dy")
for lab,w in(('none',()),('Ancestral Vigor on every member',('vigor',)),('Ancestral Vigor on the members the healer could reach',('vigorR',)),('full health at the first tick',('health',)),('no other damage in the 5 s',('other',)),('at most one Insatiable Hunger stack',('curse2',)),('no Insatiable Hunger',('curse',)),('no Insatiable Hunger, Vigor',('curse','vigor')),('no Insatiable Hunger, Vigor, full health',('curse','vigor','health')),('all of them, no other damage',('curse','vigor','health','other'))):
    a,b=run(*w); print(f'{lab:58} {a:4} | {b:4}')
L=[z for z in S.values() if z['logged'] and not z['saved']]
print('of the 66: healer farther than 40 yd or casting nothing in the 6.9 s before',sum(not reach(z) for z in L))
