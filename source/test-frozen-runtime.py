from pathlib import Path
import subprocess,tempfile
p=Path(__file__).parent
prefix=r'''
#import <Foundation/Foundation.h>
#include <assert.h>
#include <errno.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#define PROC_PIDPATHINFO_MAXSIZE 4096
typedef struct {int32_t pid,priority;uint64_t user;int32_t limit;uint32_t state;} HuaPriority;
static int bits=0,fail=0,changed=0,calls=0,scans=0;
static int proc_listallpids(void*p,int n){(void)n;scans++;if(p)*(int*)p=42;return 1;}
static int proc_pidpath(int p,void*b,uint32_t n){(void)p;(void)n;strcpy(b,"/fake/app");return 9;}
static NSDictionary *hua_targetForPath(NSString*p){(void)p;return @{@"bundleID":@"app.test"};}
static NSString *hua_identityForPID(int p){(void)p;calls++;return changed&&calls%2==0?@"new":@"old";}
static int memorystatus_control(uint32_t cmd,int32_t pid,uint32_t flags,void*b,size_t n){assert(cmd==1&&pid==42&&flags==0&&n==24);if(fail){errno=EPERM;return -1;}HuaPriority *e=b;e->pid=42;e->priority=95;e->state=bits;return 24;}
'''
suffix=r'''
int main(void){@autoreleasepool{
 st_freezeApps(@[]);assert(!scans);
 for(int i=0;i<4;i++){bits=i;NSDictionary*r=st_freezeApps(@[@"app.test"])[@"apps"][0][@"processes"][0];assert([r[@"frozen"] boolValue]==((i&2)!=0));assert([r[@"suspended"] boolValue]==((i&1)!=0));assert([r[@"band"] intValue]==95);}
 fail=1;NSDictionary*r=st_freezeApps(@[@"app.test"])[@"apps"][0][@"processes"][0];assert([r[@"frozen"] isEqual:@"unknown"]&&[r[@"errno"] intValue]==EPERM);
 fail=0;changed=1;calls=0;r=st_freezeApps(@[@"app.test"])[@"apps"][0][@"processes"][0];assert([r[@"frozen"] isEqual:@"unknown"]&&![r[@"identityVerified"] boolValue]);
 puts("PASS actual frozen reader: ABI24 return24 bits01/02; suspended != frozen; band95 != frozen; resumed frozen distinguished; EPERM unknown; PID identity change unknown; empty selection zero scan; readonly command1 only");
 }return 0;}
'''
with tempfile.TemporaryDirectory() as t:
 c=Path(t)/'t.m';e=Path(t)/'t';c.write_text(prefix+(p/'Sources/HuaFrozen.h').read_text()+suffix)
 subprocess.run(['xcrun','clang','-fobjc-arc','-framework','Foundation',str(c),'-o',str(e)],check=True);subprocess.run([str(e)],check=True)
