"""candidates.py: first gather of route pulls 1-8, each candidate as size:kill s/second a member ends and who, with the spike line as it is (False) and
less the healing of its 5 s (True); healing 153k and 204k. Run from this directory."""
import runpy,sys,io,contextlib
src=open('gather_sizes.py').read().split("for cap in (153e3, 204e3):")[0].replace('Path(__file__)','Path("/home/accoleon/wowmidnight/stacks/active/i1903eu/tree/docs/evidence/i1903eu/gather_sizes.py")')
exec(compile(src,'gs','exec'))
import replay
calls=[0]
orig=replay.newchoice
FOCUS="high"
from proj import *
G_,H_=241813,245855
for HEAL in (False,True):
    for comp in ([G_]*4+[H_],[G_]*4+[241814,241816,H_],[241808,241809,241809,G_,H_]):
        r=[proj.project(comp,.8e6,.61,False,12.,.35,1.1,c,{i:.25 for i in range(4)},1.4657e6,1.4657e6) for c in (153e3,204e3)]
        print(HEAL,len(comp),r)
for HEAL in (False,True):
    for cap in (153e3,204e3):
        left=[(n,tuple(u)) for n in range(1,9) for u in UN[n]]
        d=dict(d1=.8e6,aoe_exp=.61,lust=False,proj_draw_s=12.,tank_reach=.35,other_reach=1.1,scale=1.)
        print(HEAL,cap,orig(left,[0],d,cap,{i:.25 for i in range(4)},1.4657e6,45)[1])
