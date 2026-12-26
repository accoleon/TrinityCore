"""ourang.py ARCHIVE...: the angle healer-boss-tank at Hearty Bellow in our keys"""
import sys,sqlite3,json,math,statistics as S,collections
A=collections.defaultdict(list)
for a in sys.argv[1:]:
    c=sqlite3.connect(a); m={g:(k,s) for k,g,s in c.execute('select keystone_run,guid,spec from keystone_member')}
    w=collections.defaultdict(dict)
    for t,g,p in c.execute("select t,guid,payload from event_row where feature='knockback' and type='started' and payload like '%\"spell\":1235125,%'"):
        p=json.loads(p); w[m[g][0],t//3000][m[g][1]]=p
    for v in w.values():
        if 65 not in v: continue
        h=v[65]; o=(h['origin_x'],h['origin_y'])
        for s,p in v.items():
            if s==65: continue
            u=math.atan2(p['from_y']-o[1],p['from_x']-o[0])-math.atan2(h['from_y']-o[1],h['from_x']-o[0]); A[s].append(abs((math.degrees(u)+180)%360-180))
for s,v in A.items(): print(s,len(v),[round(x) for x in S.quantiles(v,n=10)])
