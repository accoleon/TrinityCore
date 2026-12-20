import sys,re
out=sys.argv[1]
want={'arms':[845,163201,281000,260798,7384,12294,1464,1269383,227847,446035,50622,167105,107574,260708],
 'feral':[285381,22568,441591,1822,155722,213764,106785,5221,102547,5215,1079],
 'outlaw':[271877,381989,1214909,57934,1224098,315496,13750,315341,2098,193315],
 'brewmaster':[1241059,322109,121253,115181,205523,100780],
 'restoration':[73685,1064,77472,8004,5394,188443,61295,444995,51505,188196,470411]}
for spec,ids in want.items():
    L=open(f'{out}/abilities-{spec}.txt').read().split('\n== ')
    secs=[s for s in L if 'all +24 parties' in s.split('\n')[0]]
    print('###',spec)
    for s in secs:
        head=s.split('\n')[0]; print(' --', 'ALL' if 'only the' not in head else '7+', s.split('\n')[1][:150])
        for line in s.split('\n'):
            parts=line.split("|"); m=None
            if len(parts)>=3:
                a=parts[0].split(); b=parts[1].split(); c=parts[2].split()
                if a and a[0].isdigit() and int(a[0]) in ids: print("   %8s %-36s ref cpm %5s hit/c %6s | ours cpm %5s hit/c %6s" % (a[0], " ".join(a[1:])[:36], b[0], b[1], c[0], c[1]))
