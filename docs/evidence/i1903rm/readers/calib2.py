import pickle,math,re,collections as C
O=pickle.load(open('slim.pkl','rb')); H=lambda p:-math.log1p(-min(p,.995))
ROWS=[]
for (s,k),o in O.items():
    lv=o['lv']; mem=o['mem']; G=o['G']; lim=3300 if lv==24 else 2700
    dec=[(t,d) for t,g,y,d,x,z in o['pull'] if y=='capacity' and d.get('result')=='decide' and t<lim]
    died=[(t,mem[g]) for t,g,y,d in o['death'] if y=='died' and g in mem]; boss=[(a,b or 9e9,n) for n,a,b,*_ in o['enc']]
    # creature-alive intervals of real creatures (from first blow to death); fights: gaps under 6 s joined
    iv=sorted((a,b) for a,b in G.values() if b-a>0.5)
    f=[]
    for a,b in iv:
        if f and a<=f[-1][1]+6: f[-1][1]=max(f[-1][1],b)
        else: f.append([a,b])
    o['fights']=f
    for i,(t,d) in enumerate(dec):
        tn=dec[i+1][0] if i+1<len(dec) else 9e9
        # the fight that holds the first creature engaged after the choice (within 40 s)
        eng=sorted(a for a,b in G.values() if a>=t-1)
        first=eng[0] if eng and eng[0]-t<45 else t
        cur=[x for x in f if x[0]<=first+.1 and x[1]>=first]
        fe=cur[0][1] if cur else t
        b0=min([a for a,b,n in boss if a<min(tn,fe) and b>t] or [9e9]); z=min(tn,fe,b0)
        dd=[x for x in died if t<=x[0]<=z+1 and x[0]<b0]
        mp={r:int(p)/100 for nm,r,_,_,p in re.findall(r'(\w+):(\w):([^:]*):([^:]*):(\d+)%',d['members']) if r in 'th'}
        dl=sum(H(int(p)/100) for nm,r,_,_,p in re.findall(r'(\w+):(\w):([^:]*):([^:]*):(\d+)%',d['members']) if r=='d')
        h={}
        for x in o['taken']:
            if x[0]>t: break
            if x[8] is not None and x[9]: h[mem[x[1]]]=(x[0],x[8]/x[9])
        alive=sum(1 for a,b in G.values() if a<t-.5 and b>t)
        ROWS.append(dict(s=s,k=k,lv=lv,t=t,d=d,chance=d['proj_death_chance'],beside=d['beside'],alive=alive,chosen=d['chosen'],forced=d['forced'],kill=d['proj_kill_s'],next=tn,end=fe,z=z,died=dd,cut=z-t,first=first,tank=mp.get('t',0),heal=mp.get('h',0),deal=1-math.exp(-dl),hp={m:v if t-tt<12 else 1. for m,(tt,v) in h.items()},overl=tn<fe,boss=b0<min(tn,fe)))
pickle.dump(ROWS,open('rows2.pkl','wb')); pickle.dump(O,open('slim.pkl','wb'),-1)
part=lambda r,p:1-math.exp(-H(p)*min(1,r['cut']/max(r['kill'],1)))
if __name__=='__main__':
    for lv in(20,24):
        q=[r for r in ROWS if r['lv']==lv and r['cut']>3]
        print(f'+{lv}: decisions {len(q)}, with a boss begun in them {sum(r["boss"] for r in q)}')
        for a,b in((0,.05),(.05,.10),(.10,.15),(.15,.20),(.20,.26),(.26,1.01)):
            u=[r for r in q if a<=r['chance']<b]
            if u: print(f"   {a:.2f}-{b:.2f} n {len(u):3} projected {sum(r['chance'] for r in u)/len(u):.3f}, for the time fought {sum(part(r,r['chance']) for r in u)/len(u):.3f}; a member died {sum(1 for r in u if r['died'])/len(u):.3f} ({sum(1 for r in u if r['died'])}); three and more died {sum(1 for r in u if len(r['died'])>=3)}; expected {sum(part(r,r['chance']) for r in u):.1f}")
        f1=C.Counter(('t' if r['died'][0][1]=='Blood' else 'h' if r['died'][0][1]=='Holy' else 'd') for r in q if r['died'])
        print('   by member: expected t %.1f h %.1f d %.1f'%tuple(sum(part(r,r[x]) for r in q) for x in('tank','heal','deal')),'first deaths',dict(f1),'tank died at all',sum(any(m=='Blood' for t,m in r['died']) for r in q))
    def split(name,f):
        print('--',name)
        for lv in(20,24):
            g=C.defaultdict(list)
            for r in ROWS:
                if r['lv']==lv and r['cut']>3: g[f(r)].append(r)
            for v in sorted(g,key=str):
                u=g[v]; print(f"   +{lv} {v}: n {len(u)} expected {sum(part(r,r['chance']) for r in u):.1f} observed {sum(1 for r in u if r['died'])} (three and more {sum(1 for r in u if len(r['died'])>=3)}) tank expected {sum(part(r,r['tank']) for r in u):.1f} died {sum(any(m=='Blood' for t,m in r['died']) for r in u)}")
    split('forced',lambda r:r['forced'])
    split('beside',lambda r:'0' if not r['beside'] else '1-3' if r['beside']<4 else '4-8' if r['beside']<9 else '9+')
    split('all creatures',lambda r:(lambda n:'a 1-5' if n<6 else 'b 6-11' if n<12 else 'c 12-15' if n<16 else 'd 16+')(r['beside']+r['chosen']))
    split('tank health',lambda r:'<60' if r['hp'].get('Blood',1)<.6 else '60-85' if r['hp'].get('Blood',1)<.85 else '85+')
    split('least health',lambda r:'<60' if min(r['hp'].values(),default=1)<.6 else '60-85' if min(r['hp'].values(),default=1)<.85 else '85+')
    split('group cooldowns ready',lambda r:round(r['d']['group_ready'],1))
    split('burst ready',lambda r:round(r['d']['burst_ready'],1))
    split('pull 27',lambda r:'27' in [x.split('.')[0] for x in r['d']['route_pulls'].split(',')])
