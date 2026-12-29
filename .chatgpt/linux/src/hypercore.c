#define _GNU_SOURCE
#include <ctype.h>
#include <dlfcn.h>
#include <errno.h>
#include <fcntl.h>
#include <inttypes.h>
#include <limits.h>
#include <stdatomic.h>
#include <pthread.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/prctl.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

#if !defined(__x86_64__) || !defined(__GLIBC__)
#error "Esta primeira versão é para GNU/Linux x86-64 com glibc."
#endif

#define SERVER "dontstarve_dedicated_server_nullrenderer_x64"
#define MS 1000000ULL
#define SECOND (1000ULL * MS)
#define COUNT 128u
#define MAX_PATH_KEY 320

/* O estado do cache é por thread. A época é compartilhada entre threads. */
typedef struct {
    uint64_t until, epoch;
    int version, kind;
    char path[MAX_PATH_KEY];
} Entry;
static pthread_key_t cache_key;

/* Alocação sob demanda evita reservar dezenas de KiB na pilha de cada thread.
 * Uma falha de memória simplesmente deixa a consulta seguir para a libc. */
static Entry *get_cache(void) {
    Entry *entries=pthread_getspecific(cache_key);
    if (entries) return entries;
    entries=calloc(COUNT,sizeof *entries);
    if (entries && pthread_setspecific(cache_key,entries)) {
        free(entries);
        return NULL;
    }
    return entries;
}
static _Atomic uint64_t epoch, last_report;
static struct {
    _Atomic uint64_t queries, hits, misses, sleeps, requested, elapsed, late_max;
} stats;
static struct {
    int cache, timer, profile, ttl, interval;
} conf = {0, 0, 0, 100, 30};
static _Atomic bool active;
static int (*orig_stat[2])(int,const char *,struct stat *);
static int (*orig_sleep)(const struct timespec *,struct timespec *);
static int (*orig_chdir)(const char *);
static int (*orig_fchdir)(int);

static uint64_t ns(void) {
    struct timespec t;
    if (clock_gettime(CLOCK_MONOTONIC, &t)) return 0;
    return (uint64_t)t.tv_sec * SECOND + (uint64_t)t.tv_nsec;
}

static void load_ini(FILE *f) {
    char line[1024];
    while (fgets(line, sizeof line, f)) {
        char *k=line;
        if (!strncmp(k,"\xef\xbb\xbf",3)) k+=3;
        while (isspace((unsigned char)*k)) k++;
        char *v=strchr(k,'=');
        if (!v || *k=='#' || *k==';') continue;
        char *end=v++;
        while (end>k && isspace((unsigned char)end[-1])) end--;
        *end=0;
        while (isspace((unsigned char)*v)) v++;
        if (!isdigit((unsigned char)*v)) continue;
        int n=0;
        while (isdigit((unsigned char)*v) && n<=86400) n=n*10+(*v++-'0');
        if (n>86400) continue;
        while (isspace((unsigned char)*v)) v++;
        if (*v && *v!=';' && *v!='#') continue;
        if (!strcmp(k,"enable_fs_neg_cache")) conf.cache=n==1;
        if (!strcmp(k,"enable_timer_boost")) conf.timer=n==1;
        if (!strcmp(k,"enable_profiler")) conf.profile=n==1;
        if (!strcmp(k,"linux_cache_ttl_ms") && n<=1000) conf.ttl=(int)n;
        if (!strcmp(k,"linux_report_seconds") && n<=86400) conf.interval=(int)n;
    }
}

static void report(const char *reason) {
    int saved=errno;
    uint64_t n=atomic_load(&stats.sleeps), r=atomic_load(&stats.requested);
    uint64_t t=atomic_load(&stats.elapsed);
    dprintf(STDERR_FILENO,"[dst-linux] %s consultas=%" PRIu64
        " evitadas=%" PRIu64 " ausencias=%" PRIu64
        " esperas=%" PRIu64 " pedido_us=%" PRIu64 " real_us=%" PRIu64
        " atraso_max_us=%" PRIu64 "\n",reason,
        atomic_load(&stats.queries),atomic_load(&stats.hits),atomic_load(&stats.misses),
        n,r/1000,t/1000,atomic_load(&stats.late_max)/1000);
    errno=saved;
}

