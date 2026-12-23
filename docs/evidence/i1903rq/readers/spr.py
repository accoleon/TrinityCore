import ev
for k in ('rgaa','rgab','rgac','rgad','rgba','rgbb','rgbc','rgbd'):
    print(k)
    for t,s,n,by,x,y,z,p in ev.rows(k,"payload like '%Sprint%' or payload like '%:2983,%' or payload like '%\"Shadowstep\"%' or payload like '%:36554,%'",-5,60):
        if s[:3]=='Sub' and 'damage' not in n: print(f"  {t:6.1f} {n} ({x:.0f},{y:.0f}) {str({a:b for a,b in p.items() if a not in ('instance','run')})[:230]}")
