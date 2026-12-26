"""bellowp.py CONTROL... -- NOW...: Hearty Bellow of two sets beside each other: per bellow the seconds until everyone is within 40 yd of the healer again, the members beyond 40 yd in 6 s, how far members are thrown"""
import sys,subprocess,re,math,statistics as S
i=sys.argv.index('--'); 
def run(a):
    o=subprocess.run([sys.executable,'rd/ourbellow.py',*a],capture_output=True,text=True).stdout
    g=re.search(r'per bellow median (\S+) (\[.*\])',o); n=int(re.search(r'bellows (\d+)',o)[1]); b=re.search(r'over 40: (\d+)',o)[1]; m=re.search(r'to healer before \((\d+)',o)[1]
    print(a,'bellows',n,'per bellow median',g[1],'last 20',g[2],'beyond 40 yd',b,'of',m); print(re.search(r'thrown .*',o)[0]); print(re.search(r'tank boss.*',o)[0]); print(re.search(r'to healer before.*',o)[0])
run(sys.argv[1:i]); run(sys.argv[i+1:])
