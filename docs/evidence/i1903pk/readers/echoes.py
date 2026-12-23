"""Nalorakk's Echoes in the recorded keys, from Server.log (scripts.nalorakk): drops, hits, charges, slashes. Writes JSON for replay."""
import re, subprocess, json, collections, math, statistics as st, sys
LOG='/home/accoleon/wowmidnight-runtime/evidence/i1903no/Server.log.zst'
OUT='/home/accoleon/wowmidnight-runtime/scratch/i1903pk-echoes.json'
P={}
def g(i): return P.setdefault(i,dict(mauls=[],drops=[],hits=[],slash=[],fury=[],stops=[],scream=[],cycle=[],zul=[],charges=[],vanish=[],engaged=[]))
num=r'(-?[\d.]+)'
for l in subprocess.run(['zstdcat',LOG],capture_output=True,text=True).stdout.splitlines():
    m=re.match(r'\w+ ?\[(\d+)\] i(\d+) (.*)',l)
    if not m: continue
    t,i,s=int(m[1]),int(m[2]),m[3]
    if 'engaged by' in s and s.startswith('Nalorakk'): g(i)['engaged'].append(t)
    a=re.match(r'Nalorakk: Echoing Maul marks (\d) of (\d) players \(victim (\w+) spared (\d)\): (.*)',s)
    if a: g(i)['mauls'].append(dict(t=t,victim=a[3],marks=[(n,float(x),float(y)) for n,x,y in re.findall(r'(\w+) \('+num+', '+num+r'\)',a[5])])); continue
    a=re.match(r'Nalorakk: Echoing Maul mark expires on (\w+) at \('+num+', '+num+r'\): nearest other player (\w+) at '+num+r' yd, (\d+) within 8 yd.*(Creature\S+)',s)
    if a: g(i)['drops'].append((t,a[1],float(a[2]),float(a[3]),float(a[5]),a[7])); continue
    a=re.match(r'Echoing Maul 1242887 by (Nalorakk|Echo of Nalorakk) at \('+num+', '+num+r'\) hits (\d+): ?(.*)',s)
    if a: g(i)['hits'].append((t,a[1],float(a[2]),float(a[3]),int(a[4]),a[5])); continue
    a=re.match(r'Echo of Nalorakk (\S+): Spectral Slash \d+ on (\w+) at '+num,s)
    if a: g(i)['slash'].append((t,a[1],a[2],float(a[3]))); continue
    a=re.match(r'Echo of Nalorakk (\S+): Echoing Fury \d+ on (\w+)',s)
    if a: g(i)['stops'].append((t,a[1],a[2])); continue
    if 'Demoralizing Scream' in s and 'reached' in s: g(i)['scream'].append(t); continue
    a=re.match(r'Nalorakk: Echo of Nalorakk (\S+) activated (\d+) of (\d+) at .* from \('+num+', '+num+r'\) '+num+r' yd fury (\d)',s)
    if a: g(i)['charges'].append((t,a[1],int(a[2]),int(a[3]),float(a[4]),float(a[5]),float(a[6]),int(a[7]))); continue
    a=re.match(r"Nalorakk: Fury of the War God \d+ at 100 energy, Zul'jarra \S+ at \("+num+', '+num,s)
    if a: g(i)['fury'].append((t,float(a[1]),float(a[2]))); continue
    a=re.match(r"Nalorakk: Zul'jarra leaps behind (\w+) to \("+num+', '+num,s)
    if a: g(i)['zul'].append((t,a[1],float(a[2]),float(a[3]))); continue
    a=re.match(r'Echo of Nalorakk (\S+) vanishes',s)
    if a: g(i)['vanish'].append((t,a[1])); continue
    if 'Mythic cycle step' in s: g(i)['cycle'].append((t,s))
json.dump(P,open(OUT,'w'))
if __name__=='__main__':
    for i,p in sorted(P.items()):
        if not p['mauls']: continue
        print('instance',i,'mauls',len(p['mauls']),'drops',len(p['drops']),'fury',len(p['fury']),'stops',len(p['stops']),collections.Counter(x[2] for x in p['stops']),'scream',len(p['scream']),'slash',len(p['slash']),'hits of other members',sum(h[4]-1 for h in p['hits'] if h[1]=='Nalorakk'),'by echoes',sum(h[4] for h in p['hits'] if h[1]!='Nalorakk'))
        print('  drops',[(round((d[0]-p['mauls'][0]['t'])/1000),d[1][:3],d[2],d[3],d[4]) for d in p['drops']])
        print('  zul',[(round((d[0]-p['mauls'][0]['t'])/1000),d[2],d[3]) for d in p['zul']],'fury',[(round((d[0]-p['mauls'][0]['t'])/1000),d[1],d[2]) for d in p['fury']])
