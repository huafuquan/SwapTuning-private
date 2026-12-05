#import "HuaPaths.h"
#import <mach/mach.h>
// Darwin proc_bsdinfo ABI from Apple's SDK; iPhone SDK omits libproc headers.
#define PROC_PIDTBSDINFO 3
#define PROC_PIDPATHINFO_MAXSIZE 4096
struct proc_bsdinfo { uint32_t fields[12]; char comm[16],name[32]; uint32_t tail[6]; uint64_t pbi_start_tvsec,pbi_start_tvusec; };
_Static_assert(sizeof(struct proc_bsdinfo)==136,"Darwin proc_bsdinfo ABI");
extern int proc_pidinfo(int,int,uint64_t,void*,int);
extern int proc_pidpath(int,void*,uint32_t);
extern int proc_listallpids(void*,int);
#include <sys/stat.h>
#import <signal.h>
#import <errno.h>
#import "HuaKernel.h"
#include <notify.h>
#include <sys/event.h>
#include <time.h>
#import "HuaSchedule.h"
static NSMutableDictionary *st_attempts;
#import "HuaDiagnostic.h"
#import "HuaTargets.h"
extern int memorystatus_control(uint32_t,int32_t,uint32_t,void*,size_t);
typedef struct {int32_t pid,priority;uint64_t user;int32_t limit;uint32_t state;} HuaPriority;
static volatile sig_atomic_t hua_stop=0;
static void hua_signal(int s){(void)s;hua_stop=1;}
static int hua_band(pid_t pid){
 int n=memorystatus_control(1,0,0,NULL,0);if(n<=0||n>16777216)return -1;
 HuaPriority *v=calloc(1,n);if(!v)return -1;int bytes=memorystatus_control(1,0,0,v,n),band=-1;
 if(bytes>0&&bytes<=n&&bytes%(int)sizeof(*v)==0)for(int i=0;i<bytes/(int)sizeof(*v);i++)if(v[i].pid==pid){band=v[i].priority;break;}free(v);return band;
}
static int hua_setband(pid_t p,int band){uint32_t b[4]={(uint32_t)band,0,0,0};if(memorystatus_control(2,p,0,b,sizeof(b)))return errno?:EIO;return hua_band(p)==band?0:EIO;}
static NSString *hua_identityForPID(pid_t p){
 struct proc_bsdinfo b={0};char path[PROC_PIDPATHINFO_MAXSIZE]={0};
 if(proc_pidinfo(p,PROC_PIDTBSDINFO,0,&b,sizeof(b))!=sizeof(b)||proc_pidpath(p,path,sizeof(path))<=0)return nil;
 return [NSString stringWithFormat:@"%d:%llu:%llu:%s",p,(unsigned long long)b.pbi_start_tvsec,(unsigned long long)b.pbi_start_tvusec,path];
}
@interface HuaHeld:NSObject
@property pid_t pid;@property mach_port_t task;@property BOOL owns;@property(copy) NSString *identity;
@end
@implementation HuaHeld
-(void)dealloc{if(_task)mach_port_deallocate(mach_task_self(),_task);}
@end
static BOOL hua_sameTask(HuaHeld *h){
 int pid=0;struct task_basic_info info={0};mach_msg_type_number_t count=TASK_BASIC_INFO_COUNT;
 return pid_for_task(h.task,&pid)==KERN_SUCCESS&&pid==h.pid&&task_info(h.task,TASK_BASIC_INFO,(task_info_t)&info,&count)==KERN_SUCCESS&&[h.identity isEqual:hua_identityForPID(h.pid)];
}
#import "HuaNice.h"
static void hua_release(NSMutableDictionary *held,NSString *key,NSMutableArray *errors){
 HuaHeld *h=held[key];int band=hua_band(h.pid);if(h.owns&&hua_sameTask(h)&&band<0){[errors addObject:@"release band read failed; identity retained for retry"];return;}if(h.owns&&hua_sameTask(h)&&band==95){
 // Not restoration: the old band is stale after lifecycle changes. Explicit baseline release is 20.
 int e=hua_setband(h.pid,20);if(e){[errors addObject:[NSString stringWithFormat:@"release pid %d failed errno %d; retry pending",h.pid,e]];return;}}
 [held removeObjectForKey:key];
}
static BOOL hua_conflict(void){
 int n=proc_listallpids(NULL,0);if(n<=0)return YES;pid_t *p=calloc((size_t)n+128,sizeof(pid_t));int count=proc_listallpids(p,(n+128)*(int)sizeof(pid_t));BOOL conflict=NO;
 for(int i=0;i<count;i++){if(p[i]==getpid())continue;char b[PROC_PIDPATHINFO_MAXSIZE]={0};if(proc_pidpath(p[i],b,sizeof(b))>0){NSString *name=[@(b) lastPathComponent].lowercaseString;if([name containsString:@"swapfix"]||[name containsString:@"swaptune"]){conflict=YES;break;}}}free(p);return conflict;
}
static void hua_protect(NSArray *selected,NSMutableDictionary *held,NSMutableArray *errors){
 if(!selected.count){for(NSString *k in held.allKeys)hua_release(held,k,errors);for(NSString *k in st_nice.allKeys)st_niceRelease(k,errors);[st_attempts removeAllObjects];return;}
 NSSet *want=[NSSet setWithArray:selected];NSMutableSet *seen=[NSMutableSet set];int n=proc_listallpids(NULL,0);if(n<=0){[errors addObject:@"process enumeration failed"];return;}pid_t *p=calloc((size_t)n+128,sizeof(pid_t));int count=proc_listallpids(p,(n+128)*(int)sizeof(pid_t));
 for(int i=0;i<count;i++){char path[PROC_PIDPATHINFO_MAXSIZE]={0};if(proc_pidpath(p[i],path,sizeof(path))<=0)continue;NSDictionary *target=hua_targetForPath(@(path));if(!target||![want containsObject:target[@"bundleID"]])continue;
 NSString *ident=hua_identityForPID(p[i]);if(!ident)continue;[seen addObject:ident];HuaHeld *h=held[ident];if(!h){mach_port_t task=0;if(task_for_pid(mach_task_self(),p[i],&task)!=KERN_SUCCESS){st_attempts[ident]=@{@"errno":@EPERM,@"reason":@"task_for_pid identity acquisition failed",@"date":[NSDate date]};[errors addObject:[NSString stringWithFormat:@"task identity unavailable pid %d",p[i]]];continue;}if(![ident isEqual:hua_identityForPID(p[i])]){mach_port_deallocate(mach_task_self(),task);continue;}h=[HuaHeld new];h.pid=p[i];h.task=task;h.identity=ident;held[ident]=h;}
 st_niceMaintain(h,errors);
 if(hua_sameTask(h)&&hua_band(p[i])!=95){h.owns=YES;int e=hua_setband(p[i],95);st_attempts[ident]=@{@"errno":@(e),@"date":[NSDate date],@"setCallSucceeded":@(e==0)};if(e)[errors addObject:[NSString stringWithFormat:@"protect pid %d errno %d",p[i],e]];}
 }free(p);for(NSString *key in st_nice.allKeys)if(![seen containsObject:key])st_niceRelease(key,errors);for(NSString *key in st_attempts.allKeys)if(![seen containsObject:key])[st_attempts removeObjectForKey:key];for(NSString *k in held.allKeys)if(![seen containsObject:k])hua_release(held,k,errors);
}
#import "HuaAppStatus.h"
#import "HuaFrozen.h"
#import "HuaService.h"
#import "HuaRespring.h"
int main(int argc,char **argv){@autoreleasepool{
 if(argc==2&&(!strcmp(argv[1],"--service-install")||!strcmp(argv[1],"--service-remove")))return st_service(@(argv[1]));
 if(argc!=2||strcmp(argv[1],"--serve")){fprintf(stderr,"usage: huad --serve (manual authorization required)\n");return 64;}
 if(geteuid()!=0)return 77;
 int fd=open(jbroot("/var/run/hua.lock"),O_CREAT|O_RDWR,0600);if(fd<0||flock(fd,LOCK_EX|LOCK_NB))return 75;
 signal(SIGPIPE,SIG_IGN);hua_actionStart();
 signal(SIGTERM,hua_signal);signal(SIGINT,hua_signal);
 st_attempts=[NSMutableDictionary dictionary];int diagToken=0;notify_register_check("hua.readonly-refresh",&diagToken);int ignored=0;notify_check(diagToken,&ignored);BOOL probeAttempted=NO;NSString *probeError=nil;
 NSMutableDictionary *held=[NSMutableDictionary dictionary];NSDictionary *last=nil;BOOL active=NO;BOOL ready=NO;BOOL fault=NO;NSString *faultReason=nil;BOOL initWaiting=NO;unsigned initRetries=0;
 int configToken=0;notify_register_check("hua.config-changed",&configToken);notify_check(configToken,&ignored);
 int wakeFD=-1;int wakeToken=0;notify_register_file_descriptor("hua.config-changed",&wakeFD,0,&wakeToken);
 int diagFD=-1;int diagWakeToken=0;notify_register_file_descriptor("hua.readonly-refresh",&diagFD,0,&diagWakeToken);
 int drainToken=0,drainFD=-1,drainWake=0;notify_register_check("hua.drain-request",&drainToken);notify_check(drainToken,&ignored);notify_register_file_descriptor("hua.drain-request",&drainFD,0,&drainWake);
 BOOL controlDue=YES;double nextControl=0;
 while(!hua_stop){@autoreleasepool{
 int drainRequested=0;notify_check(drainToken,&drainRequested);int changed=0;notify_check(configToken,&changed);double now=[NSDate timeIntervalSinceReferenceDate];controlDue=hua_controlDue(now,nextControl,controlDue,changed||drainRequested);if(changed)hua_targetsInvalidate();

 hua_actionPoll();
 NSMutableArray *errors=[NSMutableArray array];BOOL exists=[[NSFileManager defaultManager] fileExistsAtPath:hua_config()];NSDictionary *c=[NSDictionary dictionaryWithContentsOfFile:hua_config()];if(exists&&!c)[errors addObject:@"configuration unreadable; protection released; kernel values remain"];
 BOOL valid=!exists||[c isKindOfClass:NSDictionary.class];if(![c isKindOfClass:NSDictionary.class])c=nil;NSNumber *f=c[@"files"]?:@5;NSNumber *swap=c[@"swapAll"]?:@YES;NSNumber *freeze=c[@"freezeOptimization"]?:@NO;NSArray *apps=c[@"apps"]?:@[];
 valid=valid&&[f isKindOfClass:NSNumber.class]&&[@[@5,@8,@16,@24,@32] containsObject:f]&&[freeze isKindOfClass:NSNumber.class]&&[swap isKindOfClass:NSNumber.class]&&[apps isKindOfClass:NSArray.class];
 if(![apps isKindOfClass:NSArray.class])apps=@[];for(id a in apps)if(![a isKindOfClass:NSString.class])valid=NO;if(!valid)[errors addObject:@"invalid configuration types or capacity; controller disabled"];
 BOOL on=valid&&[c[@"enabled"] isKindOfClass:NSNumber.class]&&[c[@"enabled"] boolValue];
 int requested=0;notify_check(diagToken,&requested);BOOL applied=NO;
 // Only explicit configuration notifications permit at most two retries of
 // setup failures known to precede every write. Timer/diagnostic never unlock control.
 if(controlDue&&on&&!fault&&(!ready||initWaiting)&&(!initWaiting||(changed&&initRetries<2))){
  if(initWaiting)initRetries++;int rc=hua_identity();
  if(rc){initWaiting=hua_initTransient;fault=!hua_initTransient;faultReason=[NSString stringWithFormat:@"control gate failed %d: %s; %@",rc,hua_kernelError,initWaiting?@"waiting for explicit config event (maximum two retries); band/nice not requested":@"latched; manual inspection/restart required"];}
  else {ready=YES;initWaiting=NO;faultReason=nil;}
 }
 if(requested&&!ready&&!probeAttempted){probeAttempted=YES;int rc=hua_identity();if(rc)probeError=@(hua_kernelError);else {ready=YES;probeError=nil;}}
 if(on&&initWaiting){on=NO;[errors addObject:faultReason?:@"initialization pending; band/nice not requested"];}
 if(controlDue&&on&&(!active||![last isEqual:c])&&hua_conflict()){on=NO;[errors addObject:@"competing swap process detected; controller paused"];}
 if(on&&fault){on=NO;[errors addObject:faultReason?:@"latched kernel error; inspect and manually restart controller"];}
 BOOL targetsChanged=!last||![(last[@"files"]?:@5) isEqual:f]||![(last[@"swapAll"]?:@YES) isEqual:swap]||![(last[@"freezeOptimization"]?:@NO) isEqual:freeze];
 if(controlDue&&on&&(!active||targetsChanged)){int identity=hua_identity();int r=identity?:hua_apply(f.intValue,swap.boolValue,freeze.boolValue);if(r){on=NO;fault=YES;faultReason=[NSString stringWithFormat:@"apply failed code %d: %s. Latched until manually inspected/restarted; no automatic retry",r,hua_kernelError];[errors addObject:faultReason];}else {last=[c copy];applied=YES;}}
 if(controlDue&&on&&!fault)last=[c copy];
 if(controlDue){if(on)hua_protect(apps,held,errors);else {for(NSString *k in held.allKeys)hua_release(held,k,errors);for(NSString *k in st_nice.allKeys)st_niceRelease(k,errors);}}
 if(faultReason&&![errors containsObject:faultReason])[errors addObject:faultReason];
 active=on;
 // Health is control metadata, never a diagnostic timestamp. Drain ACK includes both owners.
 NSDictionary *health=@{@"serviceDate":[NSDate date],@"pid":@(getpid()),@"version":HUA_VERSION,@"buildID":HUA_BUILD_ID,@"active":@(active),@"heldProcesses":@(held.count),@"nicePendingRecords":@(st_nice.count),@"configValid":@(valid),@"configuration":c?:@{},@"errors":errors,@"controlGate":fault?@"latched":initWaiting?@"initialization pending":active?@"active":@"inactive",@"controlError":faultReason?:@"",@"initRetries":@(initRetries)};
 if(controlDue){[health writeToFile:hua_health() atomically:YES];chmod(hua_health().fileSystemRepresentation,0644);nextControl=[NSDate timeIntervalSinceReferenceDate]+15.0;controlDue=NO;}
 // This loop is the only diagnostic executor: notify_check coalesces a burst;
 // no timer or apply-event full snapshot. Apply already performs necessary guarded readback.
 // Requests never bypass/starve control.
 if(hua_sampleDue(requested,applied)){NSDictionary *fullDiagnostic=st_diagnostic(valid?c:@{},ready);NSDictionary *budgetSample=fullDiagnostic[@"budgetDetail"];
 NSMutableDictionary *status=[@{@"active":@(active),@"errors":errors,@"heldProcesses":@(held.count),@"budgetPages":budgetSample[@"value"],@"budgetDetail":budgetSample,@"files":ready?@(R32(B+0x3333184)):@"尚未启用读取",@"demotions":ready?@(R32(B+0x337090c)):@"尚未启用读取",@"pid":@(getpid()),@"bridge":@YES,@"note":@"Disabled stops enforcement and releases owned band95 to baseline20, NOT original-band restoration. Global targets remain until reboot.",@"date":[NSDate date]} mutableCopy];
 status[@"version"]=HUA_VERSION;status[@"buildID"]=HUA_BUILD_ID;status[@"configuration"]=c?:@{};status[@"lastAppliedConfiguration"]=last?:@{};status[@"configValid"]=@(valid);status[@"configSynchronized"]=@(last&&[last isEqual:c]);status[@"diagnosticGate"]=ready?@"model/build/UUID verified (read-only evidence only)":probeError?:@"not initialized";status[@"controlGate"]=fault?@"latched":initWaiting?@"initialization pending; explicit config-event retry only":active?@"active":@"inactive";status[@"controlError"]=faultReason?:@"";status[@"initRetries"]=@(initRetries);status[@"gate"]=[NSString stringWithFormat:@"control: %@; diagnostic: %@",status[@"controlGate"],status[@"diagnosticGate"]];status[@"probeNote"]=@"Probe initializes libjailbreak mappings; target parameters unchanged by diagnostic. No scan/fallback.";status[@"diagnostic"]=fullDiagnostic;NSDictionary *diagnostic=status[@"diagnostic"];NSMutableArray *deviations=[NSMutableArray array];for(NSDictionary *item in diagnostic[@"items"])if([item[@"match"] isEqual:@"mismatch"])[deviations addObject:@{@"name":item[@"name"],@"expected":item[@"expected"],@"actual":item[@"actual"],@"time":item[@"time"]}];status[@"kernelMatched"]=@(ready&&valid&&[diagnostic[@"managedCount"] unsignedIntegerValue]>0&&[diagnostic[@"matches"] unsignedIntegerValue]==[diagnostic[@"managedCount"] unsignedIntegerValue]);status[@"deviations"]=deviations;status[@"effectCheckedAt"]=diagnostic[@"checkedAt"];status[@"effectState"]=!valid?@"未知":![c[@"enabled"] boolValue]?@"未干预":!ready?@"未知":[status[@"kernelMatched"] boolValue]?@"全部匹配":@"部分生效 / 目标偏差";if(active&&deviations.count)[errors addObject:[NSString stringWithFormat:@"内核目标偏差（%@）：%@；配置同步不等于内核匹配；未自动重套",diagnostic[@"checkedAt"],deviations]];status[@"niceRecords"]=st_nicePendingSnapshot();status[@"niceCleanupHistory"]=st_niceHistory?:@[];status[@"nicePendingRecords"]=@(st_nice.count);status[@"niceLimitation"]=@"Darwin user nice -20 request only; no realtime scheduling or frame-rate guarantee. SIGKILL/crash cannot guarantee restoration. External changes relinquish enforcement until deselection/reselection.";status[@"appStatus"]=st_appStatus(apps,held,st_attempts);status[@"freezeApps"]=st_freezeApps(c[@"freezeDiagnosticApps"]?:@[]);status[@"sampleReason"]=@"explicit-request";status[@"diagnosticDate"]=status[@"date"];
 [status writeToFile:hua_status() atomically:YES];chmod(hua_status().fileSystemRepresentation,0644);notify_post("hua.snapshot-ready");}
 }
 // select wakes for config, diagnostics, or the fixed authenticated action socket.
 fd_set rf;FD_ZERO(&rf);int maxfd=-1;for(int j=0;j<4;j++){int fds[]={wakeFD,diagFD,hua_actionSocket,drainFD};int f=fds[j];if(f>=0){FD_SET(f,&rf);if(f>maxfd)maxfd=f;}}
 double remaining=nextControl-[NSDate timeIntervalSinceReferenceDate];if(remaining<0)remaining=0;struct timeval wait={(time_t)remaining,(suseconds_t)((remaining-(time_t)remaining)*1000000)};
 int rc=select(maxfd+1,&rf,NULL,NULL,&wait);if(rc>0){uint32_t event;for(int j=0;j<3;j++){int f=j==2?drainFD:j?wakeFD:diagFD;if(f>=0&&FD_ISSET(f,&rf))read(f,&event,sizeof(event));}}
 }

 notify_cancel(drainToken);notify_cancel(drainWake);if(drainFD>=0)close(drainFD);notify_cancel(diagToken);notify_cancel(configToken);notify_cancel(wakeToken);notify_cancel(diagWakeToken);if(wakeFD>=0)close(wakeFD);if(diagFD>=0)close(diagFD);NSMutableArray *errors=[NSMutableArray array];
 fprintf(stderr,"Hua stage=cleanup state=begin version=%s buildID=%s held=%lu nice=%lu\n",HUA_VERSION.UTF8String,HUA_BUILD_ID.UTF8String,(unsigned long)held.count,(unsigned long)st_nice.count);
 for(int retry=0;retry<3;retry++){for(NSString *k in held.allKeys)hua_release(held,k,errors);for(NSString *k in st_nice.allKeys)st_niceRelease(k,errors);if(!held.count&&!st_nice.count){[errors removeAllObjects];break;}}
 int cleanup=(held.count||st_nice.count||errors.count)?74:0;
 NSDictionary *final=@{@"version":HUA_VERSION,@"buildID":HUA_BUILD_ID,@"stage":@"cleanup",@"cleanupResult":@(cleanup),@"serviceDate":[NSDate date],@"pid":@(getpid()),@"active":@NO,@"heldProcesses":@(held.count),@"nicePendingRecords":@(st_nice.count),@"errors":errors,@"niceCleanupHistory":st_niceHistory?:@[]};
 if(![final writeToFile:hua_health() atomically:YES])fprintf(stderr,"Hua stage=cleanup state=health-write-failed errno=%d\n",errno);else chmod(hua_health().fileSystemRepresentation,0644);
 fprintf(stderr,"Hua stage=cleanup state=%s result=%d held=%lu nice=%lu errors=%s\n",cleanup?"incomplete":"complete",cleanup,(unsigned long)held.count,(unsigned long)st_nice.count,errors.description.UTF8String);
 flock(fd,LOCK_UN);close(fd);return cleanup;
}}
