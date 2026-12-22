"""One row per first death of a recorded +24 first or second gather."""
from g import *
import collections as C,math,sys
DEF={118038:'DieBySword',97462:'Rally',23920:'SpellReflect',190456:'IgnorePain',202168:'ImpVict',5277:'Evasion',31224:'Cloak',185311:'Vial',1966:'Feint',22812:'Barkskin',61336:'SurvInst',22842:'FrenzReg',108271:'AstralShift',108281:'Ancestral',198103:'EarthEle',1295247:'potion',5487:'Bear',115203:'Fort',1241059:'CelInf',98008:'SLT',108280:'HTT',114052:'Asc',207399:'APT',16191:'ManaTide'}
def row(q,show=True):
    R=q['R'];M=q['p']['members'];D=q['deaths']
    if not D: return None
    T,v=D[0]; t0=q['t0']; tk=q['tank']; hl=[g for g,x in M.items() if x=='Resto'][0]
    ch=lambda n:[t for t,g,k,x,y,d in R if k=='pull.chain' and d['result']==n and t0<=t<=T]
    reg=ch('regroup');stand=ch('stand')
    pos={}
    tak=C.Counter();src=C.Counter();n=0;hp6=None;healr=0;cst=[];vdef=[];mx=1;ab=0;sel=C.Counter()
    for t,g,k,x,y,d in R:
        if t>T+.05: break
        if x: pos[g]=(x,y)
        if t<T-10: continue
        if g==v and k=='damage.taken':
            mx=d['max_hp']
            if t>=T-6:
                if hp6 is None: hp6=100*(d['hp'])/mx
                kind='swing' if d['kind']=='melee' else (d.get('spell_name') or str(d['spell']))
                tak[kind]+=d['health_removed']; src[(d['source'],d['source_guid'])]+=d['health_removed'] if d['kind']=='melee' else 0
        if t>=T-6:
            if k=='heal.done' and str(v)==str(int(d.get('target_guid','-0').split('-')[-1] or '0',16) if isinstance(d.get('target_guid'),str) else -1): healr+=d['effective']+d['absorbed']
            if g==hl and k in('rotation.cast_verified','rotation.cast_unverified','heal.cast'): 
                if k!='heal.cast': cst.append((round(t-T,1),d['spell'],str(d.get('target',''))[:4]))
        if g==v and k in('rotation.cast_verified','rotation.cast_unverified','consumable.used','cooldown.cast') and t>=T-10 and d.get('spell') in DEF: vdef.append((round(t-T,1),DEF[d['spell']]))
    ds=lambda a,b: math.dist(pos[a],pos[b]) if a in pos and b in pos else -1
    ph='draw' if not reg else 'back' if not stand else 'stand+%.0f'%(T-stand[0])
    print(q['run'],q['party'],q['i'],M[v],'t%.0f'%(T-t0),ph,'| chosen',q['dec'].get('chosen'),'| hp-6s %.0f%%'%(hp6 or -1),'|',' '.join('%s %.0f%%'%(k,100*x/mx) for k,x in tak.most_common(4)),'| heals %.0f%%'%(100*healr/mx),'| tank %.0f yd healer %.0f'%(ds(v,tk),ds(v,hl)),'| defs',sorted({(b,a) for a,b in vdef})[:3],'| healer',cst[:6])
if __name__=='__main__':
    for q in gathers(): row(q)
