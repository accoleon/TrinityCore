"""conc.py: the reference Arms' Slam/Heroic Strike hits: does Concussive Slam 1300660 also strike the slammed creature"""
import sys; sys.argv=['x','4']
src=open('refcrit4.py').read().split('who=')[0]
exec(src)
D=[(t,e['abilityGameID'],(e.get('targetID'),e.get('targetInstance'))) for t,e in E if e['type']=='damage' and e.get('sourceID')==4]
Z=C.Counter()
for t,s,g in D:
    if s in(1464,1269383):
        w=[x for u,q,x in D if q==1300660 and abs(u-t)<.25]; Z[s,'waves on the slammed creature' if g in w else 'only on others' if w else 'no wave']+=1
print(Z)
