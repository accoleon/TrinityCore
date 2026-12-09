import glob,os,re,sys
diff=sys.argv[1]
race={'warrior':'Orc','paladin':'Human','hunter':'Orc','rogue':'Orc','priest':'Human','deathknight':'Human','shaman':'Orc','mage':'Human','warlock':'Human','monk':'Human','druid':'NightElf','demonhunter':'BloodElf','evoker':'Dracthyr'}
files=sorted(glob.glob(f'library/the-venomous-abyss/{diff}/*.stage'))
inc=[f'include {f}' for f in files]
bots=[]
L='abcdefghijklmnopqrstuvwxyz'
for i,f in enumerate(files):
    t=re.search(r'^template (\S+)',open(f).read(),re.M).group(1)
    cls=os.path.basename(f).split('-')[0]
    n='Chk'+L[i//26]+L[i%26]+'x'
    bots.append(f'bot {n[0].upper()+n[1:]} {race[cls]} male {cls} 90 from {t}')
open(f'check-{diff}.stage','w').write('\n'.join(inc+bots)+'\n')
