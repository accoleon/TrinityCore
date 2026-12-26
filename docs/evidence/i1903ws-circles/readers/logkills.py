"""logkills.py: seconds from the first to the last cast of the two bosses in the stored logs."""
from logbase import *
import statistics as S
R={}
for run in RUNS:
    try: L=Log(run)
    except Exception: continue
    for npc,boss in ((241812,'The Hoardmonger'),(244100,'Sentinel of Winter')):
        T=[L.t(e) for e in L.ev('Casts','Enemies',None,None) if L.ent(e.get('sourceID'))==npc]
        if T: R.setdefault(boss,[]).append(round(max(T)-min(T)))
for b,v in R.items(): print(b,len(v),'logs, median',S.median(v),'range',min(v),max(v))
