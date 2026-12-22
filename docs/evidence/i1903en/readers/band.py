"""The healer's stand moves in our boss windows by reason (Combat.spacing.posture rule 'stand')."""
import json,collections,pickle,sqlite3,keep as K
C=collections.Counter(); T=collections.Counter()
for P in K.PP.values():
    for t,ro,f,ty,pl in P['ev']:
        if ro=='healer' and f=='spacing' and '"rule":"stand"' in pl:
            d=json.loads(pl); C[('boss' if d.get('boss') else 'trash',d.get('band_min',0)>0,d.get('reason'),d.get('lost') if d.get('lost') in('no_go','crowded') else 'unit')]+=1
for k,v in C.most_common(20): print(v,k)
