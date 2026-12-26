// test only: loads libmain.so (bionic, arm64) into a glibc arm64 process and runs SDL_main with a fake Java environment
#define _GNU_SOURCE
#include <elf.h>
#include <dlfcn.h>
#include <link.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <pthread.h>
#include <semaphore.h>
#include <sys/mman.h>
#include <unistd.h>
#include <errno.h>
#include <locale.h>
#include <wchar.h>
#include <stdarg.h>
#include <time.h>
#include <signal.h>
#include <sched.h>
static uint8_t* base; static Elf64_Ehdr* eh; static Elf64_Phdr* ph; static const char* assets;
/* bionic's pthread objects are smaller than glibc's and only 4-byte aligned: the real ones live in a table by address */
typedef struct { void*k; void*v; } Ent; static Ent tab[1<<18]; static volatile int tl;
static void** slot(void*k){ size_t h=((uintptr_t)k>>2)*0x9E3779B97F4A7C15ull>>46; while(tab[h].k&&tab[h].k!=k) h=(h+1)&((1<<18)-1); tab[h].k=k; return &tab[h].v; }
#define LK while(__atomic_exchange_n(&tl,1,__ATOMIC_ACQUIRE)) sched_yield();
#define UL __atomic_store_n(&tl,0,__ATOMIC_RELEASE);
static void put(void*k,void*v){ LK *slot(k)=v; UL }
#define SH(T,INIT) static T* sh_##T(void* p){ LK void**s=slot(p); T* n=*s; if(!n){ int o; memcpy(&o,p,4); n=calloc(1,sizeof(T)+64); INIT; *s=n; } UL return n; }
static void minit(pthread_mutex_t*m,int rec){ pthread_mutexattr_t a; pthread_mutexattr_init(&a); if(rec) pthread_mutexattr_settype(&a,PTHREAD_MUTEX_RECURSIVE); pthread_mutex_init(m,&a); }
SH(pthread_mutex_t, minit(n,(o&0xC000)==0x4000))
SH(pthread_cond_t, pthread_cond_init(n,0))
SH(pthread_rwlock_t, pthread_rwlock_init(n,0))
SH(sem_t, sem_init(n,0,0))
SH(pthread_attr_t, pthread_attr_init(n))
int bx_pthread_mutex_init(void*m,const long*a){ pthread_mutex_t*n=calloc(1,sizeof *n+64); minit(n,a&&(*a&3)==1); put(m,n); return 0; }
int bx_pthread_mutex_destroy(void*m){ return 0; }
int bx_pthread_mutex_lock(void*m){ return pthread_mutex_lock(sh_pthread_mutex_t(m)); }
int bx_pthread_mutex_trylock(void*m){ return pthread_mutex_trylock(sh_pthread_mutex_t(m)); }
int bx_pthread_mutex_unlock(void*m){ return pthread_mutex_unlock(sh_pthread_mutex_t(m)); }
int bx_pthread_mutexattr_init(long*a){ *a=0; return 0; } int bx_pthread_mutexattr_settype(long*a,int t){ *a=t; return 0; }
int bx_pthread_cond_init(void*c,void*a){ put(c,0); sh_pthread_cond_t(c); return 0; } int bx_pthread_cond_destroy(void*c){ return 0; }
int bx_pthread_cond_wait(void*c,void*m){ return pthread_cond_wait(sh_pthread_cond_t(c),sh_pthread_mutex_t(m)); }
int bx_pthread_cond_timedwait(void*c,void*m,const struct timespec*t){ return pthread_cond_timedwait(sh_pthread_cond_t(c),sh_pthread_mutex_t(m),t); }
int bx_pthread_cond_signal(void*c){ return pthread_cond_signal(sh_pthread_cond_t(c)); } int bx_pthread_cond_broadcast(void*c){ return pthread_cond_broadcast(sh_pthread_cond_t(c)); }
int bx_pthread_rwlock_init(void*c,void*a){ put(c,0); sh_pthread_rwlock_t(c); return 0; } int bx_pthread_rwlock_destroy(void*c){ return 0; }
#define RW(n) int bx_pthread_rwlock_##n(void*c){ return pthread_rwlock_##n(sh_pthread_rwlock_t(c)); }
RW(rdlock) RW(wrlock) RW(tryrdlock) RW(trywrlock) RW(unlock)
int bx_sem_init(void*s,int p,unsigned v){ sem_t*n=calloc(1,sizeof *n); sem_init(n,0,v); put(s,n); return 0; } int bx_sem_destroy(void*s){ return 0; }
int bx_sem_wait(void*s){ return sem_wait(sh_sem_t(s)); } int bx_sem_trywait(void*s){ return sem_trywait(sh_sem_t(s)); } int bx_sem_timedwait(void*s,const struct timespec*t){ return sem_timedwait(sh_sem_t(s),t); }
int bx_sem_post(void*s){ return sem_post(sh_sem_t(s)); } int bx_sem_getvalue(void*s,int*v){ return sem_getvalue(sh_sem_t(s),v); }
int bx_pthread_attr_init(void*a){ put(a,0); sh_pthread_attr_t(a); return 0; } int bx_pthread_attr_destroy(void*a){ return 0; }
int bx_pthread_attr_setstacksize(void*a,size_t n){ return pthread_attr_setstacksize(sh_pthread_attr_t(a),n); } int bx_pthread_attr_getstacksize(void*a,size_t*n){ return pthread_attr_getstacksize(sh_pthread_attr_t(a),n); }
int bx_pthread_attr_setdetachstate(void*a,int n){ return pthread_attr_setdetachstate(sh_pthread_attr_t(a),n); }
int bx_pthread_attr_setschedpolicy(void*a,int n){ return 0; } int bx_pthread_attr_getschedparam(void*a,void*n){ memset(n,0,4); return 0; } int bx_pthread_attr_setschedparam(void*a,void*n){ return 0; }
int bx_pthread_create(pthread_t*t,void*a,void*(*f)(void*),void*p){ return pthread_create(t,a?sh_pthread_attr_t(a):0,f,p); }
int* bx___errno(void){ return &errno; }
int bx___register_atfork(void*a,void*b,void*c,void*d){ return 0; }
int bx___cxa_atexit(void*f,void*a,void*d){ return 0; } void bx___cxa_finalize(void*d){}
size_t bx___ctype_get_mb_cur_max(void){ return 4; }
char* bx___gnu_strerror_r(int e,char*b,size_t n){ return strerror_r(e,b,n); }
int bx___system_property_get(const char*n,char*v){ strcpy(v,"33"); return 2; }
void bx_android_set_abort_message(const char*m){ fprintf(stderr,"ABORT %s\n",m); }
int bx___android_log_print(int p,const char*t,const char*f,...){ va_list a; va_start(a,f); fprintf(stderr,"[%s] ",t); vfprintf(stderr,f,a); fputc('\n',stderr); va_end(a); return 0; }
int bx___android_log_write(int p,const char*t,const char*m){ fprintf(stderr,"[%s] %s\n",t,m); return 0; }
long bx_sysconf(int n){ switch(n){ case 39: case 40: return sysconf(_SC_PAGESIZE); case 96: return sysconf(_SC_NPROCESSORS_CONF); case 97: return sysconf(_SC_NPROCESSORS_ONLN); case 98: return sysconf(_SC_PHYS_PAGES); default: fprintf(stderr,"sysconf %d\n",n); return -1; } }
int bx_sigaction(int s,void*a,void*b){ return 0; } int bx_pthread_sigmask(int h,void*a,void*b){ return 0; }
int bx_sigemptyset(void*a){ return 0; } int bx_sigaddset(void*a,int s){ return 0; }
void* bx_newlocale(int m,const char*n,void*b){ return newlocale(LC_ALL_MASK,"C.UTF-8",(locale_t)0); }
int bx_dl_iterate_phdr(int(*cb)(struct dl_phdr_info*,size_t,void*),void*d){ struct dl_phdr_info i={0}; i.dlpi_addr=(uintptr_t)base; i.dlpi_name="libmain.so"; i.dlpi_phdr=ph; i.dlpi_phnum=eh->e_phnum; i.dlpi_adds=1; int r=cb(&i,sizeof i,d); return r?r:dl_iterate_phdr((void*)cb,d); }
/* assets */
void* bx_AAssetManager_fromJava(void*e,void*o){ return (void*)1; }
void* bx_AAssetManager_open(void*m,const char*n,int mode){ char p[4096]; if(strstr(n,"..")||n[0]=='/'||strstr(n,"//")){ fprintf(stderr,"asset path not allowed: %s\n",n); return 0; } snprintf(p,sizeof p,"%s/%s",assets,n); FILE*f=fopen(p,"rb"); if(!f) fprintf(stderr,"asset missing: %s\n",n); return f; }
int bx_AAsset_read(void*f,void*b,size_t n){ return (int)fread(b,1,n,f); } long bx_AAsset_seek64(void*f,long o,int w){ if(fseek(f,o,w)) return -1; return ftell(f); }
long bx_AAsset_getLength64(void*f){ long p=ftell(f); fseek(f,0,SEEK_END); long n=ftell(f); fseek(f,p,SEEK_SET); return n; } void bx_AAsset_close(void*f){ fclose(f); }
/* a Java environment where every method id is its name and every string is a char pointer */
static void* jt[240]; static void** env=jt; static void* vt[8]; static void** vm=vt; static const char* store="/tmp/tb-android-store";
static void* zero(){ return 0; } static void* obj(){ return (void*)"object"; } static int ver(){ return 0x10004; }
static void* newref(void*e,void*o){ return o; } static void* cls(void*e,const char*n){ return (void*)n; }
static void* mid(void*e,void*c,const char*n,const char*s){ return (void*)n; }
static void* callo(void*e,void*o,const char*m,...){ if(!strcmp(m,"getCanonicalPath")||!strcmp(m,"getPath")||!strcmp(m,"getAbsolutePath")) return (void*)store; if(!strcmp(m,"getPreferredLocales")) return "de_DE"; return (void*)"object"; }
static int calli(void*e,void*o,const char*m,...){ return 0; }
static const char* utf(void*e,void*s,char*c){ if(c)*c=0; return s; }
typedef struct { const char*n,*s; void*f; } NM;
static int regn(void*e,void*c,NM*m,int n){ fprintf(stderr,"RegisterNatives %s %d\n",(char*)c,n); for(int i=0;i<n;i++) if(!strcmp(m[i].n,"nativeSetupJNI")||!strcmp(m[i].n,"nativeInitMainThread")) ((void(*)(void*,void*))m[i].f)(e,c); return 0; }
static int getenv_(void*v,void**e,int ve){ *e=&env; return 0; } static int attach(void*v,void**e,void*a){ *e=&env; return 0; }
static void setupjni(){ for(int i=0;i<240;i++) jt[i]=zero; jt[4]=ver; jt[6]=cls; jt[21]=newref; jt[25]=newref; jt[31]=obj; jt[33]=mid; jt[34]=callo; jt[49]=calli; jt[37]=calli; jt[113]=mid; jt[114]=callo; jt[117]=calli; jt[129]=calli; jt[94]=mid; jt[144]=mid; jt[95]=callo; jt[167]=cls; jt[169]=utf; jt[215]=regn; for(int i=0;i<8;i++) vt[i]=zero; vt[4]=attach; vt[6]=getenv_; }
static void missing(){ fprintf(stderr,"call of a missing function\n"); abort(); }
int main(int argc,char**argv){
  FILE*f=fopen(argv[1],"rb"); assets=argv[2]; fseek(f,0,SEEK_END); long n=ftell(f); rewind(f); uint8_t*d=malloc(n); fread(d,1,n,f); eh=(void*)d; ph=(void*)(d+eh->e_phoff);
  size_t top=0; for(int i=0;i<eh->e_phnum;i++) if(ph[i].p_type==PT_LOAD) top=ph[i].p_vaddr+ph[i].p_memsz; top=(top+65535)&~65535ul;
  base=mmap(0,top,PROT_READ|PROT_WRITE|PROT_EXEC,MAP_PRIVATE|MAP_ANONYMOUS,-1,0); Elf64_Dyn*dy=0;
  for(int i=0;i<eh->e_phnum;i++){ if(ph[i].p_type==PT_LOAD) memcpy(base+ph[i].p_vaddr,d+ph[i].p_offset,ph[i].p_filesz); if(ph[i].p_type==PT_DYNAMIC) dy=(void*)(base+ph[i].p_vaddr); }
  uint64_t t[64]={0}; for(;dy->d_tag;dy++) if(dy->d_tag<64) t[dy->d_tag]=dy->d_un.d_val;
  Elf64_Sym*sy=(void*)(base+t[DT_SYMTAB]); char*st=(char*)base+t[DT_STRTAB]; void*self=dlopen(0,RTLD_NOW); int miss=0;
  uint64_t rl[2][2]={{t[DT_RELA],t[DT_RELASZ]},{t[DT_JMPREL],t[DT_PLTRELSZ]}};
  for(int k=0;k<2;k++) for(Elf64_Rela*r=(void*)(base+rl[k][0]),*e=(void*)(base+rl[k][0]+rl[k][1]);r<e;r++){ uint64_t*p=(void*)(base+r->r_offset); int ty=ELF64_R_TYPE(r->r_info); if(ty==R_AARCH64_RELATIVE){ *p=(uint64_t)base+r->r_addend; continue; }
    Elf64_Sym*s=&sy[ELF64_R_SYM(r->r_info)]; char*nm=st+s->st_name; uint64_t a; if(s->st_shndx) a=(uint64_t)base+s->st_value; else { char b[256]; snprintf(b,256,"bx_%s",nm); void*q=dlsym(self,b); if(!q) q=dlsym(RTLD_DEFAULT,nm); if(!q){ if(strncmp(nm,"gl",2)&&strncmp(nm,"ANative",7)) fprintf(stderr,"unresolved %s\n",nm); q=missing; miss++; } a=(uint64_t)q; }
    if(ty!=R_AARCH64_GLOB_DAT&&ty!=R_AARCH64_JUMP_SLOT&&ty!=R_AARCH64_ABS64){ fprintf(stderr,"reloc type %d\n",ty); return 1; } *p=a+r->r_addend; }
  __builtin___clear_cache((char*)base,(char*)base+top);
  void(**ia)(int,char**,char**)=(void*)(base+t[DT_INIT_ARRAY]); for(size_t i=0;i<t[DT_INIT_ARRAYSZ]/8;i++) { fprintf(stderr,"ctor %zu %lx\n",i,(long)((char*)ia[i]-(char*)base)); ia[i](argc,argv,environ); }
  fprintf(stderr,"constructors done, %d GL/window functions stubbed\n",miss); setupjni(); int(*onl)(void*,void*)=0,(*sdlmain)(int,char**)=0;
  uint32_t*hash=(void*)(base+t[DT_HASH]); for(uint32_t i=0;i<hash[1];i++){ if(!sy[i].st_shndx) continue; if(!strcmp(st+sy[i].st_name,"JNI_OnLoad")) onl=(void*)(base+sy[i].st_value); if(!strcmp(st+sy[i].st_name,"SDL_main")) sdlmain=(void*)(base+sy[i].st_value); }
  fprintf(stderr,"JNI_OnLoad -> %x\n",onl(&vm,0)); argv[2]="app_process"; int r=sdlmain(argc-2,argv+2); fprintf(stderr,"SDL_main -> %d\n",r); fflush(0); _exit(r); }
