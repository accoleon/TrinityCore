import pickle,collections as C,json,sys,os
# compact per-key: pull-feature rows, deaths, encounter, 1 s tank/member health and damage; saved in one pickle
OUT={}
for s in('qr','qz','rg'):
    for f in sorted(os.listdir(s)):
        P=pickle.load(open(f'{s}/{f}','rb')); mem=P['mem']
        o=dict(s=P['s'],lv=P['lv'],mem=mem,enc=P['enc'],pull=[],death=[],first={},last={},dead={},hp=C.defaultdict(dict),taken=[],ent={},ddone=[],heal=[],types=C.Counter(),cd=[])
        for t,g,ft,y,d,x,z in P['ev']:
            o['types'][ft,y]+=1
            if ft=='pull': o['pull'].append((t,g,y,d,x,z))
            elif ft=='death': o['death'].append((t,g,y,d))
            elif ft=='damage' and y=='done' and d.get('target_guid'):
                k=d['target_guid']; o['first'].setdefault(k,t); o['last'][k]=t; o['ent'][k]=d.get('target_entry')
                if d.get('killed'): o['dead'][k]=t
                o['ddone'].append((t,g,k,d['amount'],d.get('spell')))
            elif ft=='damage' and y=='taken' and g in mem:
                o['taken'].append((t,g,str(d.get('source_guid')),d.get('source_entry'),d.get('spell'),d.get('health_removed') or 0,d.get('damage') or 0,d.get('absorbed') or 0,d.get('hp'),d.get('max_hp'),d.get('kind')))
            elif ft=='heal' and y=='done': o['heal'].append((t,g,d.get('target'),d.get('spell'),d.get('amount'),d.get('effective')))
            elif ft in('cooldown','cast','spell','interrupt','kick','defensive','external'): o['cd'].append((t,g,ft,y,d))
        OUT[s,P['s']]=o; print(s,f,len(o['pull']),len(o['taken']),flush=True)
pickle.dump(OUT,open('slim.pkl','wb'),-1)
for k,v in OUT['rg','ba']['types'].most_common(90): print(k,v)
P=pickle.load(open('rg/ba.pkl','rb')); seen=set()
for e in P['ev']:
    if (e[2],e[3]) not in seen and e[2] in('damage','heal','death','cooldown','interrupt','defensive','external','timeline','metrics','mitigation','kick'):
        seen.add((e[2],e[3])); print(e[2],e[3],json.dumps(e[4])[:700])
