import geo,pickle,time
t=time.time(); x,y=5945,-12071.5
L=geo.layers(x,y); print(L)
start=min(L,key=lambda l:abs(l[0]-139.2)); s=(start[2],start[3]); seen={s}; st=[s]
# isle box
lo=geo.M.world_to_recast((4000,-13700,0)); hi=geo.M.world_to_recast((7500,-9500,0))
while st:
    (tx,ty),i=st.pop(); tile=geo.mm.tile(tx,ty)
    if not tile: continue
    for ox,oy,j in geo.mm._neighbours(tile,i):
        k=((ox,oy),j)
        if k in seen: continue
        t2=geo.mm.tile(ox,oy); r=t2.ref
        if r.bmax[0]<min(lo[0],hi[0]) or r.bmin[0]>max(lo[0],hi[0]) or r.bmax[2]<min(lo[2],hi[2]) or r.bmin[2]>max(lo[2],hi[2]): continue
        
        if t2.polys[j][2] in (8,):
            continue
        seen.add(k); st.append(k)
pickle.dump(seen,open('dry.pkl','wb')); print(len(seen),time.time()-t)
for p in [(4896,-11462),(5815.43,-12165.2),(6000,-10925),(6732.03,-11985.48),(5053,-11116),(5194.79,-12517.69),(6184,-12863),(4662,-11709),(6569.5,-12839.5),(4603,-11909)]:
    print(p,geo.terrain(*p),[(round(l[0],1),l[1],((l[2],l[3]) in seen)) for l in geo.layers(*p)])
