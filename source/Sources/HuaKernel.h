// Only live-verified offsets for iPhone15,3 / 20C65 / the exact LC_UUID below.
// Facts: runtime-0.2/LIVE-BREAKTHROUGH.md. No scan/fallback to other kernels.
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <dlfcn.h>
#include <unistd.h>
#include <sys/sysctl.h>
#include <sys/file.h>
#include <fcntl.h>
static uint32_t(*R32)(uint64_t);static uint64_t(*R64)(uint64_t);
static uint64_t B;static void*H;
static char hua_kernelError[512];
// Mapping setup is not an identity check. Never call non-idempotent setup again
// after success; every write transaction still checks the live identity below.
static int hua_primitivesReady=0;
static int hua_initTransient=0;
#define HuaReject(...) do{snprintf(hua_kernelError,sizeof(hua_kernelError),__VA_ARGS__);fprintf(stderr,"%s\n",hua_kernelError);return 78;}while(0)
typedef struct{const char*name;uint32_t off;int width;uint64_t goal,old;} Item;
static Item P[]={
 {"config",0x3333180,4,5,0},
 {"reclaim_threshold",0x3333218,8,UINT64_MAX,0},
 {"reclaim_minimum",0x3333220,8,UINT64_MAX,0},
 {"swap_all_apps",0x3370a38,4,1,0},
 {"freeze_private_shared_pages_ratio",0x33157b8,4,0,0},
 {"freeze_max_candidate_band",0x33159f0,4,40,0},
 {"freeze_min_processes",0x33157a8,4,0,0},
 {"freeze_pages_min",0x3370b20,4,64,0},
 {"freeze_pages_max",0x33708fc,4,2147483647,0},
 {"freeze_processes_max",0x3370b2c,4,32,0},
 {"sysprocs_idle_delay_time",0x3370860,8,0,0},
 {"apps_idle_delay_time",0x33709d0,8,0,0}};
