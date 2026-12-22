"""spans.py: +24 first gathers of 16 creatures: the projected damage and the recorded one on the same seconds, and what the ratio to the first death is made of."""
"""per gather: the projected damage of the decision and the recorded one on the same seconds, cumulated: at 10 s steps from the first creature fighting"""
from learn import *
def curveof(f,N,gain,M,a,draw,s): 
    z=s-draw; return 0 if z<0 else f["seed"]*M*N**a*(1.3 if f["d"]["lust"] and z<40 else 1)*(1+gain*(f["d"]["burst_ready"] if z<20 else .34))/(1+gain*.34)
G=[f for f in F if f["level"]==24 and f["d"]["seq"]==1 and f["d"]["chosen"]==16 and f["deaths"] and f["o"].get("draw_s",-1)>0]
print(len(G),"first gathers of 16 at +24 with a stand and a death; M a second in the 10 s from s, median over the parties still whole")
for s in range(0,80,10):
    v=[f for f in G if f["deaths"][0][0]>=s+10]
    if len(v)<3: break
    rec=st.median(sum(x[4] for x in f["done"] if s<=x[0]<s+10)/1e7 for f in v); pro=st.median(st.mean(curveof(f,16,1.0,1.4,.6,f["d"]["proj_draw_s"],s+i) for i in range(10))/1e6 for f in v); at=st.median(st.mean(curveof(f,16,1.0,1.4,.6,f["o"]["draw_s"],s+i) for i in range(10))/1e6 for f in v)
    print(f"  {s:2d}-{s+10} s ({len(v)} parties): recorded {rec:4.1f}, projected {pro:4.1f}, projected from the recorded stand {at:4.1f}")
A=[(sum(x[4] for x in f["done"] if 0<=x[0]<f["deaths"][0][0])/1e6,f["deaths"][0][0],f["o"]["draw_s"],f) for f in G]
late=[x for x in A if x[1]>x[2]+5]
print("to the first death, parties whose first death came after the stand:",len(late)); m=lambda g:st.median(map(g,late))
print(f"  recorded mean {m(lambda x:x[0]/x[1]):.1f}M a second; the stand's projected rate 7.4M is {m(lambda x:7.4/(x[0]/x[1])):.1f} times that = the draw's share of the time {m(lambda x:x[1]/(x[1]-x[2])):.2f} (first creature to the stand {m(lambda x:x[2]):.0f} s of {m(lambda x:x[1]):.0f} s) x the stand {m(lambda x:7.4/((x[0]-sum(y[4] for y in x[3]['done'] if 0<=y[0]<x[2])/1e6)/(x[1]-x[2]))):.2f}")
print(f"  of that stand factor, the projection's own mean over the same seconds after its stand (haste 40 s, cooldowns 20 s): {m(lambda x:7.4/(st.mean(curveof(x[3],16,1.0,1.4,.6,0,i) for i in range(int(x[1]-x[2])))/1e6)):.2f}; what is left {m(lambda x:(st.mean(curveof(x[3],16,1.0,1.4,.6,0,i) for i in range(int(x[1]-x[2])))/1e6)/((x[0]-sum(y[4] for y in x[3]['done'] if 0<=y[0]<x[2])/1e6)/(x[1]-x[2]))):.2f}")
