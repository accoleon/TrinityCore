import sys,importlib.util
sys.path.insert(0,'trinitycore/contrib/bots')
s=importlib.util.spec_from_file_location('g','trinitycore/contrib/bots/gen_quest_areatrigger_spawns.py');g=importlib.util.module_from_spec(s);s.loader.exec_module(g)
m={}
for x,y in [(-380.01,-1207.67),(-338.1,-1202.4),(-378,-1200),(-380,-1230),(-360,-1210)]:
    print(x,y,'mesh',[round(v,1) for v in g.mesh_heights(m,'data/mmaps',2694,x,y) or []],'ring',[round(v,1) for v in g.ring_heights(m,'data/mmaps',2694,x,y) or []])
