from split import *
for o in sorted(pickle.load(open("/tmp/ng/new.pk","rb")),key=lambda o:o['label']):
    if o['label']<'aj': continue
    b=[(t,len({h[5] for h in o['hits'] if t<=h[0]<t+20}),round(sum(h[3] for h in o['hits'] if t<=h[0]<t+20)/20e3)) for t in range(0,260,20)]
    print(o['label'],b, Counter(h[4] for h in o['hits']).most_common(4))
