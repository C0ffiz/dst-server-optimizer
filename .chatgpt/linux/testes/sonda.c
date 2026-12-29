#define _GNU_SOURCE
#include <assert.h>
#include <errno.h>
#include <fcntl.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>
extern int __xstat(int,const char *,struct stat *);
extern int __lxstat(int,const char *,struct stat *);
static void missing(const char *path) {
    struct stat st;
    errno=0;
    assert(__xstat(1,path,&st)==-1 && errno==ENOENT);
}
static void create(const char *path) {
    int f=open(path,O_CREAT|O_EXCL|O_WRONLY,0600);
    assert(f>=0 && close(f)==0);
}
static void exists(const char *path) {
    struct stat st;
    assert(!__xstat(1,path,&st) && S_ISREG(st.st_mode));
}
static uint64_t now(void) {
    struct timespec t;
    assert(!clock_gettime(CLOCK_MONOTONIC,&t));
    return (uint64_t)t.tv_sec*1000000000+t.tv_nsec;
}
static void *thread_check(void *unused) {
    (void)unused;
    for(int j=0;j<100;j++) missing("mods/ausente.lua");
    return NULL;
}
int main(int argc, char **argv) {
    assert(argc>1);
    if (!strcmp(argv[1],"args")) {
        for(int i=2;i<argc;i++) printf("<%s>",argv[i]);
        return 0;
    }
    if (!strcmp(argv[1],"bench")) {
        uint64_t start=now();
        for(int j=0;j<200000;j++) missing("mods/ausente.lua");
        printf("%.0f ns/consulta\n",(double)(now()-start)/200000);
        return 0;
    }
    assert(argc==3 && !chdir(argv[2]));
    assert(!mkdir("mods",0700) && !mkdir("saves",0700));
    struct stat st;
    const char *p="mods/prova.lua";
    missing(p); missing(p);
    create(p);
    if (!strcmp(argv[1],"off")) { exists(p); return 0; }
    missing(p);
    assert(!__lxstat(1,p,&st));
    struct timespec ts={0,160000000};
    assert(!nanosleep(&ts,NULL));
    exists(p);
    missing("saves/mundo.lua"); create("saves/mundo.lua"); exists("saves/mundo.lua");
    missing("mods/cluster.ini"); create("mods/cluster.ini"); exists("mods/cluster.ini");
    missing("mods/../saves/t.lua"); create("saves/t.lua"); exists("mods/../saves/t.lua");
    assert(!symlink("nao_existe","mods/link.lua"));
    missing("mods/link.lua");
    assert(!__lxstat(1,"mods/link.lua",&st) && S_ISLNK(st.st_mode));
    assert(__xstat(1,"mods/prova.lua/abc.lua",&st)<0 && errno==ENOTDIR);
    int dir=open(".",O_DIRECTORY|O_RDONLY);
    assert(dir>=0);
    missing("mods/a.lua");
    assert(!mkdir("outro",0700) && !chdir("outro") && !mkdir("mods",0700));
    create("mods/a.lua"); exists("mods/a.lua"); missing(p);
    assert(!fchdir(dir) && !close(dir)); exists(p);
    pthread_t pool[4];
    for(int i=0;i<4;i++) assert(!pthread_create(&pool[i],NULL,thread_check,NULL));
    for(int i=0;i<4;i++) assert(!pthread_join(pool[i],NULL));
    return 0;
}
