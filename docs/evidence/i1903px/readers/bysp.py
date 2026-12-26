import re,collections,statistics as st,sys
def rows(fn):
    out=[];key=''
    for l in open(fn):
        if l.startswith('==='): key=' '.join(l.split()[1:7]); continue
        if l.startswith('--'): w=l.split()[1]; continue
        m=re.match(r'^\s+(\S+)\s+(?:(tank|healer|dps)\s+)?hp\s+(-?\d+) .*?hits? (.*?)\s+low\s+(-?\d+)',l)
        if m:
            h=re.findall(r'(\d+)\+(\d+)a',m[4])
            if h: out.append((key+' @'+w,m[1],int(m[3]),int(h[0][0]),int(h[0][1]),int(m[5]),'DEAD' in l))
    return out
ids={'62':'Mage-Arcane','71':'Warrior-Arms','261':'Rogue-Subtlety','65':'Paladin-Holy','264':'Shaman-Restoration','257':'Priest-Holy','104':'Druid-Guardian','268':'Monk-Brewmaster','266':'Warlock-Demonology','250':'DeathKnight-Blood','262':'Shaman-Elemental','263':'Shaman-Enhancement','105':'Druid-Restoration'}
if __name__=='__main__':
    for fn in sys.argv[1:]:
        d=collections.defaultdict(list)
        for k,s,hp,h,a,low,x in rows(fn): d[ids.get(s,s)].append((hp,h,a,low,k))
        print(fn)
        for s,v in sorted(d.items()):
            q=sorted(x[3] for x in v); print(f"  {s:20s} n {len(v):3d} hp p10 {sorted(x[0] for x in v)[len(v)//10]:3d} hit med {st.median(x[1] for x in v):.0f}+{st.median(x[2] for x in v):.0f}a low min {q[0]} p10 {q[len(q)//10]} med {st.median(q):.0f} below20 {sum(x<20 for x in q)}")
            for x in v:
                if x[3]<22: print('        ',x)
