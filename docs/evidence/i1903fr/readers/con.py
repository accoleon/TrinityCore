import subprocess
def con(line):
    r=subprocess.run(['/home/accoleon/wowmidnight/tools/observe/observe','i1903fr','console',line],capture_output=True,text=True); return (r.stdout+r.stderr).strip()
