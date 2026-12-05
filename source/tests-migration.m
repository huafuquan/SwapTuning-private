#import <Foundation/Foundation.h>
#include <assert.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
// macOS runner user is not mobile/501: map only the ownership syscall for
// sandbox tests. Production code still uses literal mobile 501:501.
static int test_chown(const char *p,uid_t u,gid_t g){assert(u==501&&g==501);return chown(p,getuid(),getgid());}
#define chown test_chown
#import "Sources/HuaInstallIO.h"
#undef chown
#import "Sources/HuaMigration.h"
static NSString *root;
static NSString *path(NSString *s){return [root stringByAppendingPathComponent:s];}
static void reset(void){if(root)[[NSFileManager defaultManager] removeItemAtPath:root error:nil];root=[NSTemporaryDirectory() stringByAppendingPathComponent:NSUUID.UUID.UUIDString];assert(st_directory(root)==0);}
static int migrate(void){return st_prepareConfiguration(path(@"hua.SwapTuning.plist"),path(@"hua.plist"));}
static NSDictionary *readNew(void){return [NSDictionary dictionaryWithContentsOfFile:path(@"hua.SwapTuning.plist")];}
static void put(NSString *name,NSDictionary *v){assert([v writeToFile:path(name) atomically:YES]);}
int main(void){@autoreleasepool{
 reset();assert(migrate()==0);assert([readNew()[@"files"] isEqual:@5]&&![readNew()[@"enabled"] boolValue]);
 reset();NSDictionary *old=@{@"enabled":@YES,@"files":@16,@"swapAll":@NO,@"apps":@[@"test.app"]};put(@"hua.plist",old);put(@"hua.status.plist",@{@"active":@YES});assert(migrate()==0);assert([readNew()[@"files"] isEqual:@16]&&[readNew()[@"apps"] isEqual:old[@"apps"]]&&![readNew()[@"swapAll"] boolValue]&&![readNew()[@"enabled"] boolValue]);assert(access(path(@"hua.plist").fileSystemRepresentation,F_OK));assert(access(path(@"hua.SwapTuning.status.plist").fileSystemRepresentation,F_OK));assert(migrate()==0);
 reset();put(@"hua.plist",old);put(@"hua.SwapTuning.plist",@{@"files":@8,@"swapAll":@YES,@"apps":@[]});assert(migrate()==0&&[readNew()[@"files"] isEqual:@8]);assert(access(path(@"hua.plist").fileSystemRepresentation,F_OK));
 reset();put(@"hua.plist",old);assert([@"broken" writeToFile:path(@"hua.SwapTuning.plist") atomically:YES encoding:NSUTF8StringEncoding error:nil]);assert(migrate()==73);assert([[NSDictionary dictionaryWithContentsOfFile:path(@"hua.plist")] isEqual:old]);
 reset();put(@"hua.plist",@{@"files":@7});assert(migrate()==73);assert(access(path(@"hua.SwapTuning.plist").fileSystemRepresentation,F_OK));
 reset();put(@"hua.plist",old);assert(symlink(path(@"hua.plist").fileSystemRepresentation,path(@"hua.SwapTuning.plist").fileSystemRepresentation)==0);assert(migrate()==73);
 reset();assert([@"bad" writeToFile:path(@"hua.plist") atomically:YES encoding:NSUTF8StringEncoding error:nil]);assert(migrate()==73);
 reset();put(@"hua.plist",old);assert(chmod(root.fileSystemRepresentation,0500)==0);assert(migrate()==73);assert([[NSDictionary dictionaryWithContentsOfFile:path(@"hua.plist")] isEqual:old]);chmod(root.fileSystemRepresentation,0700);
 [[NSFileManager defaultManager] removeItemAtPath:root error:nil];puts("PASS native Mac sandbox: fresh disabled defaults, legacy fields preservation+cleanup, new-config priority, idempotence, no status migration, corrupt new/legacy rejection, invalid capacity, symlink rejection, denied-write preserves legacy. Sandbox ownership mapped to runner uid/gid; production mobile ownership audited statically. No launchd/kernel/device actions.");return 0;
}}