#define COUNT (sizeof(P)/sizeof(P[0]))
static int u32sys(const char*k,uint32_t*out){size_t n=4;return sysctlbyname(k,out,&n,0,0)||n!=4;}
static uint64_t readitem(Item*p){return p->width==4?R32(B+p->off):R64(B+p->off);}
static int hua_identity(void){
 hua_initTransient=0;
 char m[64]={0},b[64]={0};size_t n=sizeof(m);
 if(sysctlbyname("hw.machine",m,&n,0,0))HuaReject("gate: cannot read model");
 n=sizeof(b);if(sysctlbyname("kern.osversion",b,&n,0,0))HuaReject("gate: cannot read build");
 if(strcmp(m,"iPhone15,3")||strcmp(b,"20C65"))HuaReject("gate: unsupported %s / %s",m,b);
 if(!H)H=dlopen(jbroot("/basebin/libjailbreak.dylib"),RTLD_NOW);
 if(!H)HuaReject("gate: libjailbreak dlopen: %s",dlerror());
 int(*init)(void)=dlsym(H,"jbclient_initialize_primitives");R32=dlsym(H,"kread32");R64=dlsym(H,"kread64");uint64_t*si=dlsym(H,"gSystemInfo");
 if(!init||!R32||!R64||!si)HuaReject("gate: required libjailbreak read symbol missing");
 if(!hua_primitivesReady){int rc=init();if(rc){hua_initTransient=1;HuaReject("gate: initialize_primitives rc=%d (no writes; explicit config-event retry only)",rc);}hua_primitivesReady=1;}
 B=0xfffffff007004000ULL+si[0];
 if(si[1]!=0xfffffff007004000ULL||si[2]!=B||R32(B)!=0xfeedfacf)HuaReject("gate: static/collection base or Mach-O magic mismatch");
 const unsigned char uuid[]={0x26,0x26,0x0c,0x8f,0xe5,0x57,0xb0,0xc2,0x0c,0xce,0xd2,0xae,0x62,0xca,0x66,0xcc};
 uint32_t nc=R32(B+16),bytes=R32(B+20);uint64_t p=B+32,end=p+bytes;int found=0;
 if(!nc||nc>256||bytes>1024*1024||bytes<8*nc)HuaReject("gate: invalid load-command bounds");
 for(unsigned i=0;i<nc;i++){
  if(p+8>end)HuaReject("gate: load command out of bounds");
  uint32_t c=R32(p),s=R32(p+4);if(s<8||s>65536||p+s>end)HuaReject("gate: invalid load-command size");
  if(c==0x1b){if(s!=24)HuaReject("gate: malformed UUID command");
   for(int q=0;q<16;q++)if(((R32(p+8+(q&~3))>>(8*(q&3)))&255)!=uuid[q])HuaReject("gate: LC_UUID mismatch byte %d",q);found++;}p+=s;
 }
 if(found!=1||p!=end)HuaReject("gate: absent/duplicate UUID or command-size mismatch");
 return 0;
}
// Freeze membership is explicit. Off never writes or requires freeze/idle validation.
static int hua_managed(unsigned i,int freeze){return i<4||freeze;}
static int hua_idlecheck(unsigned i){
 char key[128];snprintf(key,sizeof(key),"kern.memorystatus_%s",P[i].name);
 uint32_t seconds=0;if(u32sys(key,&seconds))HuaReject("preflight: idle seconds sysctl unavailable or wrong width %s",key);
 uint64_t freq=R32(B+0x3308000),ticks=readitem(&P[i]);
 if(freq!=24000000ULL||ticks/freq!=seconds||ticks%freq)HuaReject("preflight: idle tick/seconds mismatch %s ticks=%llu seconds=%u freq=%llu",key,(unsigned long long)ticks,seconds,(unsigned long long)freq);
 return 0;
}
static int hua_verify(int freeze){
 uint32_t conf=R32(B+0x3333180),files=R32(B+0x3333184);
 if(conf<1||conf>64||files>conf)HuaReject("preflight: config=%u actual_files=%u invalid",conf,files);
 uint64_t chunk=R64(B+0x3333208),hi=R64(B+0x3333210),a=R64(B+0x3333218),b=R64(B+0x3333220);
 if(chunk!=262144||hi!=256||!((a==870&&b==665)||(a==UINT64_MAX&&b==UINT64_MAX)))HuaReject("preflight: swap layout/reclaim mismatch chunk=%llu hi=%llu a=%llu b=%llu",(unsigned long long)chunk,(unsigned long long)hi,(unsigned long long)a,(unsigned long long)b);
 for(unsigned i=3;i<10;i++){if(!hua_managed(i,freeze))continue;char key[128];snprintf(key,sizeof(key),"kern.memorystatus_%s",P[i].name);uint32_t v;
  if(u32sys(key,&v))HuaReject("preflight: sysctl unavailable %s",key);
  uint64_t live=readitem(&P[i]);if(live!=v)HuaReject("preflight: %s off=0x%x live=%llu sysctl=%u",P[i].name,P[i].off,(unsigned long long)live,v);
 }
 if(freeze)for(unsigned i=10;i<COUNT;i++)if(hua_idlecheck(i))return 78;
 uint32_t d;if(u32sys("kern.memorystatus_max_freeze_demotions_daily",&d))HuaReject("preflight: demotions sysctl unavailable");
 if(d!=R32(B+0x337090c)||d!=2)HuaReject("preflight: demotions=%u kernel=%u; required preserve=2",d,R32(B+0x337090c));
 return 0;
}
static int hua_apply(int files,int swap,int freeze){
 if(hua_verify(freeze))return 78;
 if((uint32_t)files<R32(B+0x3333184))HuaReject("preflight: refuse shrink %d below actual_files=%u",files,R32(B+0x3333184));
 P[0].goal=files;P[3].goal=swap;
 for(unsigned i=0;i<COUNT;i++)if(hua_managed(i,freeze))P[i].old=readitem(&P[i]);
 for(unsigned i=0;i<COUNT;i++)if(hua_managed(i,freeze)&&readitem(&P[i])!=P[i].old)HuaReject("preflight: concurrent value change %s",P[i].name);
 void(*W32)(uint64_t,uint32_t)=dlsym(H,"kwrite32");void(*W64)(uint64_t,uint64_t)=dlsym(H,"kwrite64");
 if(!W32||!W64)HuaReject("apply: missing write primitives, no writes");
 for(unsigned i=0;i<COUNT;i++){
  if(!hua_managed(i,freeze))continue;
  uint64_t now=readitem(&P[i]);if(now!=P[i].old)HuaReject("PARTIAL: concurrent update before %s; stopped without rollback",P[i].name);
  if(P[i].old==P[i].goal)continue;
  if(P[i].width==4)W32(B+P[i].off,(uint32_t)P[i].goal);else W64(B+P[i].off,P[i].goal);
  now=readitem(&P[i]);if(now!=P[i].goal)HuaReject("PARTIAL: %s readback=%llu expected=%llu; stopped without rollback",P[i].name,(unsigned long long)now,(unsigned long long)P[i].goal);
 }
 for(unsigned i=0;i<COUNT;i++)if(hua_managed(i,freeze)&&readitem(&P[i])!=P[i].goal)HuaReject("POSTFLIGHT: target drift %s; stopped without rollback",P[i].name);
 return hua_verify(freeze);
}
