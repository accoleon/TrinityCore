function flush(  b,i){ if(n){ b=(n<=2?"1-2":n<=5?"3-5":n<=8?"6-8":n<=12?"9-12":n<=16?"13-16":"17+"); for(i=1;i<=m;i++){ k=sp"\t"b; c[k]++; v[k,c[k]]=p[i] } } n=0; m=0 }
{ if($1!=sp||$2-last>gap) flush(); sp=$1; last=$2; n++; if($4==0) p[++m]=$3 }
END{ flush(); for(k in c){ N=c[k]; for(i=1;i<=N;i++) a[i]=v[k,i]; for(i=2;i<=N;i++){x=a[i];for(j=i-1;j>0&&a[j]>x;j--)a[j+1]=a[j];a[j+1]=x} s=0; for(i=1;i<=N;i++)s+=a[i]; printf "%s\t%s\t%d\t%d\t%d\t%d\t%d\n",side,k,N,a[int(1+(N-1)*.1)],a[int(1+(N-1)*.5)],a[int(1+(N-1)*.9)],s/N } }
