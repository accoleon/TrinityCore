# Every 1242887 wave at Nalorakk, one row per member hit: health and maximum before, absorbs, taken auras, position against the healer, who else was hit, the hits and heals of the 5 s before.
import sys, csv, collections as C, statistics as st; sys.path.insert(0,'/tmp/rc/ev/i1903qz/readers'); import mj
W=csv.writer(open('/tmp/rc/waves.tsv','w'),delimiter='\t'); W.writerow('set pull wave_s member died original health_before max_health absorbs own_or_external_auras lost_5s_before healed_5s_before hit_spells_5s others_hit'.split())
IMP={'498':'Divine Protection','642':'Divine Shield','31821':'Aura Mastery','6940':'Blessing of Sacrifice','432496':'Holy Bulwark','97463':'Rallying Cry','145629':'Anti-Magic Zone','1966':'Feint','31224':'Cloak','5277':'Evasion','118038':'Die by the Sword','108271':'Astral Shift','1307578':'Soulcoil Barrier','465':'Devotion Aura','48707':'Anti-Magic Shell'}
pos=C.defaultdict(dict); echo=[]; multi=C.Counter()
S=C.defaultdict(list)
for d,lab in (('/tmp/rc/pz','qz'),('/tmp/rc/pr','qr')):
    for P in mj.load(d):
        hl=[g for g,s in P['mem'].items() if s=='Holy'][0]
        for k,x in enumerate([x for x in P["enc"] if x[0]=="Nalorakk"],1):
            au=C.defaultdict(set); buf=[]; had={}; gone={}; xy={}; hd=None
            for e in P['ev']:
                if e[0]>x[2]+1: break
                y=e[4]; g=e[1]
                if e[2:4]==('metrics','aura'): (gone.setdefault(g,{}).__setitem__(str(y.get('spell')),e[0]) if y['what']=='remove' else None, (au[g].discard if y['what']=='remove' else au[g].add)(str(y.get('spell'))))
                if isinstance(y,dict) and 'x' in y and 'y' in y and isinstance(y['x'],(int,float)): xy[g]=(e[0],y['x'],y['y'])
                if e[2:4] in(('damage','taken'),('heal','done')) and e[0]>=x[1]: had[len(buf)]={q:set(au[q])|{a for a,t0 in gone.get(q,{}).items() if e[0]-t0<.05} for q in set(au)|set(gone)} if e[2]=='damage' and y['spell']==1242887 else {}; buf.append(e)
                if e[0]>=x[1] and e[2:4]==('damage','taken') and g in P['mem']:
                    if y['killed'] and g==hl and hd is None: hd=e[0]-x[1]
                    if y['spell']==1255577: echo.append((lab,P['s'],k,round(e[0]-x[1]),P['mem'][g][:4],'after healer death' if hd is not None else 'healer alive'))
            for i,e in enumerate(buf):
                y=e[4]; g=e[1]
                if e[2:4]!=('damage','taken') or y['spell']!=1242887 or g not in P['mem']: continue
                b=[f for f in buf if e[0]-5<=f[0]<e[0]-.05]
                lost=sum(f[4]['health_removed'] for f in b if f[1]==g and f[2]=='damage'); heal=sum(f[4].get('effective') or 0 for f in b if f[2]=='heal' and str(f[4].get('target_guid','')).endswith('%08X'%g))
                oth=sorted({P['mem'].get(f[1],'?')[:4] for f in buf if f[2]=='damage' and f[4]['spell']==1242887 and abs(f[0]-e[0])<1.5 and f[1]!=g})
                ta=[IMP[a] for a in had[i].get(g,()) if a in IMP]; own=sum(f[1]==g and f[4]['spell']==1242887 and abs(f[0]-e[0])<1.5 for f in buf if f[2]=='damage'); multi[lab,own]+=(g==hl)
                before=(y['hp']+y['health_removed'])
                W.writerow([lab,P['s']+str(k),round(e[0]-x[1]),P['mem'][g],int(bool(y['killed'])),y['original'],before,y['max_hp'],y.get('absorbs') or '','; '.join(ta),lost,heal,','.join(sorted({str(f[4]['spell']) for f in b if f[1]==g and f[2]=='damage'})),','.join(oth)])
                if g==hl: S[lab,bool(y['killed'])].append((before/y['max_hp'],y['original']/1e3,sum(int(a.split(':')[1]) for a in str(y.get('absorbs') or '').split(',') if ':' in a)/1e3,'Divine Protection' in ta,lost/y['max_hp'],heal/y['max_hp'],len(oth)))
for k,v in sorted(S.items()):
    print(k,'n',len(v),'health before %.2f'%st.median(a[0] for a in v),'under 0.9:',sum(a[0]<.9 for a in v),'hit %.0fk'%st.median(a[1] for a in v),'absorbed %.0fk'%st.median(a[2] for a in v),'with Divine Protection',sum(a[3] for a in v),'lost 5 s %.2f'%st.median(a[4] for a in v),'healed 5 s %.2f'%st.median(a[5] for a in v),'others hit %.1f'%st.mean(a[6] for a in v))
print('1242887 hits on the healer in one wave',dict(multi)); print(C.Counter((a[0],a[5]) for a in echo)); print(len(pos))
