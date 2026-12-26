# The defensives by the client data: kind, share (fraction taken off), schools ('all','magic','phys','area','melee'), seconds, aura ids, cooldown.
# absorb: amount as a share of maximum health. health: more maximum health, worth h/(1+h) of what lands.
D={
 48792:('Icebound Fortitude','share',.30,'all',8,(48792,),120),
 48707:('Anti-Magic Shell','absorb',.30,'magic',5,(48707,),40),
 55233:('Vampiric Blood','health',.23,'all',10,(55233,),90),
 49028:('Dancing Rune Weapon','share',.30,'melee',8,(81256,),90),
 49039:('Lichborne','share',.15,'all',10,(49039,),120),
 118038:('Die by the Sword','share',.30,'all',8,(118038,),120),
 23920:('Spell Reflection','share',.20,'magic',5,(23920,),25),
 498:('Divine Protection','share',.20,'all',8,(498,),60),
 642:('Divine Shield','share',1.,'all',8,(642,),300),
 22812:('Barkskin','share',.20,'all',8,(22812,),45),
 61336:('Survival Instincts','share',.50,'all',6,(50322,61336),180),
 1966:('Feint','share',.40,'area',6,(1966,),15),
 5277:('Evasion','share',1.,'melee',10,(5277,),120),
 31224:('Cloak of Shadows','share',1.,'magic',5,(31224,),120),
 104773:('Unending Resolve','share',.25,'all',8,(104773,),180),
 108416:('Dark Pact','absorb',.40,'all',20,(108416,),60),
 108271:('Astral Shift','share',.40,'all',12,(108271,),90),
 19236:('Desperate Prayer','health',.20,'all',10,(19236,),90),
 115203:('Fortifying Brew','share',.30,'all',15,(120954,115203),360),
 47585:('Dispersion','share',.75,'all',6,(47585,),90),
 198589:('Blur','share',.25,'all',10,(212800,),60),
 109304:('Exhilaration','health',.30,'all',1,(),120),
 264735:('Survival of the Fittest','share',.30,'all',6,(264735,),120),
 871:('Shield Wall','share',.40,'all',8,(871,),180),
 403876:('Divine Protection','share',.20,'all',8,(403876,),60),
 212641:('Guardian of Ancient Kings','share',.50,'all',8,(212641,86659),180),
 31850:('Ardent Defender','share',.20,'all',8,(31850,),90),
 110959:('Greater Invisibility','share',.60,'all',3,(113862,),120),
}
AURA={a:s for s,v in D.items() for a in v[5]}
EXT={6940:.30,102342:.20,33206:.40}
ROT={1966,23920}   # short ones: seconds of recovery only
TANK=('Blood','Guardian','Brewmaster','Protection','Vengeance')
def applies(sch,melee,aoe,mask):
    return {'all':True,'magic':bool(sch&126),'phys':bool(sch&1),'area':aoe and not melee,'melee':melee}[mask]
def worth(sp,rows,t,maxhp,other=None):
    """rows: (t,arriving,school,melee,aoe,...) sorted; what the defensive takes off from t on"""
    n,kind,share,mask,dur,_,cd=D[sp]; import bisect
    i=bisect.bisect_left(rows,(t,)); tot=0.; cap=share*maxhp if kind=='absorb' else None
    for x in rows[i:]:
        if x[0]>=t+dur: break
        if applies(x[2],x[3],x[4],mask):
            a=x[8] if share>=1 or mask in('melee','magic') else x[1]
            tot+=a if cap is not None else a*(share/(1+share) if kind=='health' else share)
            if cap is not None and tot>=cap: return cap
    return tot
