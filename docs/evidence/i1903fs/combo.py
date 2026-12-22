import ev,sys
if __name__=='__main__':
    V=[(f'/tmp/fs/264_{n}.dsl','role',{}) for n in sys.argv[2:]]; r=ev.table(V,loads=(300,400,500),seeds=int(sys.argv[1]))
    for l in(300,400,500):
        b=r[V[0][0],'role','{}',l]
        for v in V[1:]:
            c=r[v[0],'role','{}',l]; print(l,v[0][12:],sum(bool(x[5]) and not y[5] for x,y in zip(b,c)),'/',sum(bool(y[5]) and not x[5] for x,y in zip(b,c)),'healer or tank',sum(x[5] in('t','h') for x in b),'>',sum(x[5] in('t','h') for x in c))
