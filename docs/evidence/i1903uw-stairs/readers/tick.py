"""tick.py OUT SECONDS: every 5 s the server's update diff line and the host's load."""
import subprocess,sys,time,re,os
end=time.time()+int(sys.argv[2])
while time.time()<end and not os.path.exists(sys.argv[1]+'.stop'):
    r=subprocess.run(['/home/accoleon/wowmidnight/tools/observe/observe','i1903uw','console','server info'],capture_output=True,text=True).stdout
    d=re.findall(r'(?i)(?:update time diff|diff)[^0-9]*(\d+)',r)
    open(sys.argv[1],'a').write(f"{time.time():.1f} {' '.join(d)} {os.getloadavg()[0]:.1f}\n"); time.sleep(5)
