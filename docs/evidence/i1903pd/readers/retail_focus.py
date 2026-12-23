import json,collections as C
W='/home/accoleon/wowmidnight-runtime/evidence/i1903-tempo/work/j/'
for r in '22980036 26019547 26582959 26968381 26976463 27177711 27217303 27263458 27596246 27681167 27700909'.split():
    o=json.load(open(W+r+'.json')); sq=next(u for u in o['units'] if u['entry']==250478); a,b=sq['first'],sq['death']; d=C.Counter(); al={}
    for t,w,s,e,k,am in o['done']:
        if a<=t<=b: d[e]+=am; al.setdefault(k,e)
    tot=sum(d.values()); n=sum(1 for u in o['units'] if not u['summon'] and u['first']<b-5 and (u['death'] or 1e9)>a+5)
    dead=[round(x[0]-a) for x in o['died'] if a-15<=x[0]<=b+120]
    hero=[round(c[0]-a) for c in o['casts'] if c[2] in(2825,32182,80353) and a-60<c[0]<b+60]
    print(r,'+%d squall %.0fM in %.0f s, party %.1fM/s, share %.0f%% with %d living (even %.0f%%), next %s; deaths of members after s %s'%(o['level'],d[250478]/1e6,b-a,tot/(b-a)/1e6,100*d[250478]/tot,n,100/n,{k:round(100*v/tot) for k,v in d.most_common(4) if k!=250478},dead))
