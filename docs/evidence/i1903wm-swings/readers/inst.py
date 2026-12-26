"""inst.py MIN JSON...: instants (100 ms) in which MIN or more creatures swing at the tank: how often, share of its maximum health taken in 250 ms, health before, avoided share, whether a stun by the party ended just before, which own or outside defensives were cast in the 8 s before, the way the tank moved in the 3 s before."""
import sys,json,collections,statistics as st,bisect
from bunch import load,q
MN=int(sys.argv[1])
STC={46968:2.0,107570:4,192058:5.0,408:6,179057:3,119381:3,5211:4,20549:2,99:3,30283:3,221562:4,853:6,207167:5,108199:0}
DEF={48707:'AMS',48792:'IBF',55233:'VB',49028:'DRW',49039:'Lich',114556:'Purg',194679:'RuneTap',219809:'Tombstone',51052:'AMZ',206931:'Blooddr',194844:'Bonestorm',49998:'DS',195182:'Marrow',
 22812:'Barkskin',61336:'SI',102558:'Incarn',192081:'Ironfur',22842:'FR',200851:'Rage',80313:'Pulv',204066:'Lunar',
 115203:'FortBrew',132578:'Niuzao',322507:'Celestial',119582:'Purify',122278:'Dampen',325153:'Exploding',
 31850:'AD',86659:'GoAK',53600:'SotR',204018:'Spellward',642:'DS!',31884:'AW',
 187827:'Meta',204021:'Brand',203720:'Spikes',
 6940:'Sac',1022:'BoP',633:'LoH',31821:'AM',98008:'SLT',108280:'HTT',102342:'Ironbark',47788:'GS',33206:'PS',97462:'Rally',116849:'Cocoon',198103:'EarthEl'}
G=collections.defaultdict(list)
for K in load(sys.argv[2:]):
    tk={int(p) for p,(s,r) in K['players'].items() if r=='tank'}
    v=[h for h in K['hits'] if h[3]==1 and h[4] in tk]; al=[h for h in K['hits'] if h[4] in tk]; mx=0
    ends=sorted(t for t,ty,un,a,n in K['cc'] if ty=='removedebuff' and a not in (105771,51399,374776))
    i=0
    for h in al:
        pass
    while i<len(v):
        j=i
        while j+1<len(v) and v[j+1][0]-v[i][0]<=.1: j+=1
        k=len({h[2] for h in v[i:j+1]}); t=v[i][0]
        if k>=MN:
            w=[h for h in al if t-.001<=h[0]<=t+.25]; m=next((h[8] for h in al if h[8] and h[0]>=t-1),None) or 1
            fh=next((h for h in w if h[8]),None)
            hp=((fh[9]+(fh[6] if K['side']=='log' else 0))/fh[8]) if fh else None
            near=sum(1 for e in ends if t-.35<=e<=t+.02) if K['side']=='log' else None
            if K['side']!='log': near=max([1 for ct,_,g,sp,_ in K['casts'] if sp in STC and STC[sp] and abs(t-ct-STC[sp])<.9],default=0)
            cs=[(round(ct-t,1),DEF[sp]) for ct,ty,g,sp,*_ in K['casts'] if ty=='cast' and sp in DEF and t-8<=ct<=t+1.5]
            died=any(0<=d[0]-t<=1.5 for d in K['died'] if d[1] in tk)
            tkk=[K['players'][str(x)][0] for x in tk][0]
            G[K['side']].append(dict(key=K['key'],lvl=K['level'],t=t,k=k,av=sum(h[7] in('dodge','parry','miss') for h in v[i:j+1])/(j-i+1),share=sum(h[5] for h in w)/m,hp=hp,stun=near,cs=cs,died=died,tank=tkk)); 
        i=j+1
for s,L in G.items():
    ks=20 if s=='log' else 42
    print(f"{s}: instants {len(L)} = {len(L)/ks:.2f} a key, at a stun's end {sum(bool(x['stun']) for x in L)}, creatures median {st.median(x['k'] for x in L)}; share median {st.median(x['share'] for x in L):.2f} p90 {q([x['share'] for x in L],.9):.2f} max {max(x['share'] for x in L):.2f}; share per creature {sum(x['share'] for x in L)/sum(x['k'] for x in L):.3f}; avoided {st.mean(x['av'] for x in L):.2f}; health before median {st.median(x['hp'] for x in L if x['hp'] is not None):.2f} below 0.7: {sum((x['hp'] or 1)<.7 for x in L)}; tank died {sum(x['died'] for x in L)}")
    c=collections.Counter(n for x in L for n in {b for _,b in x['cs']}); print('   cast in the 8 s before, share of instants',{a:round(b/len(L),2) for a,b in c.most_common(16)})
    for x in sorted(L,key=lambda x:-x['share'])[:24]: print('   ',x['key'],x['lvl'],x['tank'],round(x['t'],1),'k',x['k'],'stun',x['stun'],f"avoided {x['av']:.2f} share {x['share']:.2f} hp {x['hp'] if x['hp'] is None else round(x['hp'],2)}",'DIED' if x['died'] else '',x['cs'][-9:])
