"""releases.py: every wipe's corpse call of three recorded sets with the creature that threatens the revival point, and the call `DecideDeath` makes now (45 s from the party's last death, 90 s while a living member fights)."""
import sqlite3,json
B='/home/accoleon/.claude-personal/jobs/25936b7b/tmp/'
for S in('qf','qr','qz'):
    c=sqlite3.connect(f'file:{B}{S}.sqlite?mode=ro&immutable=1',uri=True); seen=set(); n=0
    for t,pl in c.execute("select t,payload from event where run_id=2 and feature='recovery' and type='call'"):
        d=json.loads(pl)
        if not d.get('wipe') and not d.get('all_dead') or d.get('encounter'): continue
        k=(d['instance_id'],d['call'],d['revival_threat'],t//2000)
        if k in seen: continue
        seen.add(k); n+=1
        bound=90000 if d['party_in_combat'] and not d['all_dead'] else 45000
        now='wait_revival_clear' if d['revival_threat'] and d['last_death_ms']<bound else 'release'
        print(S,'instance',d['instance_id'],d['call'],'| threat',d['revival_threat'],f"{d['revival_threat_yd']:.0f} yd",'fighting' if d['party_in_combat'] else 'no fight','last death',round(d['last_death_ms']/1000,1),'s | now',now,'' if now==d['call'] else '<-- changes')
