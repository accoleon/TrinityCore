// Preloaded sampling profiler: thread CPU time timers, frame pointer unwinding.
// Starts when /logs/prof.start exists (its text = seconds), writes /logs/prof.raw and /logs/prof.maps.
#define _GNU_SOURCE
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <pthread.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/syscall.h>
#include <sys/uio.h>
#include <time.h>
#include <ucontext.h>
#include <unistd.h>
#define DEPTH 96
#define WORDS (512u*1024u*1024u/8u)
static uint64_t *buf; static volatile uint64_t used; static pid_t pid; static volatile int on;
static void handler(int s, siginfo_t *si, void *v) {
    int e = errno; ucontext_t *u = v; uint64_t pc[DEPTH]; int n = 0;
    if (on) {
        uint64_t rbp = u->uc_mcontext.gregs[REG_RBP], sp = u->uc_mcontext.gregs[REG_RSP];
        pc[n++] = u->uc_mcontext.gregs[REG_RIP];
        uint64_t page = 0; uint64_t data[512];
        while (n < DEPTH && rbp >= sp && (rbp & 7) == 0 && rbp - sp < (64u<<20)) {
            uint64_t fr[2];
            for (int i = 0; i < 2; ++i) {
                uint64_t a = rbp + 8*i, p = a & ~4095ull;
                if (p != page) {
                    struct iovec l = {data, 4096}, r = {(void*)p, 4096};
                    if (syscall(SYS_process_vm_readv, pid, &l, 1, &r, 1, 0) != 4096) goto out;
                    page = p;
                }
                fr[i] = data[(a & 4095)/8];
            }
            if (fr[1] < 4096) break;
            pc[n++] = fr[1];
            if (fr[0] <= rbp) break;
            rbp = fr[0];
        }
out:;
        uint64_t at = __sync_fetch_and_add(&used, (uint64_t)n + 2);
        if (at + n + 2 < WORDS) {
            struct timespec t; clock_gettime(CLOCK_REALTIME, &t);
            buf[at] = ((uint64_t)n << 32) | (uint32_t)syscall(SYS_gettid);
            buf[at+1] = t.tv_sec*1000ull + t.tv_nsec/1000000;
            memcpy(buf+at+2, pc, n*8);
        }
    }
    errno = e;
}
static void copy(const char *a, const char *b) {
    FILE *f = fopen(a, "r"), *g = fopen(b, "w"); char t[4096]; size_t n;
    if (f && g) while ((n = fread(t, 1, sizeof t, f)) > 0) fwrite(t, 1, n, g);
    if (f) fclose(f); if (g) fclose(g);
}
static void *control(void *x) {
    sigset_t all; sigfillset(&all); pthread_sigmask(SIG_BLOCK, &all, 0);
    for (;;) {
        usleep(500000);
        FILE *f = fopen("/logs/prof.start", "r"); if (!f) continue;
        int secs = 10; if (fscanf(f, "%d", &secs) != 1) secs = 10; fclose(f); unlink("/logs/prof.start");
        if (!buf) buf = mmap(0, WORDS*8ull, PROT_READ|PROT_WRITE, MAP_PRIVATE|MAP_ANONYMOUS|MAP_NORESERVE, -1, 0);
        struct sigaction sa; memset(&sa, 0, sizeof sa); sa.sa_sigaction = handler; sa.sa_flags = SA_SIGINFO|SA_RESTART; sigfillset(&sa.sa_mask);
        sigaction(SIGPROF, &sa, 0);
        used = 0; on = 1; timer_t ids[512]; int n = 0; DIR *d = opendir("/proc/self/task"); struct dirent *e;
        FILE *nm = fopen("/logs/prof.threads", "w");
        while ((e = readdir(d)) && n < 512) {
            int tid = atoi(e->d_name); if (!tid || tid == (int)syscall(SYS_gettid)) continue;
            char p[64], c[64] = ""; snprintf(p, 64, "/proc/self/task/%d/comm", tid); FILE *q = fopen(p, "r"); if (q) { fgets(c, 64, q); fclose(q); }
            fprintf(nm, "%d %s", tid, c);
            struct sigevent sev; memset(&sev, 0, sizeof sev); sev.sigev_notify = SIGEV_THREAD_ID; sev.sigev_signo = SIGPROF; sev._sigev_un._tid = tid;
            if (timer_create((clockid_t)((~(unsigned)tid << 3) | 6), &sev, &ids[n])) continue;
            struct itimerspec it = {{0, 2000000}, {0, 1000000 + (tid * 7919) % 1000000}}; timer_settime(ids[n], 0, &it, 0); ++n;
        }
        closedir(d); fclose(nm);
        sleep(secs); on = 0; for (int i = 0; i < n; ++i) timer_delete(ids[i]);
        usleep(200000); copy("/proc/self/maps", "/logs/prof.maps");
        f = fopen("/logs/prof.raw", "w"); uint64_t w = used < WORDS ? used : WORDS; fwrite(buf, 8, w, f); fclose(f);
        f = fopen("/logs/prof.done", "w"); fprintf(f, "%d timers %d s\n", n, secs); fclose(f);
    }
    return 0;
}
__attribute__((constructor)) static void init(void) {
    char exe[256]; ssize_t k = readlink("/proc/self/exe", exe, 255); if (k < 0) return; exe[k] = 0;
    if (!strstr(exe, "worldserver")) return;
    pid = getpid(); pthread_t t; pthread_create(&t, 0, control, 0); pthread_detach(t);
}