static void periodic(uint64_t now) {
    if (!conf.interval) return;
    uint64_t prev=atomic_load_explicit(&last_report,memory_order_relaxed);
    if (now>prev && now-prev >= (uint64_t)conf.interval*SECOND &&
        atomic_compare_exchange_strong(&last_report,&prev,now)) report("parcial");
}

__attribute__((constructor)) static void start(void) {
    int saved=errno;
    orig_stat[0]=dlsym(RTLD_NEXT,"__xstat");
    orig_stat[1]=dlsym(RTLD_NEXT,"__lxstat");
    orig_sleep=dlsym(RTLD_NEXT,"nanosleep");
    orig_chdir=dlsym(RTLD_NEXT,"chdir");
    orig_fchdir=dlsym(RTLD_NEXT,"fchdir");
    char buf[PATH_MAX];
    ssize_t n=readlink("/proc/self/exe",buf,sizeof buf-1);
    if (n<=0 || n>=(ssize_t)sizeof buf-1) goto finish;
    buf[n]=0;
    const char *base=strrchr(buf,'/');
    if (!base || strcmp(base+1,SERVER)) goto finish;
    const char *cfg=getenv("DSTHC_INI");
    if (!cfg || !*cfg) cfg="dst_hypercore.ini";
    FILE *f=fopen(cfg,"r");
    if (!f) {
        dprintf(2,"[dst-linux] INI indisponível. Otimizações desativadas.\n");
        goto finish;
    }
    load_ini(f);
    if (ferror(f)) { fclose(f); goto finish; }
    fclose(f);
    conf.cache=conf.cache && conf.ttl>0 && orig_stat[0] && orig_stat[1] &&
               !pthread_key_create(&cache_key,free);
    long before=prctl(PR_GET_TIMERSLACK,0L,0L,0L,0L);
    if (conf.timer && before>1000)
        (void)prctl(PR_SET_TIMERSLACK,1000UL,0L,0L,0L);
    long after=prctl(PR_GET_TIMERSLACK,0L,0L,0L,0L);
    atomic_store(&last_report,ns());
    atomic_store(&active,true);
    if (conf.profile)
        dprintf(2,"[dst-linux] 0.1 cache=%d ttl_ms=%d slack_ns=%ld->%ld\n",
                conf.cache,conf.ttl,before,after);
finish:
    errno=saved;
}

__attribute__((destructor)) static void stop(void) {
    if (!atomic_exchange(&active,false)) return;
    if (conf.profile) report("final");
    /* O processo pode encerrar com outras threads vivas. A chave permanece
     * disponível para que os respectivos destrutores liberem seus caches. */
    if (conf.cache) {
        void *old=pthread_getspecific(cache_key);
        if (old && !pthread_setspecific(cache_key,NULL)) free(old);
    }
}

/* Aceita apenas consultas de recursos relativos do jogo. Nunca trata caminhos
 * absolutos, travessias internas, arquivos de configuração ou saves. */
static bool resource(const char *p) {
    if (!p || !*p || *p=='/') return false;
    if (!strncmp(p,"./",2)) p+=2;
    if (!strncmp(p,"../",3)) {
        p+=3;
        if (strncmp(p,"data/",5) && strncmp(p,"mods/",5)) return false;
    }
    if (strstr(p,"/../") || strstr(p,"//")) return false;
    static const char *const roots[]={"data/","mods/","scripts/","anim/",
        "images/","shaders/","sound/","fonts/","bigportraits/","minimap/",
        "levels/","databundles/"};
    const char *ext=strrchr(p,'.');
    if (!ext || (strcmp(ext,".lua") && strcmp(ext,".tex") && strcmp(ext,".xml")
       && strcmp(ext,".ksh") && strcmp(ext,".zip") && strcmp(ext,".fsb")
       && strcmp(ext,".fev") && strcmp(ext,".ttf") && strcmp(ext,".png"))) return false;
    for (size_t j=0;j<sizeof roots/sizeof *roots;j++)
        if (!strncmp(p,roots[j],strlen(roots[j]))) return true;
    return false;
}

