import sys
R='/home/accoleon/wowmidnight/'
sys.path[:0]=[R+'dev-tools/wowdb2']
sys.dont_write_bytecode=True
import gen_tables as g
from wowdb2.tables import Field,Table,TABLES
from wowdb2.db2 import DB2
META=open(R+'trinitycore/src/server/game/DataStores/DB2Metadata.h').read()
D=R+'data/dbc/enUS/'
def raw(t):
    if t in TABLES: return DB2.open(t,D)
    m=g.parse_meta(META,t+'Meta')
    n=g.positional_names(m); iname,pname,fs=g.resolve_names(t,m,n)
    F=tuple(Field(i,f['name'],f['type'].replace('FT_',''),f['array_size'],f['signed'],i<m['file_field_count'],f['elements']) for i,f in enumerate(fs))
    T=Table(t,m['file_data_id'],m['index_field'],iname,m['parent_index_field'],pname,m['field_count'],m['file_field_count'],m['layout_hash'],F,'x','x')
    return DB2(D+t+'.db2',table=t,layout=T)
def rows(t):
    d=raw(t)
    for r in d.by_id.values():
        try: v=r.as_dict()
        except Exception as e: v={'err':str(e)}
        yield r.id,v
def show(i,v): print(i,{k:x for k,x in v.items() if x not in (0,None,'',-1)})
def prow(t):
    d=raw(t); p=d.parents
    for r in d.records:
        v=dict(r.as_dict()); v['PARENT']=p[r.index] if not isinstance(p,dict) else p.get(r.index); yield r.id,v
