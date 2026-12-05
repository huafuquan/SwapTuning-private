from pathlib import Path
import subprocess,tempfile,shutil
p=Path(__file__).parent
src=(p/'Sources/HuaKernel.h').read_text().replace('#include <sys/sysctl.h>','')
prefix=r'''
#include <stdint.h>
#include <stddef.h>
#include <assert.h>
#include <stdio.h>
#include <string.h>
static uint64_t memory[16],base=0xfffffff007004000ULL;static int writes,freezeWrites,badWidth,badSys,badRead;
static uint32_t offs[]={0x3333180,0x3333218,0x3333220,0x3370a38,0x33157b8,0x33159f0,0x33157a8,0x3370b20,0x33708fc,0x3370b2c,0x3370860,0x33709d0};
static int indexof(uint64_t a){for(int i=0;i<12;i++)if(a-base==offs[i])return i;return -1;}
static uint64_t rr(uint64_t a){int i=indexof(a);if(i>=0)return memory[i];switch(a-base){case 0x3333184:return 3;case 0x3333208:return 262144;case 0x3333210:return 256;case 0x337090c:return 2;case 0x3308000:return 24000000;}return 0;}
static uint32_t r32(uint64_t a){return rr(a);}static uint64_t r64(uint64_t a){return rr(a);}
static void writeval(uint64_t a,uint64_t v,int width){int i=indexof(a);assert(i>=0);assert(width==(i==1||i==2||i>=10?8:4));writes++;if(i>=4)freezeWrites++;if(!(badRead&&i==5))memory[i]=v;}
static void w32(uint64_t a,uint32_t v){writeval(a,v,4);}static void w64(uint64_t a,uint64_t v){writeval(a,v,8);}
static void *sym(void*h,const char*s){(void)h;if(!strcmp(s,"kwrite32"))return(void*)w32;if(!strcmp(s,"kwrite64"))return(void*)w64;return 0;}
static int sys(const char*k,void*out,size_t*n,void*v,size_t z){(void)v;(void)z;assert(*n==4);uint32_t x=0;
 const char*names[]={"swap_all_apps","freeze_private_shared_pages_ratio","freeze_max_candidate_band","freeze_min_processes","freeze_pages_min","freeze_pages_max","freeze_processes_max","sysprocs_idle_delay_time","apps_idle_delay_time"};
 int i;for(i=0;i<9;i++)if(strstr(k,names[i]))break;
 if(i<9){if(badSys&&i>0)return -1;x=memory[i+3];if(i>=7)x=memory[i+3]/24000000;}else if(strstr(k,"demotions"))x=2;else return -1;
 if(badWidth)*n=8;*(uint32_t*)out=x;return 0;}
#define sysctlbyname sys
#define dlsym sym
#define jbroot(x) (x)
'''
suffix=r'''
static void reset(void){uint64_t initial[]={5,870,665,0,2,20,4,512,196608,20,240000000,240000000};memcpy(memory,initial,sizeof(initial));B=base;R32=r32;R64=r64;H=(void*)1;writes=freezeWrites=badWidth=badSys=badRead=0;}
int main(void){reset();badSys=1;assert(!hua_apply(5,1,0));assert(freezeWrites==0&&memory[4]==2&&memory[10]==240000000);puts("PASS off zero freeze/idle writes and independent freeze sysctl failures");
 reset();assert(!hua_apply(5,1,1));assert(freezeWrites==8);assert(memory[4]==0&&memory[5]==40&&memory[6]==0&&memory[7]==64&&memory[8]==2147483647&&memory[9]==32&&memory[10]==0&&memory[11]==0);puts("PASS on exact 6 existing +2 new targets, strict 32/64 writes and postflight sysctl seconds 0");
 freezeWrites=0;assert(!hua_apply(8,0,0));assert(!freezeWrites&&memory[5]==40&&memory[10]==0);puts("PASS flip off retains previous values; capacity and swapall independent");
 reset();badWidth=1;assert(hua_apply(5,1,1)==78&&writes==0);puts("PASS incorrect sysctl width rejected before write");
 reset();memory[10]++;assert(hua_apply(5,1,1)==78&&writes==0);puts("PASS tick fractional seconds rejected");
 reset();badRead=1;assert(hua_apply(5,1,1)==78&&freezeWrites==2&&memory[6]==4);puts("PASS readback failure stops transaction with partial evidence no blind rollback");return 0;}
'''
with tempfile.TemporaryDirectory() as t:
 c=Path(t)/'test.c';e=Path(t)/'test';c.write_text(prefix+src+suffix)
 subprocess.run([shutil.which('clang') or 'cc','-std=gnu11',str(c),'-ldl','-o',str(e)],check=True)
 subprocess.run([str(e)],check=True)
