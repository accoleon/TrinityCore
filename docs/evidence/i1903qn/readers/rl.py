import json,sys,collections as C
R=json.load(open('ref.json')); a=237.3
def tl(w,x,y):
    o=[(r[0]-a,f"HIT {r[3]} -{r[4]//1000}k abs {r[5]//1000}k hp {(r[6] or 0)//1000}/{(r[7] or 0)//1000}") for r in R['taken'] if r[1]==w and x<r[0]-a<y and r[4]+r[5]>20000]
    o+=[(r[0]-a,f"   heal {r[1]} {r[3]} +{r[4]//1000}k{' abs' if r[5] else ''}") for r in R['heal'] if r[2]==w and x<r[0]-a<y and r[4]>15000]
    o+=[(r[0]-a,f"        cast {r[1][:4]} {r[2]}") for r in R['casts'] if x<r[0]-a<y and r[1] in(w,'Holy')]
    for t,l in sorted(o): print(f"{t:7.2f} {l}")
tl(sys.argv[1],float(sys.argv[2]),float(sys.argv[3]))
