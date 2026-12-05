#import <Foundation/Foundation.h>
#include <sys/resource.h>
#include <errno.h>
#include <assert.h>
@interface HuaHeld:NSObject
@property int pid;
@property(copy) NSString *identity;
@end
@implementation HuaHeld
@end
static BOOL identityOK=YES;static int valueNow=0,readError=0,writeError=0,writes=0,reads=0;
static NSString *hua_identityForPID(int pid){(void)pid;return identityOK?@"pid:start:path":@"different";}
static BOOL hua_sameTask(HuaHeld *h){return h&&identityOK;}
static int mock_getpriority(int which,id_t who){(void)which;(void)who;reads++;errno=readError;return readError?-1:valueNow;}
static int mock_setpriority(int which,id_t who,int v){(void)which;(void)who;writes++;errno=writeError;if(writeError)return -1;valueNow=v;return 0;}
#define getpriority mock_getpriority
#define setpriority mock_setpriority
#import "Sources/HuaNice.h"
static HuaHeld *reset(int v){st_nice=[NSMutableDictionary dictionary];st_niceHistory=[NSMutableArray array];identityOK=YES;valueNow=v;readError=writeError=writes=reads=0;HuaHeld *h=[HuaHeld new];h.pid=123;h.identity=@"pid:start:path";return h;}
int main(void){@autoreleasepool{
 NSMutableArray *errors=[NSMutableArray array];HuaHeld *h=reset(-1);errno=EACCES;int v=0,e=0;
 assert(st_niceRead(h,&v,&e)&&v==-1&&e==0);puts("PASS valid minus-one read clears errno");
 st_niceMaintain(h,errors);assert(writes==1&&valueNow==-20&&[st_nice[h.identity] owned]);
 st_niceMaintain(h,errors);assert(writes==1);puts("PASS initial write and no unconditional reassertion");
 NSDictionary *snapshot=st_niceSnapshot(h);assert([snapshot[@"matched"] boolValue]&&writes==1);puts("PASS diagnostic snapshot zero writes");
 st_niceRelease(h.identity,errors);assert(valueNow==-1&&writes==2&&!st_nice.count);puts("PASS cleanup restores original minus-one");
 h=reset(-20);st_niceMaintain(h,errors);assert(writes==0&&![st_nice[h.identity] owned]);st_niceRelease(h.identity,errors);assert(writes==0);puts("PASS preexisting minus20 not owned or restored");
 h=reset(4);identityOK=NO;st_niceMaintain(h,errors);assert(writes==0);puts("PASS identity invalid blocks write");
 h=reset(4);st_niceMaintain(h,errors);identityOK=NO;st_niceRelease(h.identity,errors);assert(writes==1&&!st_nice.count);puts("PASS identity change blocks restoration");
 h=reset(4);writeError=EPERM;st_niceMaintain(h,errors);assert(writes==1&&![st_nice[h.identity] owned]);st_niceMaintain(h,errors);assert(writes==1);st_niceRelease(h.identity,errors);assert(writes==1);puts("PASS permission rejection not owned and retry throttled");
 h=reset(4);st_niceMaintain(h,errors);valueNow=7;st_niceMaintain(h,errors);assert(writes==1&&[st_nice[h.identity] abandoned]);st_niceMaintain(h,errors);st_niceRelease(h.identity,errors);assert(valueNow==7&&writes==1);puts("PASS external change relinquishes without fighting or overwrite");
 h=reset(4);st_niceMaintain(h,errors);readError=EACCES;st_niceRelease(h.identity,errors);assert(st_nice.count&&writes==1);readError=0;writeError=EPERM;st_niceRelease(h.identity,errors);assert(st_nice.count&&writes==2);writeError=0;st_niceRelease(h.identity,errors);assert(!st_nice.count&&valueNow==4&&writes==3);puts("PASS cleanup read/write failures retain independent retry responsibility");
 h=reset(4);writeError=EPERM;for(int i=0;i<5;i++){HuaNiceRecord *r=st_nice[h.identity];r.nextAttempt=[NSDate distantPast];st_niceMaintain(h,errors);}assert(writes==3);puts("PASS retry cap three requests");
 h=reset(4);st_niceMaintain(h,errors);readError=EACCES;snapshot=st_niceSnapshot(h);assert([snapshot[@"current"] isEqual:@"unknown"]&&![snapshot[@"matched"] boolValue]&&writes==1);puts("PASS failed read never reuses successful sample");
 h=reset(4);st_niceMaintain(h,errors);valueNow=8;snapshot=st_niceSnapshot(h);assert([snapshot[@"current"] isEqual:@8]&&writes==1&&[st_nice[h.identity] owned]);puts("PASS diagnostic external deviation does not mutate responsibility or priority");
 h=reset(-1);snapshot=st_niceSnapshotPID(h.pid,h.identity,nil);assert([snapshot[@"current"] isEqual:@(-1)]&&writes==0);identityOK=NO;snapshot=st_niceSnapshotPID(h.pid,h.identity,nil);assert([snapshot[@"current"] isEqual:@"unknown"]&&writes==0);puts("PASS unheld process readonly identity guarded sample");
 puts("ALL NICE MOCK TESTS PASSED");return 0;
}}
