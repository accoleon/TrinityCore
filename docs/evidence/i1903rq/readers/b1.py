import ev,sys
for k in ('rgaa','rgab','rgac','rgad','rgba','rgbb','rgbc','rgbd'):
    print('==',k)
    for t,sp,n,by,x,y,z,p in ev.rows(k,"feature='boon' or (type='order' and payload like '%\"kind\":\"boon\"%')"):
        p={a:b for a,b in p.items() if a not in('instance','run','party','boss','use_type','use_entry','aura','bot','map','instance_id')}
        print(f"{t:7.1f} {sp[:5]:5} {n} {by} ({x:.0f},{y:.0f}) {str(p)[:330]}")
