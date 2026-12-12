import sys, math, json
sys.argv=[sys.argv[0]]
exec(open("/tmp/i1763rd/radial.py").read().split("for x, y in")[0])
WZ=521.871
well=m.anchor((WELL[0],WELL[1],WZ),tolerance=5)
P=[(149.18,-49.46),(196.58,-74.79),(214.59,-75.27),(222.53,-75.34),(247.14,-63.02),
   (148.96,49.45),(198.34,70.81),(213.49,70.81),(219.17,69.98),(244.62,60.48),(141.88,43.80)]
angs=[(math.degrees(math.atan2(y-WELL[1],x-WELL[0]))%360,f"outer sarcophagus ({x:.2f}, {y:.2f})") for x,y in P]
angs+= [(float(a),"ledge end (reconstructed)") for a in sys.argv_extra] if False else []
extra=[float(a) for a in open('/tmp/i1763rd/extra.txt').read().split()]
angs+=[(a,"ledge end, reconstructed") for a in extra]
rows=[]
for a,label in sorted(angs):
    ux,uy=-math.cos(math.radians(a)),-math.sin(math.radians(a))  # inward
    # find lip from r=80 inward
    lip=None; floor=None
    r=80.0
    while r>45:
        px,py=WELL[0]+r*math.cos(math.radians(a)),WELL[1]+r*math.sin(math.radians(a))
        L=layers(px,py); hi=[z for z in L if 527<z<532]; lo=[z for z in L if z<527]
        if hi and floor is None: lip=(px,py,hi[0],r)
        if lo and lip and floor is None: floor=(px,py,lo[0],r); break
        r-=0.25
    if not lip or not floor: print(f"{a:6.1f} {label}: lip {lip} floor {floor} SKIP"); continue
    ax,ay=lip[0]+math.cos(math.radians(a))*0.5,lip[1]+math.sin(math.radians(a))*0.5
    az=[z for z in layers(ax,ay) if z>527]
    if not az: ax,ay,az=lip[0],lip[1],[lip[2]]
    az=az[0]; A=m.anchor((ax,ay,az),tolerance=1.0)
    ok=None
    for k in [x*0.5 for x in range(0,14)]:
        bx,by=floor[0]+ux*k,floor[1]+uy*k
        bz=[z for z in layers(bx,by) if z<527]
        if not bz: continue
        B=m.anchor((bx,by,bz[0]),tolerance=1.0)
        if B and m.find_path(B,well)[0]=="NORMAL": ok=(bx,by,bz[0]); break
    if not ok: print(f"{a:6.1f} {label}: no floor B reaching the well"); continue
    print(f"{a:6.1f} {label}: A=({ax:.2f},{ay:.2f},{az:.2f}) r={lip[3]:.1f}  B=({ok[0]:.2f},{ok[1]:.2f},{ok[2]:.2f}) drop {az-ok[2]:.1f} horiz {math.hypot(ax-ok[0],ay-ok[1]):.1f}")
    rows.append(dict(angle=round(a,1),label=label,A=[round(ax,2),round(ay,2),round(az,2)],B=[round(ok[0],2),round(ok[1],2),round(ok[2],2)]))
json.dump(rows,open('/tmp/i1763rd/links.json','w'),indent=1)
