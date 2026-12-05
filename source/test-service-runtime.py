from pathlib import Path
import subprocess,tempfile
p=Path(__file__).parent
s=(p/'Sources/HuaService.h').read_text();s=s[s.index('static int st_service('):]
prefix=r'''
#import <Foundation/Foundation.h>
#include <assert.h>
#include <sys/stat.h>
#include <unistd.h>
#include <errno.h>
static NSString *root,*mode;static int drains,bootstraps;static BOOL st_spawnfailed=NO;
static NSString *st_label=@"hua.daemon";
static const char *mock_jbroot(const char *s){return [root stringByAppendingString:@(s)].fileSystemRepresentation;}
#define jbroot mock_jbroot
#define geteuid() 0
static NSString *st_launchfile(void){return @(jbroot("/Library/LaunchDaemons/hua.daemon.plist"));}
static NSString *hua_config(void){return @(jbroot("/var/mobile/Library/Preferences/hua.SwapTuning.plist"));}
static int st_directory(NSString *s){return [[NSFileManager defaultManager] createDirectoryAtPath:s withIntermediateDirectories:YES attributes:nil error:nil]?0:73;}
static int st_ioerror(const char*a,NSString*b,int c,id d){(void)a;(void)b;(void)c;(void)d;return 73;}
static int st_prepareConfiguration(id a,id b){(void)a;(void)b;return [mode isEqual:@"migration-fail"]?73:0;}
static int st_disableAndDrain(void){drains++;return [mode isEqual:@"stop-fail"]?74:0;}
static void st_lifecycle(id a,id b,int c){(void)a;(void)b;(void)c;}
static int st_writeplist(id v,NSString *f,int a,int b,int c){(void)a;(void)b;(void)c;return [v writeToFile:f atomically:YES]?0:73;}
static int st_launch(NSArray *args){st_spawnfailed=NO;
 if([args[0] isEqual:@"bootstrap"]){bootstraps++;if([mode isEqual:@"bootstrap-fail"])return 5;NSMutableDictionary *d=[[NSDictionary dictionaryWithContentsOfFile:st_launchfile()] mutableCopy];d[@"__Patched"]=@YES;[d writeToFile:st_launchfile() atomically:YES];return 0;}
 if([args[0] isEqual:@"enable"])return 0;
 if([args.lastObject containsString:@"org.swaptune.fresh"])return [mode isEqual:@"legacy-conflict"]?0:113;
 return 0;
}
'''
main=r'''
int main(void){@autoreleasepool{
 for(mode in @[@"new-install",@"upgrade",@"legacy-conflict",@"migration-fail",@"stop-fail",@"bootstrap-fail"]){
 root=[NSTemporaryDirectory() stringByAppendingPathComponent:NSUUID.UUID.UUIDString];drains=bootstraps=0;
 for(NSString *s in @[@"/Library/PreferenceBundles/HuaPrefs.bundle",@"/usr/libexec/hua"]){NSString *d=@(jbroot(s.UTF8String));st_directory(d);NSString *target=[root stringByAppendingPathComponent:@"loader"];st_directory([target stringByAppendingPathComponent:@"usr/lib"]);[@"mock" writeToFile:[target stringByAppendingPathComponent:@"usr/lib/libroothide.dylib"] atomically:YES encoding:NSUTF8StringEncoding error:nil];symlink(target.fileSystemRepresentation,[d stringByAppendingPathComponent:@".jbroot"].fileSystemRepresentation);}
 int r=st_service(@"--service-install");int expected=[mode isEqual:@"legacy-conflict"]?78:[mode isEqual:@"migration-fail"]?73:[mode isEqual:@"stop-fail"]?74:[mode isEqual:@"bootstrap-fail"]?5:0;assert(r==expected);if(!r){assert(drains==1&&bootstraps==1);NSDictionary *d=[NSDictionary dictionaryWithContentsOfFile:st_launchfile()];assert([d[@"ExitTimeOut"] intValue]==20);}
 printf("PASS actual st_service install scenario=%s result=%d\n",mode.UTF8String,r);[[NSFileManager defaultManager] removeItemAtPath:root error:nil];
 }return 0;}}
'''
with tempfile.TemporaryDirectory() as d:
 f=Path(d)/'t.m';f.write_text(prefix+s+main);out=Path(d)/'t';subprocess.run(['xcrun','clang','-fobjc-arc','-framework','Foundation',str(f),'-o',str(out)],check=True);subprocess.run([str(out)],check=True)
print('MOCK actual service entry; dependency mocks, no launchd/device operations')
