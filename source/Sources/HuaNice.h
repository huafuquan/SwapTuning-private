#include <sys/resource.h>
// Imported after HuaHeld/hua_sameTask. No diagnostic path calls these writers.
@interface HuaNiceRecord : NSObject
@property(nonatomic,strong) HuaHeld *process;
@property BOOL owned, abandoned, originalKnown, pendingReadback;
@property int original, lastWritten, attempts;
@property(nonatomic,strong) NSDate *nextAttempt;
@property(nonatomic,strong) NSMutableDictionary *events;
@end
@implementation HuaNiceRecord
-(instancetype)init { if((self=[super init]))_events=[NSMutableDictionary dictionary];return self; }
@end
static NSMutableDictionary *st_nice;
static NSMutableArray *st_niceHistory;
static void st_niceArchive(NSString *key,HuaNiceRecord *r){
 if(!st_niceHistory)st_niceHistory=[NSMutableArray array];
 [st_niceHistory addObject:@{@"pid":@(r.process.pid),@"original":r.originalKnown?@(r.original):@"unknown",@"events":[r.events copy],@"time":[NSDate date]}];
 if(st_niceHistory.count>64)[st_niceHistory removeObjectAtIndex:0];
 [st_nice removeObjectForKey:key];
}
static BOOL st_niceRead(HuaHeld *h,int *value,int *error){
 if(!hua_sameTask(h)){*error=ESRCH;return NO;}
 errno=0;int v=getpriority(PRIO_PROCESS,h.pid);int e=errno;
 if(!hua_sameTask(h)){*error=ESRCH;return NO;}
 *error=e;if(e)return NO;*value=v;return YES;
}
static void st_niceEvent(HuaNiceRecord *r,NSString *operation,int e,id value){
 r.events[operation]=@{@"errno":@(e),@"value":value?:@"unknown",@"time":[NSDate date]};
}
static void st_niceMaintain(HuaHeld *h,NSMutableArray *errors){
 if(!st_nice)st_nice=[NSMutableDictionary dictionary];
 HuaNiceRecord *r=st_nice[h.identity];if(!r){r=[HuaNiceRecord new];r.process=h;st_nice[h.identity]=r;}
 int v=0,e=0;if(!st_niceRead(h,&v,&e)){st_niceEvent(r,@"readback",e,nil);return;}
 st_niceEvent(r,@"readback",0,@(v));
 if(r.owned){
  if(r.pendingReadback){r.pendingReadback=NO;if(v!=r.lastWritten){r.owned=NO;r.abandoned=YES;st_niceEvent(r,@"policy",0,@"write not confirmed; no further enforcement");}}
  else if(v!=r.lastWritten){r.owned=NO;r.abandoned=YES;st_niceEvent(r,@"policy",0,@"external change; relinquished without restoring");}
  return;
 }
 if(v==-20&&!r.owned){r.abandoned=YES;st_niceEvent(r,@"policy",0,@"target already present; not modified or owned");return;}
 if(r.abandoned||r.attempts>=3||(r.nextAttempt&&[r.nextAttempt timeIntervalSinceNow]>0))return;
 if(!hua_sameTask(h))return;
 // Capture immediately before each attempted write; a failed call never owns restoration.
 r.original=v;r.originalKnown=YES;r.attempts++;r.nextAttempt=[NSDate dateWithTimeIntervalSinceNow:30];
 errno=0;int rc=setpriority(PRIO_PROCESS,h.pid,-20);e=rc?(errno?:EIO):0;
 st_niceEvent(r,@"set",e,@(-20));
 if(e){[errors addObject:[NSString stringWithFormat:@"nice pid %d set errno %d (attempt %d/3)",h.pid,e,r.attempts]];return;}
 r.owned=YES;r.lastWritten=-20;r.pendingReadback=YES;
 if(st_niceRead(h,&v,&e)){r.pendingReadback=NO;st_niceEvent(r,@"readback",0,@(v));if(v!=-20){r.owned=NO;r.abandoned=YES;[errors addObject:@"nice write returned success but readback differs; enforcement relinquished"] ;}}
 else {st_niceEvent(r,@"readback",e,nil);[errors addObject:@"nice write succeeded; readback unknown; restoration responsibility retained"] ;}
}
static void st_niceRelease(NSString *key,NSMutableArray *errors){
 HuaNiceRecord *r=st_nice[key];if(!r)return;
 HuaHeld *h=r.process;
 if(!hua_sameTask(h)){st_niceEvent(r,@"restore",ESRCH,@"identity changed; skipped");st_niceArchive(key,r);return;}
 if(!r.owned){st_niceArchive(key,r);return;}
 int v=0,e=0;if(!st_niceRead(h,&v,&e)){st_niceEvent(r,@"restore",e,nil);[errors addObject:@"nice cleanup read failed; retry pending"];return;}
 if(v!=r.lastWritten){st_niceEvent(r,@"restore",0,@"external change; skipped");r.owned=NO;st_niceArchive(key,r);return;}
 if(!hua_sameTask(h))return;
 errno=0;int rc=setpriority(PRIO_PROCESS,h.pid,r.original);e=rc?(errno?:EIO):0;
 st_niceEvent(r,@"restore",e,@(r.original));
 if(e){[errors addObject:[NSString stringWithFormat:@"nice restore pid %d errno %d; retry pending",h.pid,e]];return;}
 // Release ownership as soon as restoration write succeeds; never overwrite later external values.
 r.owned=NO;
 if(!st_niceRead(h,&v,&e)||v!=r.original){st_niceEvent(r,@"restoreReadback",e?:EIO,e?nil:@(v));[errors addObject:@"nice restoration write completed but readback unverified"] ;}
 else st_niceEvent(r,@"restoreReadback",0,@(v));
 st_niceArchive(key,r);
}
static NSDictionary *st_niceSnapshot(HuaHeld *h){
 HuaNiceRecord *r=h?st_nice[h.identity]:nil;int v=0,e=0;BOOL ok=h&&st_niceRead(h,&v,&e);
 return @{@"current":ok?@(v):@"unknown",@"target":@(-20),@"matched":@(ok&&v==-20),@"modifiedByService":@(r.owned),@"original":r.originalKnown?@(r.original):@"unknown",@"lastWritten":r.owned?@(r.lastWritten):@"none",@"errno":@(h?e:ESRCH),@"checkedAt":[NSDate date],@"events":r.events?:@{},@"policy":r.abandoned?@"external deviation: no reassertion":@"initial request; max 3 retries at 30s; no reassertion after external change"};
}
// Status enumeration may observe a selected process before control acquired its task.
// Preserve an actual nice reading using before/after start-time/path identity, without acquiring a task or writing.
static NSDictionary *st_niceSnapshotPID(pid_t pid,NSString *identity,HuaHeld *h){
 if(h)return st_niceSnapshot(h);
 BOOL before=identity&&[identity isEqual:hua_identityForPID(pid)];
 errno=0;int value=getpriority(PRIO_PROCESS,pid);int e=errno;
 BOOL stable=before&&[identity isEqual:hua_identityForPID(pid)];BOOL ok=stable&&!e;
 return @{@"current":ok?@(value):@"unknown",@"target":@(-20),@"matched":@(ok&&value==-20),@"modifiedByService":@NO,@"original":@"unknown",@"lastWritten":@"none",@"errno":@(stable?e:ESRCH),@"checkedAt":[NSDate date],@"events":@{},@"policy":@"read-only sample; no service ownership"};
}
static NSArray *st_nicePendingSnapshot(void){
 NSMutableArray *rows=[NSMutableArray array];for(NSString *key in st_nice){HuaNiceRecord *r=st_nice[key];NSMutableDictionary *row=[st_niceSnapshot(r.process) mutableCopy];row[@"pid"]=@(r.process.pid);[rows addObject:row];}return rows;
}
