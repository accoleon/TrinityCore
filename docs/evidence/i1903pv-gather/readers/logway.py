import logsec as L, math
P=L.P
print('LOG in our coordinates (x=wclY, y=-wclX); distance to the tank; to the stand (4300,-5141)')
for s in range(12,48):
    r=[]
    for n in('Brew','HPal','Arc','Sub','Demo'):
        q=L.at((P[n],0),s,1.2)
        r.append('%s %s'%(n,'(%.0f,%.0f) st%.0f'%(q[2],-q[1],math.hypot(q[1]-5141,q[2]-4300)) if q else '-'))
    print(s,' | '.join(r))
