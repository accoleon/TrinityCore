import sys; sys.path.insert(0,'/home/accoleon/wowmidnight/stacks/active/i1903fs/tree/docs/evidence/i1903eu')
import pack_lib as L
def con(k):
    p={'dj':"i1903dj/bots-events-final-w5.sqlite.zst",'dn':"i1903dn/bots-events-final.sqlite.zst",'dd':"i1903dd/bots-events-final.sqlite.zst",'df':"i1903df/bots-events-final.sqlite.zst",'dg':"i1903dg/bots-events-final.sqlite.zst"}[k]
    return L.mpc.Ours(str(L.RT/"evidence"/p)).con
