from pathlib import Path
import subprocess,tempfile
p=Path(__file__).parent
src=(p/'Sources/HuaKernel.h').read_text().replace('#include <sys/sysctl.h>','')
prefix=r'''
#include <stdint.h>
#include <string.h>
#include <stddef.h>
#include <assert.h>
static int calls=0, failFirst=0;
static uint64_t si[]={0,0xfffffff007004000ULL,0xfffffff007004000ULL};
static int mock_init(void){calls++;return (failFirst&&calls==1)||calls>2?-1:0;}
static uint32_t mock_read32(uint64_t addr){
 uint64_t a=addr-si[1];
 if(a==0)return 0xfeedfacf;if(a==16)return 1;if(a==20)return 24;
 if(a==32)return 0x1b;if(a==36)return 24;
 uint32_t uuid[]={0x8f0c2626,0xc2b057e5,0xaed2ce0c,0xcc66ca62};
 if(a>=40&&a<56)return uuid[(a-40)/4];return 0;
}
static uint64_t mock_read64(uint64_t a){return mock_read32(a);}
static int mock_sysctl(const char *name,void *out,size_t *n,void *v,size_t z){
 (void)v;(void)z;const char *s=!strcmp(name,"hw.machine")?"iPhone15,3":"20C65";
 if(*n<strlen(s)+1)return -1;strcpy(out,s);return 0;
}
static void *mock_open(const char *s,int f){(void)s;(void)f;return (void*)1;}
static void *mock_sym(void *h,const char *s){(void)h;
 if(!strcmp(s,"jbclient_initialize_primitives"))return (void*)mock_init;
 if(!strcmp(s,"kread32"))return (void*)mock_read32;
 if(!strcmp(s,"kread64"))return (void*)mock_read64;
 if(!strcmp(s,"gSystemInfo"))return si;return 0;
}
#define dlopen mock_open
#define dlsym mock_sym
#define sysctlbyname mock_sysctl
#define jbroot(x) (x)
'''
suffix=r'''
int main(void){
 assert(!hua_identity());assert(calls==1);assert(hua_primitivesReady);
 // Library rejects repeated successful setup; repeated gates must not invoke it.
 for(int i=0;i<100;i++)assert(!hua_identity());assert(calls==1);
 // A setup failure is transient and cannot mark mappings ready.
 hua_primitivesReady=0;calls=0;failFirst=1;
 assert(hua_identity()==78);assert(hua_initTransient);assert(!hua_primitivesReady);
 assert(!hua_identity());assert(calls==2);assert(hua_primitivesReady);
 for(int i=0;i<100;i++)assert(!hua_identity());assert(calls==2);
 // Already-ready mappings do NOT bypass live identity/base guard.
 si[2]=0;assert(hua_identity()==78);assert(!hua_initTransient);assert(calls==2);
 puts("PASS: actual HuaKernel identity mock: first-init failure, readonly recovery, 200 repeat gates, live base mismatch");
 return 0;
}
'''
with tempfile.TemporaryDirectory() as t:
 c=Path(t)/'test.c';exe=Path(t)/'test';c.write_text(prefix+src+suffix)
 subprocess.run(['cc','-std=gnu11',str(c),'-ldl','-o',str(exe)],check=True)
 subprocess.run([str(exe)],check=True)
