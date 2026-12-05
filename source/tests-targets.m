#import <Foundation/Foundation.h>
#include <assert.h>
#import "Sources/HuaTargets.h"
int main(void){@autoreleasepool{
 NSString *root=[NSTemporaryDirectory() stringByAppendingPathComponent:NSUUID.UUID.UUIDString];NSString *app=[root stringByAppendingPathComponent:@"Owner.app"],*ext=[app stringByAppendingPathComponent:@"PlugIns/Keyboard.appex"];
 for(NSString *dir in @[app,ext])[[NSFileManager defaultManager] createDirectoryAtPath:dir withIntermediateDirectories:YES attributes:nil error:nil];
 [@{@"CFBundleIdentifier":@"test.owner",@"CFBundleExecutable":@"Same"} writeToFile:[app stringByAppendingPathComponent:@"Info.plist"] atomically:YES];
 [@{@"CFBundleIdentifier":@"com.tencent.wetype.keyboard",@"CFBundleExecutable":@"Same",@"NSExtension":@{@"NSExtensionPointIdentifier":@"com.apple.keyboard-service"}} writeToFile:[ext stringByAppendingPathComponent:@"Info.plist"] atomically:YES];
 NSDictionary *a=hua_targetForPath([app stringByAppendingPathComponent:@"Same"]),*e=hua_targetForPath([ext stringByAppendingPathComponent:@"Same"]);
 assert([a[@"bundleID"] isEqual:@"test.owner"]&&[e[@"bundleID"] isEqual:@"com.tencent.wetype.keyboard"]);assert(!hua_targetForPath([ext stringByAppendingPathComponent:@"Helper"]));assert(!hua_targetForPath([ext stringByAppendingPathComponent:@"sub/Same"]));assert(!hua_targetForPath([root stringByAppendingPathComponent:@"Fake.appex/Same"]));
 puts("PASS identical executable names, parent/child appex collision, nested helper, missing/unreadable registration rejected");
 hua_targetsInvalidate();assert([hua_targetForPath([ext stringByAppendingPathComponent:@"Same"])[@"kind"] isEqual:@"appex"]);puts("PASS configuration invalidation reconstructs exact extension cache; extension selection independent owner bundle");
 [[NSFileManager defaultManager] removeItemAtPath:root error:nil];puts("ALL TARGET MATCH TESTS PASSED");return 0;}}
