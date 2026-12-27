// Preloaded sampler: every process-CPU tick interrupts a running thread; the handler walks the frame pointers.
// Active only in worldserver, while /logs/sampler.on exists. Output /logs/sampler.bin: u64 tid, u64 n, u64 pc[n].
#define _GNU_SOURCE
#include <errno.h>
#include <fcntl.h>
#include <pthread.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/syscall.h>
#include <sys/time.h>
#include <sys/uio.h>
#include <ucontext.h>
#include <unistd.h>
static int fd=-1; static volatile int on; static int pid;
#define MAXF 48
static void h(int s, siginfo_t*i, void*u){ (void)s;(void)i; if(!on)return; int e=errno;
  ucontext_t*c=u; uint64_t b[MAXF+2]; int n=0; uint64_t pc=c->uc_mcontext.gregs[REG_RIP],bp=c->uc_mcontext.gregs[REG_RBP],sp=c->uc_mcontext.gregs[REG_RSP];
  b[2+n++]=pc; uint64_t lo=sp;
  while(n<MAXF && bp>=lo && bp<sp+(8u<<20) && !(bp&7)){ uint64_t f[2]; struct iovec l={f,16},r={(void*)bp,16};
    if(syscall(SYS_process_vm_readv,pid,&l,1,&r,1,0)!=16)break; if(f[1]<4096)break; b[2+n++]=f[1]; lo=bp+16; bp=f[0]; }
  b[0]=syscall(SYS_gettid); b[1]=n; if(write(fd,b,8*(n+2))<0){} errno=e; }
static void* w(void*a){(void)a; sigset_t m; sigfillset(&m); pthread_sigmask(SIG_BLOCK,&m,0); for(;;){ int want=access("/logs/sampler.on",F_OK)==0;
  if(want&&!on){ char p[64]; sprintf(p,"/logs/sampler.maps"); int o=open(p,O_CREAT|O_TRUNC|O_WRONLY,0644),q=open("/proc/self/maps",O_RDONLY); char t[4096]; int k; while((k=read(q,t,4096))>0) if(write(o,t,k)<0)break; close(o);close(q);
    fd=open("/logs/sampler.bin",O_CREAT|O_TRUNC|O_WRONLY|O_APPEND,0644); struct sigaction s={0}; s.sa_sigaction=h; s.sa_flags=SA_SIGINFO|SA_RESTART; sigaction(SIGPROF,&s,0); on=1; struct itimerval v={{0,2000},{0,2000}}; setitimer(ITIMER_PROF,&v,0);}
  if(!want&&on){ struct itimerval v={{0,0},{0,0}}; setitimer(ITIMER_PROF,&v,0); on=0; }
  usleep(500000);} return 0;}
__attribute__((constructor)) static void init(void){ char x[256]={0}; if(readlink("/proc/self/exe",x,255)<0||!strstr(x,"worldserver"))return; pid=getpid(); pthread_t t; pthread_create(&t,0,w,0); pthread_detach(t);}
