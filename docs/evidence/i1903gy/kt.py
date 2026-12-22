from g import *
import collections as C,math
W=[('p50','ub',1),('p50','ue',2),('p5','uf',2),('p6','ud',1),('p6','ub',2),('p6','uf',1),('p6','ua',2),('p50','ua',2)]
SN={}
for q in gathers():
    if (q['run'],q['party'],q['i']) not in W: continue
    R=q['R'];M=q['p']['members'];T,v=q['deaths'][0]; nm={}
    for g,x in M.items(): nm[g]=x
    full={}
    sw=C.Counter()
    for t,g,k,x,y,d in R:
        if g==v and k=='damage.taken' and T-10<=t<=T+.05 and d['kind']=='melee': sw[(d['source'],d['source_guid'])]+=1
    print('##',q['run'],q['party'],q['i'],M[v],'t0 %.0f T-t0 %.1f'%(q['t0'],T-q['t0']))
    for (s,gid),n in sw.most_common(5):
        ev=[];fh={};swv=[]
        for t,g,k,x,y,d in R:
            if t>T: break
            if k=='damage.done' and d.get('target_guid')==gid and g not in fh: fh[g]=(round(t-T,1),d['spell'],d['kind'])
            if k=='damage.taken' and d.get('source_guid')==gid and d['kind']=='melee':
                if not swv or swv[-1][1]!=nm[g]: swv.append((round(t-T,1),nm[g]))
            if k=='pull.engaged' and d['guid']==gid: ev.append((round(t-T,1),d['victim'][:4],'pack' if d.get('in_pack') else 'NOTPACK'))
        print('  ',s,gid[-4:],'swings',n,'engaged',ev,'first hits',[(nm[g],)+h for g,h in sorted(fh.items(),key=lambda z:z[1][0])][:4],'swung at',swv[-4:])
