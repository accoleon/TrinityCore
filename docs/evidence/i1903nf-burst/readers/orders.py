exec(open("/tmp/nf/tl.py").read().split('if __name__')[0])
# per member planned stand presses of window 1: time from stand, creatures at the tank (8yd) then
import bisect,math
O=m.Ours("/tmp/nf/"+sys.argv[1])
for k in sys.argv[2].split(","):
    P=O.parties(20,{k})[0];c=m.our_gather_chains(P,8)[0];e=P.chains()[c];s0=e["stand"] or e["begin"]+30000
    for g,mm in P.members.items():
        r=[]
        for t,p in O.q("select t,payload from event_row where guid=? and type='order' and t between ? and ? and payload like '%\"kind\":\"burst\"%' and (payload like '%\"state\":\"fired\"%' or payload like '%\"state\":\"expired\"%') order by t",g,s0-30000,s0+60000):
            d=json.loads(p); r.append(f"{(t-s0)/1000:.1f} {d['action'] if d['action']!='spell' else d['spell_name']}{'!' if d['state']=='expired' else ''}({d['window']}{'a' if d['again'] else ''} {d['held']})")
        print(k,mm["spec"],"; ".join(r))
