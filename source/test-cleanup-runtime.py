from pathlib import Path
import subprocess,tempfile
p=Path(__file__).parent
s=(p/'Sources/HuaDaemon.m').read_text();a=s.index('NSMutableArray *errors=[NSMutableArray array];',s.index('notify_cancel(drainToken)'));s=s[a:s.rindex('\n}}')]
prefix=r'''
#import <Foundation/Foundation.h>
#include <assert.h>
#include <sys/file.h>
#include <sys/stat.h>
#include <unistd.h>
#import "HuaVersion.h"
static NSString *root;static int fail;static NSMutableDictionary *st_nice;static NSArray *st_niceHistory;
static NSString *hua_health(void){return [root stringByAppendingPathComponent:@"health.plist"];}
static void hua_release(NSMutableDictionary *held,NSString *k,NSMutableArray *errors){if(fail)[errors addObject:@"band cleanup denied"];else [held removeObjectForKey:k];}
static void st_niceRelease(NSString *k,NSMutableArray *errors){if(fail)[errors addObject:@"nice restore denied"];else [st_nice removeObjectForKey:k];}
static int cleanup(void){NSMutableDictionary *held=[@{@"task":@1} mutableCopy];st_nice=[@{@"task":@1} mutableCopy];int fd=open([[root stringByAppendingPathComponent:@"lock"] fileSystemRepresentation],O_CREAT|O_RDWR,0600);flock(fd,LOCK_EX|LOCK_NB);
'''
main=r'''
}
int main(void){@autoreleasepool{for(fail=0;fail<2;fail++){
 root=[NSTemporaryDirectory() stringByAppendingPathComponent:NSUUID.UUID.UUIDString];[[NSFileManager defaultManager] createDirectoryAtPath:root withIntermediateDirectories:YES attributes:nil error:nil];int r=cleanup();assert(r==(fail?74:0));NSDictionary *h=[NSDictionary dictionaryWithContentsOfFile:hua_health()];assert([h[@"cleanupResult"] intValue]==r);assert([h[@"heldProcesses"] intValue]==fail);assert([h[@"nicePendingRecords"] intValue]==fail);assert([h[@"buildID"] isEqual:HUA_BUILD_ID]);int fd=open([[root stringByAppendingPathComponent:@"lock"] fileSystemRepresentation],O_RDWR);assert(!flock(fd,LOCK_EX|LOCK_NB));close(fd);printf("PASS actual daemon cleanup retry/publish/unlock fail=%d rc=%d\n",fail,r);[[NSFileManager defaultManager] removeItemAtPath:root error:nil];
}return 0;}}
'''
with tempfile.TemporaryDirectory() as d:
 f=Path(d)/'t.m';f.write_text(prefix+s+main);out=Path(d)/'t';subprocess.run(['xcrun','clang','-fobjc-arc','-framework','Foundation','-I'+str(p/'Sources'),str(f),'-o',str(out)],check=True);subprocess.run([str(out)],check=True)
print('MOCK actual daemon final cleanup block with release dependencies stubbed; original nice release behavior covered by tests-nice.m')
