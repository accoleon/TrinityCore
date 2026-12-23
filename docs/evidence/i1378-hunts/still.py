# /// script
# dependencies = ["numpy","pillow"]
# ///
import subprocess,sys,numpy as np
raw=subprocess.run(['ffmpeg','-v','error','-skip_frame','nokey','-i',sys.argv[1],'-f','null','-'],capture_output=True)
p=subprocess.run(['ffmpeg','-v','error','-i',sys.argv[1],'-vf','fps=1,crop=1700:1100:1100:450,scale=170:110,format=gray','-f','rawvideo','-'],capture_output=True,check=True).stdout
a=np.frombuffer(p,np.uint8).reshape(-1,110,170).astype(np.int16)
d=(np.abs(np.diff(a,axis=0))>12).mean(axis=(1,2))
run=None
for i,v in enumerate(list(d)+[1]):
    if v<float(sys.argv[2]):
        run=i if run is None else run
    elif run is not None:
        if i-run>=10: print(f'still {run}-{i} s ({i-run} s)')
        run=None
print(np.percentile(d,[5,25,50]))
