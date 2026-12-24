import json,gzip,re,sys
from pathlib import Path
C=Path('/home/accoleon/wowmidnight-runtime/cache/wowhead/npc')
def listview(h,key):
    m=re.search(r"new Listview\(\{template: '\w+', id: '%s'"%key,h)
    if not m: return []
    j=re.search(r"data: ?",h[m.start():]); s=h[m.start()+j.end():]
    # tolerate unquoted keys / single-quoted strings outside JSON
    try: return json.JSONDecoder().raw_decode(s)[0]
    except ValueError: pass
    d=0;ins=None;e=0
    for e,ch in enumerate(s):
        if ins:
            if ch==ins and s[e-1]!='\\': ins=None
        elif ch in '"\'' : ins=ch
        elif ch in '[{': d+=1
        elif ch in ']}':
            d-=1
            if d==0: break
    t=s[:e+1]; t=re.sub(r"'(\{[^']*\})'",r'"\1"',t); t=re.sub(r'([{,])([A-Za-z_]\w*):',r'\1"\2":',t)
    try: return json.loads(t)
    except ValueError as x: return [{'bad':str(x)}]
def page(i):
    p=C/('%d.html.gz'%i)
    if not p.exists(): return None
    h=gzip.decompress(p.read_bytes()).decode('utf8','replace')
    if len(h)<5000: return None
    m=re.search(r'g_mapperData\s*=\s*',h); mp={}
    if m:
        try: mp=json.JSONDecoder().raw_decode(h,m.end())[0]
        except ValueError: pass
    fl=[]
    if isinstance(mp,dict):
        for a,es in mp.items():
            for e in (es if isinstance(es,list) else es.values()): fl.append((int(a),e.get('uiMapId'),e.get('count'),[tuple(c[:2]) for c in e.get('coords',[])]))
    return dict(map=fl,ab=listview(h,'abilities'),drops=listview(h,'drops'),skin=listview(h,'skinning'),html=h)
if __name__=='__main__':
    from collections import Counter
    L=[n for n in json.load(open('npcs.json')) if n['id']>=235000 and -1 in (n.get('react') or [])]
    maps=Counter(); miss=0
    for n in sorted(L,key=lambda n:n['id']):
        p=page(n['id'])
        if not p: miss+=1; continue
        for a,u,c,co in p['map']: maps[(a,u)]+=len(co)
        print(n['id'],n['displayName'],'c%s'%n.get('classification'),[(a,u,c,len(co)) for a,u,c,co in p['map']],'ab',[(x.get('id'),x.get('name')) for x in p['ab']][:8],'drops',len(p['drops']),[x.get('bad') for x in p['drops'][:1] if 'bad' in x])
    print(maps,'missing',miss)
