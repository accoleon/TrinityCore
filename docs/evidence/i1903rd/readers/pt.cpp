#include "nav.h"
#include <cstdlib>
#include <cmath>
int main(int c,char**v){ Nav n; if(!n.load("/home/accoleon/wowmidnight-runtime/data/mmaps"))return 1; for(int i=1;i+3<c;i+=4){ float x=atof(v[i]),y=atof(v[i+1]),X=atof(v[i+2]),Y=atof(v[i+3]); auto p=n.path(x,y,99,X,Y,99); float l=0; for(size_t k=1;k<p.size();k++)l+=hypot(p[k].x-p[k-1].x,p[k].y-p[k-1].y); printf("(%.1f %.1f)->(%.1f %.1f) straight %.1f walked %.1f:",x,y,X,Y,hypot(X-x,Y-y),l); for(auto&q:p)printf(" (%.1f %.1f %.1f)",q.x,q.y,q.z); puts(""); } }
