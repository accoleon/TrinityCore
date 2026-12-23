import pickle,os,json,collections as C
for S in ('po','no'):
    print("==",S)
    for f in sorted(os.listdir(S)):
        P=pickle.load(open(f'{S}/{f}','rb'));m=P['mem']
        A=[(s,d) for s,g,ff,y,d,x,z in P['ev'] if (ff,y)==('pull','add')]
        W=[round(s) for s,g,ff,y,d,x,z in P['ev'] if (ff,y)==('wipe','wipe')]
        D=[s for s,g,ff,y,d,x,z in P['ev'] if (ff,y)==('death','died') and g in m]
        AH=[(round(s,1),d['spell'],d['spawn_id']) for s,g,ff,y,d,x,z in P['ev'] if (ff,y)==('pull','area_hit')]
        print(f[:2],P['lv'],P['route'],'wipes',W,'deaths',len(D),'area_hit',AH)
        g=[]
        for s,d in A:
            if d['spawn_id']==0: continue
            if g and s-g[-1][0]<1.5: g[-1][1].append(d)
            else: g.append((s,[d]))
        for s,ds in g:
            dd=sum(1 for t in D if s<=t<=s+30)
            print(f"   {s:7.1f} n={len(ds)} d30={dd}",'; '.join(f"{d['name']}:{d['spawn_id']} {d['link']} tank{d['tank_yd']:.0f} mem{d['nearest_member_yd']:.0f} pack{d['pack_yd']:.0f} @{d['x']:.0f},{d['y']:.0f} {d['victim'][:4]}" for d in ds)[:700])
        n0=C.Counter(d['name'] for s,d in A if d['spawn_id']==0); print('   summons',dict(n0))
