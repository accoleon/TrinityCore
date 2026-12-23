import pickle,sys,collections as C
D={'qr':'/home/accoleon/wowmidnight-runtime/evidence/i1903qr/work/p','qf':'/tmp/qw/qf/p'}
s,k,a,b=sys.argv[1],sys.argv[2],float(sys.argv[3]),float(sys.argv[4])
P=pickle.load(open(f'{D[s]}/{k}.pkl','rb'))
for e in P['ev']:
    if not a<=e[0]<=b: continue
    p=e[4];w=P['mem'].get(e[1],'-')[:4]
    if e[2]=='controller' and e[3]=='order' and p['kind'] in('kick','tactic','stop','stun') and p['state'] not in('accepted',):
        print(f"{e[0]:.1f} {w} {p['kind']} #{p['order_id']} {p.get('spell_name')} g{p.get('target_guid')} {p['state']} {p['reason']} rep{p['replaces']} cost{p.get('cost',0) or 0:.2f} due{p.get('due_in_ms')} end{p.get('end_in_ms')} step{p.get('step_in')}")
    elif e[3]=='kick_unassigned': print(f"{e[0]:.1f} -- UNASSIGNED {p['spell']} g{p['caster_guid']} end{p['end_in_ms']} {p['why']}")
    elif e[2]=='damage' and e[3]=='taken' and p.get('spell') in(1235829,): print(f"{e[0]:.1f} {w} HIT {p['source_guid']} {p.get('health_removed',0)/max(1,p.get('max_hp',1)):.2f}")
    elif e[2]=='death' and e[3]=='died': print(f"{e[0]:.1f} {w} DIED")
    elif 'kick' in e[3] or 'interrupt' in e[3]: print(f"{e[0]:.1f} {w} {e[2]}.{e[3]} {str(p)[:200]}")
