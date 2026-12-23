import sqlite3,time,sys,subprocess,glob,os,json
# fin.py <char> <label>: cut the take 8 s after the turn-in, copy it, print the moments as seconds into the video
char,label=sys.argv[1],sys.argv[2]
R='/home/accoleon/wowmidnight'
ev=R+'/stacks/active/i1378v/client-evidence'
src=sorted(glob.glob(f'{ev}/*-{label}.mp4'))[-1]
def probe(f,e): return subprocess.run(['ffprobe','-v','error','-show_entries',e,'-of','csv=p=0',f],capture_output=True,text=True).stdout.strip()
dur=float(probe(src,'format=duration'))
# the file's last frame is written at the record stop: its mtime minus the duration dates the first frame
o=subprocess.run([R+'/client.sh','i1378v','exec','cat','/tmp/rec.start'],capture_output=True,text=True).stdout
import re; t0=float(re.findall(r'\b\d{9,11}(?:\.\d+)?\b',o)[-1])
c=sqlite3.connect(f'file:{R}/stacks/active/i1378v/logs/worldserver/bots-events.sqlite?mode=ro',uri=True)
g=c.execute("select guid from bot where name=?",(char,)).fetchone()[0]
rows=c.execute("select t,feature,type,payload from event where guid=? and subsystem='Prey' order by id",(g,)).fetchall()
end=[t for t,f,ty,p in rows if f=='hunt' and ty=='end'][0]/1000
for t,f,ty,p in rows: print(f'{t/1000-t0:7.1f} {f}.{ty} {p[:200]}')
cut=end-t0+8
out=f'/home/accoleon/wowmidnight-runtime/evidence/i1378-hunts/{label}.mp4'
os.makedirs(os.path.dirname(out),exist_ok=True)
subprocess.run(['ffmpeg','-v','error','-y','-i',src,'-t',f'{cut:.1f}','-c','copy','-movflags','+faststart',out],check=True)
print('t0',t0,'src dur',dur,'->',out,probe(out,'format=duration,size'),probe(out,'stream=codec_name,width,height,avg_frame_rate'))
