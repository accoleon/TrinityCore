import subprocess,struct,glob,os,re
def q(s): return [l.split('\t') for l in subprocess.run(['tools/observe/observe','i1914e','db','--database','hotfixes',s],capture_output=True,text=True).stdout.strip().split('\n')[1:]]
t=[r[0] for r in q("SELECT s.table_name FROM information_schema.tables s JOIN information_schema.columns c ON c.table_schema=s.table_schema AND c.table_name=s.table_name AND c.column_name='ID' WHERE s.table_schema='hotfixes' AND s.table_rows>0")]
t=[x for x in t if 'locale' not in x]
m={}
for f in glob.glob('data/dbc/enUS/*.db2'):
    b=open(f,'rb').read(200); v=struct.unpack('<8I',b[136:168]); m[os.path.basename(f)[:-4].lower()]=v[7]
out=[]
for i in range(0,len(t),15):
    for r in q(' UNION ALL '.join(f"SELECT '{x}',MAX(ID),COUNT(*) FROM `{x}`" for x in t[i:i+15])):
        k=r[0].replace('_','');out.append((int(r[1])-m.get(k,0),r[0],int(r[1]),m.get(k),r[2]))
for o in sorted(out,reverse=True)[:14]: print('%.1f MB extra index'%(o[0]*8/1048576),o)
