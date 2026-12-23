import sqlite3,time,sys,subprocess,glob,os,json
# fin.py <slice> <char> <label>: cut the take 14 s after the reward is taken, copy it, print the moments as seconds into the video.
# The take is refused when the character did not use the portal, or took the reward outside the Sanctum or with no window shown.
slice_,char,label=sys.argv[1:4]
R='/home/accoleon/wowmidnight'
ev=R+f'/stacks/active/{slice_}/client-evidence'
src=sorted(glob.glob(f'{ev}/*-{label}.mp4'))[-1]
def probe(f,e): return subprocess.run(['ffprobe','-v','error','-show_entries',e,'-of','csv=p=0',f],capture_output=True,text=True).stdout.strip()
dur=float(probe(src,'format=duration'))
# the file's last frame is written at the record stop: its mtime minus the duration dates the first frame
o=subprocess.run([R+'/client.sh',slice_,'exec','cat','/tmp/rec.start'],capture_output=True,text=True).stdout
import re; t0=float(re.findall(r'\b\d{9,11}(?:\.\d+)?\b',o)[-1])
c=sqlite3.connect(f'file:{R}/stacks/active/{slice_}/logs/worldserver/bots-events.sqlite?mode=ro',uri=True)
g=c.execute("select guid from bot where name=?",(char,)).fetchone()[0]
rows=c.execute("select t,feature,type,payload from event where guid=? and subsystem='Prey' order by id",(g,)).fetchall()
end=[t for t,f,ty,p in rows if f=='hunt' and ty=='end'][0]/1000
for t,f,ty,p in rows: print(f'{t/1000-t0:7.1f} {f}.{ty} {p[:200]}')
cut=end-t0+14
if [t/1000 for t,f,ty,p in rows if f=='table' and ty=='accepted'][0]<t0: sys.exit('refused: the hunt was taken before the recording began')
for need in ('sanctum.arrived','reward.shown','reward.taken'):
    if not any(f'{f}.{ty}'==need and (need!='sanctum.arrived' or json.loads(p)['portal']) and json.loads(p).get('sanctum',True) for t,f,ty,p in rows): sys.exit('refused: no '+need)
out=f'/home/accoleon/wowmidnight-runtime/evidence/i1378-hunts/{label}.mp4'
os.makedirs(os.path.dirname(out),exist_ok=True)
subprocess.run(['ffmpeg','-v','error','-y','-i',src,'-t',f'{cut:.1f}','-c','copy','-movflags','+faststart',out],check=True)
print('t0',t0,'src dur',dur,'->',out,probe(out,'format=duration,size'),probe(out,'stream=codec_name,width,height,avg_frame_rate'))
