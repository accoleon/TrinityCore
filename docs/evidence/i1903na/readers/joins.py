"""joins.py PICKLES [-v]: every creature with a spawn row that joined a fight without being in its pack: the last party damage on it before it joined (or the first after), who stood within its reach, what followed."""
import sys,os,math,pickle,collections as C
SUMM={'Starvation Effigy','Fractured Shivercore','Magma Totem','Sentinel of Winter','Loa Speaker Nanea','The Hoardmonger','Nalorakk','Grizzled Warbringer'}
for f in sorted(os.listdir(sys.argv[1])):
    P=pickle.load(open(f'{sys.argv[1]}/{f}','rb')); ev=P['ev']; mem=P['mem']
    pos=C.defaultdict(list)
    for t,g,ft,ty,d,x,y in ev:
        if g in mem and x is not None: pos[g].append((t,x,y))
    def at(g,t):
        b=None
        for q in pos[g]:
            if q[0]>t+.05: break
            b=q
        return b
    deaths=[(e[0],mem.get(e[1])) for e in ev if e[2]=='death' and e[3] in('died','death')]
    # one line per creature
    for t,g,ft,ty,d,x,y in ev:
        if (ft,ty)!=('pull','engaged') or d['in_pack'] or d['name'] in SUMM: continue
        q=d['guid']; cx,cy=d['x'],d['y']
        dmg=[(e[0],mem.get(e[1]),e[4].get('spell'),e[4].get('kind') or e[3],e[4].get('amount')) for e in ev if e[2]=='damage' and e[3] in('done','white','pet_white') and e[4].get('target_guid')==q and t-6<=e[0]<=t+15][:4]
        tk=next(((e[0],mem.get(e[1]),e[4].get('spell')) for e in ev if e[2]=='damage' and e[3]=='taken' and e[4].get('source_guid')==q and e[0]>=t-6),None)
        dist=sorted((round(math.dist((cx,cy),p[1:])),mem[h],round(t-p[0],1)) for h in mem if (p:=at(h,t)))
        kill=next((e[0] for e in ev if e[2]=='damage' and e[3]=='done' and e[4].get('target_guid')==q and e[4].get('killed') and e[0]>=t),None)
        dth=[(round(a-t),w) for a,w in deaths if t<=a<=(kill or t+120)+3]
        others=[e[4]['name'][:12] for e in ev if e[2]=='pull' and e[3]=='engaged' and abs(e[0]-t)<4 and e[4]['guid']!=q]
        print(P['s'],P['lv'],round(t,1),d['name'],d['spawn_id'],'victim',d['victim'][:4],(round(cx),round(cy)),'\n   dist',dist,'\n   dmg',[(round(a-t,1),*b) for a,*b in dmg],'hit',tk and (round(tk[0]-t,1),*tk[1:]),'killed',kill and round(kill-t),'deaths',dth,'with',others)