static int query(int kind,int ver,const char *p,struct stat *st) {
    if (!orig_stat[kind]) return fstatat(AT_FDCWD,p,st,kind?AT_SYMLINK_NOFOLLOW:0);
    if (!atomic_load_explicit(&active,memory_order_acquire) || !conf.cache ||
        !p || !st || strnlen(p,MAX_PATH_KEY)>=MAX_PATH_KEY || !resource(p))
        return orig_stat[kind](ver,p,st);
    int saved=errno;
    Entry *cache=get_cache();
    if (!cache) {
        errno=saved;
        return orig_stat[kind](ver,p,st);
    }
    uint32_t hash=2166136261u;
    for (const unsigned char *q=(const unsigned char *)p;*q;q++) hash=(hash ^ *q)*16777619u;
    Entry *entry=&cache[hash % COUNT];
    uint64_t gen=atomic_load(&epoch),now=ns();
    if (conf.profile) {
        atomic_fetch_add_explicit(&stats.queries,1,memory_order_relaxed);
        periodic(now);
    }
    if (now && entry->until>now && entry->epoch==gen && entry->kind==kind &&
        entry->version==ver && !strcmp(entry->path,p) && gen==atomic_load(&epoch)) {
        if (conf.profile) atomic_fetch_add_explicit(&stats.hits,1,memory_order_relaxed);
        errno=ENOENT;
        return -1;
    }
    errno=saved;
    int rc=orig_stat[kind](ver,p,st);
    int err=errno;
    if (rc<0 && err==ENOENT && now && gen==atomic_load(&epoch)) {
        entry->epoch=gen;
        entry->version=ver;
        entry->kind=kind;
        strcpy(entry->path,p);
        entry->until=now+(uint64_t)conf.ttl*MS;
        if (conf.profile) atomic_fetch_add_explicit(&stats.misses,1,memory_order_relaxed);
    }
    errno=err;
    return rc;
}

int __xstat(int v,const char *p,struct stat *st) { return query(0,v,p,st); }
int __lxstat(int v,const char *p,struct stat *st) { return query(1,v,p,st); }

int chdir(const char *p) {
    if (!orig_chdir) orig_chdir=dlsym(RTLD_NEXT,"chdir");
    if (!orig_chdir) { errno=ENOSYS; return -1; }
    int rc=orig_chdir(p);
    if (rc==0) atomic_fetch_add(&epoch,1);
    return rc;
}
int fchdir(int fd) {
    if (!orig_fchdir) orig_fchdir=dlsym(RTLD_NEXT,"fchdir");
    if (!orig_fchdir) { errno=ENOSYS; return -1; }
    int rc=orig_fchdir(fd);
    if (rc==0) atomic_fetch_add(&epoch,1);
    return rc;
}

int nanosleep(const struct timespec *req,struct timespec *rem) {
    if (!orig_sleep) {
        int err=clock_nanosleep(CLOCK_MONOTONIC,0,req,rem);
        if (err) { errno=err; return -1; }
        return 0;
    }
    if (!atomic_load(&active) || !conf.profile) return orig_sleep(req,rem);
    int saved=errno;
    uint64_t begin=ns();
    errno=saved;
    int rc=orig_sleep(req,rem);
    int err=errno;
    uint64_t end=ns();
    if (!rc && begin && end>=begin) {
        uint64_t want=(uint64_t)req->tv_sec*SECOND+(uint64_t)req->tv_nsec;
        uint64_t took=end-begin,late=took>want?took-want:0;
        atomic_fetch_add(&stats.sleeps,1);
        atomic_fetch_add(&stats.requested,want);
        atomic_fetch_add(&stats.elapsed,took);
        uint64_t peak=atomic_load(&stats.late_max);
        while (late>peak && !atomic_compare_exchange_weak(&stats.late_max,&peak,late)) {}
        periodic(end);
    }
    errno=err;
    return rc;
}
