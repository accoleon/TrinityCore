import re
G='/home/accoleon/wowmidnight/dungeon_guides/den-of-nalorakk.guide'
def load():
    pulls=[];chain={};named=set();boss_after={}
    pend=[]
    for l in open(G):
        l=l.split('|')[0].strip()
        m=re.match(r'pull (\d+) spawn (\S+)',l)
        if m:
            for s in m[2].split(','): chain.setdefault(int(s),int(m[1]))
        m=re.match(r'lust route (\d+)',l)
        if m: named.add(int(m[1]))
        m=re.match(r'route keystone (\d+) spawn (\S+)(?: into (\d+) keys (\d+))?',l)
        if m: pulls.append(dict(n=int(m[1]),spawns=[int(x) for x in m[2].split(',')],into=int(m[3]) if m[3] else 0,boss=0))
        m=re.match(r'kill (\d+)',l)
        if m: pulls.append(dict(n=int(m[1]),spawns=[],into=0,boss=1))
    for p in pulls:
        c=[chain.get(s,0) for s in p['spawns']]; p['chain']=max(set(c),key=c.count) if c else 0
    return pulls,named
if __name__=='__main__':
    p,n=load(); print(n); [print(x['n'],x['chain'],len(x['spawns']),x['into'],x['boss']) for x in p]
