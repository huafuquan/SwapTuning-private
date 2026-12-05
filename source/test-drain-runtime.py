from pathlib import Path
import subprocess,tempfile
p=Path(__file__).parent
s=(p/'Sources/HuaService.h').read_text()
block=s[s.index('static int st_disableAndDrain(void){'):s.index('static int st_service(')]
prefix=r'''
#import <Foundation/Foundation.h>
#include <assert.h>
#include <unistd.h>
#include <errno.h>
#import "HuaVersion.h"
static NSString *root,*mode,*lastState;static int ticks,posts,boots,probes;static BOOL st_spawnfailed=NO,loaded=YES;
static NSString *st_label=@"hua.daemon";
static NSString *hua_config(void){return [root stringByAppendingPathComponent:@"config.plist"];}
static NSString *hua_health(void){return [root stringByAppendingPathComponent:@"health.plist"];}
static NSString *st_launchfile(void){return [root stringByAppendingPathComponent:@"job.plist"];}
static int st_writeplist(id c,NSString *f,int u,int g,int m){(void)u;(void)g;(void)m;return [c writeToFile:f atomically:YES]?0:74;}
static void st_lifecycle(NSString *a,NSString *b,int r){lastState=b;printf("journal %s %s %d\n",a.UTF8String,b.UTF8String,r);}
static BOOL st_lockFree(void){return ![mode isEqual:@"lock-held"];}
static int st_launch(NSArray *args){
 st_spawnfailed=NO;if([mode isEqual:@"probe-failure"]){st_spawnfailed=YES;return 74;}
 if([args[0] isEqual:@"bootout"]){boots++;if(![mode isEqual:@"timeout"])loaded=NO;return [mode isEqual:@"bootout-warning"]?5:0;}
 probes++;return loaded?0:113;
}
static int notify_post(const char *n){(void)n;posts++;return [mode isEqual:@"notify-failure"]?1:0;}
static int test_wait(unsigned n){(void)n;ticks++;return 0;}
#define usleep test_wait
'''
main=r'''
int main(void){@autoreleasepool{
 for(mode in @[@"new-no-job",@"legacy25",@"health26",@"health261",@"notify-failure",@"cleanup-restored",@"cleanup-incomplete",@"stale-health",@"timeout",@"lock-held",@"probe-failure",@"bootout-warning"]){
 root=[NSTemporaryDirectory() stringByAppendingPathComponent:NSUUID.UUID.UUIDString];[[NSFileManager defaultManager] createDirectoryAtPath:root withIntermediateDirectories:YES attributes:nil error:nil];ticks=posts=boots=probes=0;loaded=![mode isEqual:@"new-no-job"];
 [@{@"Label":st_label} writeToFile:st_launchfile() atomically:YES];
 NSDictionary *h=@{@"version":HUA_VERSION,@"buildID":HUA_BUILD_ID,@"stage":@"cleanup",@"cleanupResult":[mode isEqual:@"cleanup-incomplete"]?@74:@0,@"active":@NO,@"heldProcesses":@0,@"nicePendingRecords":@0,@"serviceDate":[NSDate dateWithTimeIntervalSinceNow:-500]};
 NSMutableDictionary *e=[h mutableCopy];
 if([mode isEqual:@"cleanup-restored"]||[mode isEqual:@"cleanup-incomplete"])e[@"serviceDate"]=[NSDate date];
 if([mode isEqual:@"health26"])e=[@{@"version":@"2.6.0",@"serviceDate":[NSDate date],@"active":@NO,@"heldProcesses":@0} mutableCopy];
 if([mode isEqual:@"health261"])e=[@{@"version":@"2.6.1",@"serviceDate":[NSDate date],@"active":@NO,@"heldProcesses":@0,@"nicePendingRecords":@0} mutableCopy];
 if([mode isEqual:@"legacy25"]){[@{@"version":@"2.5.0",@"date":[NSDate date],@"active":@NO,@"heldProcesses":@0} writeToFile:[root stringByAppendingPathComponent:@"status.plist"] atomically:YES];}else [e writeToFile:hua_health() atomically:YES];
 int rc=st_disableAndDrain();BOOL fail=[@[@"timeout",@"lock-held",@"probe-failure"] containsObject:mode];assert(rc==(fail?74:0));assert(posts==2);assert(![[NSDictionary dictionaryWithContentsOfFile:hua_config()][@"enabled"] boolValue]);assert(access(st_launchfile().fileSystemRepresentation,F_OK));assert(!access([st_launchfile() stringByAppendingString:@".hua-stopped"].fileSystemRepresentation,F_OK));if([mode isEqual:@"timeout"]||[mode isEqual:@"lock-held"])assert(ticks==40);if([mode isEqual:@"new-no-job"])assert(boots==0);if(!fail&&![mode isEqual:@"new-no-job"])assert(boots>0);
 if([mode isEqual:@"cleanup-restored"])assert([lastState isEqual:@"stopped-clean"]);if([mode isEqual:@"cleanup-incomplete"])assert([lastState isEqual:@"stopped-cleanup-incomplete"]);if([mode isEqual:@"stale-health"])assert([lastState isEqual:@"stopped-legacy-cleanup-unverified"]);
 printf("PASS actual stop function scenario=%s rc=%d boots=%d ticks=%d\n",mode.UTF8String,rc,boots,ticks);[[NSFileManager defaultManager] removeItemAtPath:root error:nil];
 }return 0;}}
'''
with tempfile.TemporaryDirectory() as d:
 f=Path(d)/'t.m';f.write_text(prefix+block+main);out=Path(d)/'t'
 subprocess.run(['xcrun','clang','-fobjc-arc','-framework','Foundation','-I'+str(p/'Sources'),str(f),'-o',str(out)],check=True)
 subprocess.run([str(out)],check=True)
print('MOCK: actual st_disableAndDrain production function; launchd/kernel not executed. Legacy evidence does not establish old ownership restoration.')
