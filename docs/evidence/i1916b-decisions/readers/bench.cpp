#include <sqlite3.h>
#include <cstdio>
#include <cstdlib>
#include <cstdint>
#include <string>
#include <vector>
#include <time.h>
#include <sys/resource.h>
using namespace std;
static double now(clockid_t c){timespec t;clock_gettime(c,&t);return t.tv_sec+t.tv_nsec/1e9;}
struct T{string n;int cols;vector<int64_t> t;vector<sqlite3_value*> v;size_t at=0;sqlite3_stmt*st;};
int main(int c,char**a){ // src out pragmas noindex
 sqlite3*s;sqlite3_open(a[1],&s);vector<T> ts;string schema;sqlite3_stmt*q;
 string skip=c>4?a[4]:"";
 sqlite3_prepare_v2(s,"select type,name,sql,tbl_name from sqlite_master where type in('table','index') and sql is not null and name not like 'sqlite_%' order by type desc",-1,&q,0);
 while(sqlite3_step(q)==SQLITE_ROW){string ty=(char*)sqlite3_column_text(q,0),n=(char*)sqlite3_column_text(q,1),sq=(char*)sqlite3_column_text(q,2);
  if(ty=="index"&&(skip=="all"||(","+skip+",").find(","+n+",")!=string::npos))continue;
  schema+=sq+";";}
 sqlite3_finalize(q);
 for(string n:{"damage_done","heal_done","damage_taken","damage_white","damage_pet_white","heal_projection","member_sample","creature_sample","member_aura","event_row"}){T t;t.n=n;
  sqlite3_prepare_v2(s,("select t,* from "+n+" order by rowid").c_str(),-1,&q,0);t.cols=sqlite3_column_count(q)-1;
  while(sqlite3_step(q)==SQLITE_ROW){t.t.push_back(sqlite3_column_int64(q,0));for(int i=0;i<t.cols;i++)t.v.push_back(sqlite3_value_dup(sqlite3_column_value(q,i+1)));}
  sqlite3_finalize(q);ts.push_back(move(t));}
 remove(a[2]);remove((string(a[2])+"-wal").c_str());remove((string(a[2])+"-shm").c_str());
 sqlite3*d;sqlite3_open(a[2],&d);char*e=0;sqlite3_exec(d,a[3],0,0,&e);if(e)puts(e);sqlite3_exec(d,schema.c_str(),0,0,&e);if(e)puts(e);
 int64_t t0=INT64_MAX,t1=0;for(auto&t:ts){if(t.t.empty())continue;t0=min(t0,t.t[0]);t1=max(t1,t.t.back());string q="insert into "+t.n+" values(";for(int i=0;i<t.cols;i++)q+=i?",?":"?";sqlite3_prepare_v2(d,(q+")").c_str(),-1,&t.st,0);}
 double w=now(CLOCK_MONOTONIC),p=now(CLOCK_THREAD_CPUTIME_ID),mx=0;long rows=0,b=0;
 rusage r0;getrusage(RUSAGE_SELF,&r0);
 int64_t bm=c>5?atoi(a[5]):250;for(int64_t t=t0+bm;t<t1+bm;t+=bm){double q0=now(CLOCK_MONOTONIC);sqlite3_exec(d,"BEGIN",0,0,0);long r=0;
  for(auto&x:ts)while(x.at<x.t.size()&&x.t[x.at]<t){for(int i=0;i<x.cols;i++)sqlite3_bind_value(x.st,i+1,x.v[x.at*x.cols+i]);if(sqlite3_step(x.st)!=SQLITE_DONE){puts(sqlite3_errmsg(d));return 1;}sqlite3_reset(x.st);x.at++;r++;}
  sqlite3_exec(d,"COMMIT",0,0,0);if(r){b++;rows+=r;}mx=max(mx,now(CLOCK_MONOTONIC)-q0);}
 rusage r1;getrusage(RUSAGE_SELF,&r1);
 printf("%-90s rows %ld wall %.2f cpu %.2f (usr %.2f sys %.2f) max %.0f ms us/row %.2f\n",(string(a[3]+50)+" -"+skip+" b"+(c>5?a[5]:"250")).c_str(),rows,now(CLOCK_MONOTONIC)-w,now(CLOCK_THREAD_CPUTIME_ID)-p,(r1.ru_utime.tv_sec-r0.ru_utime.tv_sec)+(r1.ru_utime.tv_usec-r0.ru_utime.tv_usec)/1e6,(r1.ru_stime.tv_sec-r0.ru_stime.tv_sec)+(r1.ru_stime.tv_usec-r0.ru_stime.tv_usec)/1e6,mx*1000,(now(CLOCK_THREAD_CPUTIME_ID)-p)/rows*1e6);
}
