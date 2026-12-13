import json,re,sys,os,urllib.request,concurrent.futures as cf,hashlib
items=open(sys.argv[1]).read().split('\n')
cache=sys.argv[2]; os.makedirs(cache,exist_ok=True)
NAMES={'Critical Strike':32,'Haste':36,'Mastery':49,'Versatility':40,'Stamina':7,'Avoidance':63,'Leech':62,'Speed':61,'Indestructible':64}
def fetch(q):
    p=os.path.join(cache,hashlib.md5(q.encode()).hexdigest()+'.json')
    if not os.path.exists(p):
        req=urllib.request.Request('https://nether.wowhead.com/tooltip/item/'+q,headers={'User-Agent':'Mozilla/5.0'})
        open(p,'wb').write(urllib.request.urlopen(req,timeout=30).read())
    return json.load(open(p))
rows=[];cur=None
for l in items:
    m=re.match(r'(\S+) level 90',l)
    if m: cur=m.group(1); continue
    m=re.match(r'\s+item slot (\d+) (\d+) ilvl (\d+) .*bonus ([\d/]*) \|(.*)',l)
    if m and cur:
        st={}
        for a,b in re.findall(r' (\d+)=(-?\d+)\(',m.group(5)):
            st[int(a)]=st.get(int(a),0)+int(b)
        rows.append((cur,int(m.group(1)),m.group(2),int(m.group(3)),m.group(4),st))
def job(r):
    cur,slot,iid,il,bon,st=r
    q=iid+('?bonus='+bon.replace('/',':') if bon else '')
    try: d=fetch(q)
    except Exception as e: return r,None,str(e)
    t=re.sub(r'<[^>]*>',' ',d.get('tooltip',''));t=re.sub(r'\s+',' ',t)
    m=re.search(r'Item Level (\d+)',t)
    wh={}
    for v,n in re.findall(r'\+\s?([\d,]+) (Critical Strike|Haste|Mastery|Versatility|Stamina|Avoidance|Leech|Speed|Indestructible)',t):
        wh[NAMES[n]]=wh.get(NAMES[n],0)+int(v.replace(',',''))
    prim=re.findall(r'\+\s?([\d,]+) (?:\[[^\]]*\]|Strength|Agility|Intellect)',t)
    wh['P']=sum(int(x.replace(',','')) for x in prim)
    return r,(int(m.group(1)) if m else None,wh),t
with cf.ThreadPoolExecutor(6) as ex:
    res=list(ex.map(job,rows))
bad=0
for r,w,t in res:
    cur,slot,iid,il,bon,st=r
    if w is None: print('ERR',cur,iid,t); continue
    wil,wh=w
    ours={k:v for k,v in st.items() if k in (32,36,49,40,7,61,62,63,64)}
    ours['P']=sum(v for k,v in st.items() if k in (3,4,5,71,72,73,74))
    crafted='crafted' if re.search(r'(24|25)=',' '.join(f'{k}=' for k in st)) else ''
    ok = wil==il and all(abs(ours.get(k,0)-wh.get(k,0))<=1 for k in set(ours)|set(wh))
    if not ok:
        bad+=1
        print(f"DIFF {cur} slot {slot} {iid} bonus {bon} ilvl ours {il} wh {wil} | ours {ours} | wowhead {wh}")
print('items',len(res),'diff',bad)
