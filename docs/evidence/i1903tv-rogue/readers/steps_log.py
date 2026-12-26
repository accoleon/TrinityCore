"""steps_log.py: per log, the first Goremaw's Bite, Shadow Blades, Shadow Dance and Secret Technique after the ridge's stand and The Hoardmonger's first blow."""
from stats import *
for run in RUNS:
    S=load(run)
    for t0,n in anchors(S):
        if n in('Ridge','The Hoardmonger'): print(run,n,line(S,t0)['f'])
