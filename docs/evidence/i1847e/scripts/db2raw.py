"""Raw dump of a DB2 file wowdb2 has no layout for: every field read as an unsigned int (array size 1).
usage: db2raw.py FILE.db2 [--col N=VALUE ...]  prints rows (id, parent, fields) whose column N equals VALUE."""
import struct, sys
sys.path.insert(0, "/home/accoleon/wowmidnight/dev-tools/wowdb2")
from wowdb2 import wdc5
from wowdb2.tables import Field, Table

path = sys.argv[1]
filters = [(int(a.split("=")[0]), int(a.split("=")[1])) for a in sys.argv[2:] if "=" in a]
data = open(path, "rb").read(wdc5._HEADER.size)
values = wdc5._HEADER.unpack(data)
names = ("signature", "version", "schema", "record_count", "field_count", "record_size", "string_table_size", "table_hash",
         "layout_hash", "min_id", "max_id", "locale", "flags", "index_field", "total_field_count", "packed_data_offset",
         "parent_lookup_count", "column_meta_size", "common_data_size", "pallet_data_size", "section_count")
h = dict(zip(names, values))
n = h["total_field_count"]
parent = n if h["parent_lookup_count"] else -1
nfields = n + (1 if parent >= 0 else 0)
fields = tuple(Field(i, "f%d" % i, "INT", 1, False, i < n, ("f%d" % i,)) for i in range(nfields))
layout = Table(name="raw", file_data_id=0, index_field=-1, index_name="ID", parent_index_field=parent, parent_name="parent",
               field_count=nfields, file_field_count=h["field_count"], layout_hash=h["layout_hash"], fields=fields,
               names_from="", loadinfo="")
f = wdc5.WDC5File(path, layout)
for idx in f.iter_records():
    vals = [f.value(idx, i) for i in range(n)]
    pid = f.parent_id(idx) if parent >= 0 else None
    row = {"id": f.record_id(idx), "parent": pid}
    if all((pid if c == -1 else vals[c]) == v for c, v in filters):
        print(row["id"], "parent", pid, vals)
