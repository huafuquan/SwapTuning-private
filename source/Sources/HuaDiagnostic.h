#import "HuaEvidence.h"
// Permanent read-only diagnostics. Never calls apply, verify, kwrite or setband.
static NSDictionary *st_diagnostic(NSDictionary *c,BOOL ready){
 NSDictionary *before=hua_counts(ready);NSDate *sampleStart=[NSDate date];
 NSMutableArray *items=[NSMutableArray array];unsigned matches=0,managedCount=0,freezeMatches=0;
 BOOL enabled=[c[@"enabled"] boolValue],freeze=[c[@"freezeOptimization"] boolValue];
 for(unsigned i=0;i<COUNT;i++){
  BOOL managed=enabled&&hua_managed(i,freeze);
  uint64_t goal=i==0?[c[@"files"]?:@5 unsignedLongLongValue]:i==3?[c[@"swapAll"]?:@YES boolValue]:P[i].goal;
  NSMutableDictionary *row=[@{@"name":@(P[i].name),@"target":@(goal),@"source":@"fixed UUID kread",@"width":@(P[i].width),@"time":[NSDate date],@"expected":managed?@(goal):@"未干预",@"managed":@(managed),@"actual":@"unknown",@"kernel":@"unknown",@"match":managed?@"unknown":@"未干预",@"targetMatch":@"unknown"} mutableCopy];
  BOOL cross=YES;uint32_t seconds=0;
  if(i>=3){char key[128];snprintf(key,sizeof(key),"kern.memorystatus_%s",P[i].name);errno=0;int rc=u32sys(key,&seconds);cross=!rc;row[@"sysctl"]=rc?@"unknown":@(seconds);row[@"sysctlErrno"]=@(rc?(errno?:EPROTO):0);}
  if(ready){uint64_t v=readitem(&P[i]);row[@"actual"]=@(v);row[@"kernel"]=@(v);
   if(i>=10){uint32_t freq=R32(B+0x3308000);row[@"frequency"]=@(freq);row[@"unit"]=@"64-bit ticks; sysctl 32-bit seconds";row[@"secondsFromTicks"]=freq?@((double)v/freq):@"unknown";cross=cross&&freq==24000000&&v/freq==seconds&&v%freq==0;}
   else if(i>=3)cross=cross&&v==seconds;
   row[@"crossVerified"]=@(cross);row[@"targetMatch"]=!cross?@"unknown":v==goal?@"match":@"mismatch";
   if(managed)row[@"match"]=row[@"targetMatch"];
   if(i>=4&&[row[@"targetMatch"] isEqual:@"match"])freezeMatches++;
  }
  if(managed){managedCount++;if([row[@"match"] isEqual:@"match"])matches++;}
  [items addObject:row];
 }
 uint32_t demotions=0;int de=u32sys("kern.memorystatus_max_freeze_demotions_daily",&demotions);
 NSDictionary *budgetDetail=hua_budget();NSDictionary *directory=hua_swapfiles();
 struct xsw_usage usage={0};size_t len=sizeof(usage);errno=0;int ue=sysctlbyname("vm.swapusage",&usage,&len,NULL,0);int uerrno=ue?errno:0;if(!ue&&len!=sizeof(usage)){ue=-1;uerrno=EPROTO;}NSDictionary *after=hua_counts(ready);BOOL changed=ready&&(![before[@"config"] isEqual:after[@"config"]]||![before[@"actualfiles"] isEqual:after[@"actualfiles"]]);
 return @{@"sampleStart":sampleStart,@"sampleEnd":[NSDate date],@"countsBefore":before,@"countsAfter":after,@"samplingChanged":@(changed),@"samplingState":!ready?@"counts unavailable":changed?@"采样期间有变化":@"前后计数相同（不保证期间未变化）",@"directory":directory,@"budgetDetail":budgetDetail,@"items":items,@"matches":@(matches),@"managedCount":@(managedCount),@"freezeMatches":@(freezeMatches),@"freezeTargetCount":@8,@"freezeRequested":@(freeze),@"freezeIntervention":@(enabled&&freeze),@"freezeNote":enabled&&freeze?@"参数匹配不是进程已冻结保证":@"未干预；此前已写值需整机重启恢复，关闭不主动复位",@"conclusion":!managedCount?@"未干预":!ready?@"unknown":matches==managedCount?@"all matched":matches?@"partial match":@"none matched",@"actualFiles":ready?@(R32(B+0x3333184)):@"unknown",@"demotionsKernel":ready?@(R32(B+0x337090c)):@"unknown",@"demotionsSysctl":de?@"unknown":@(demotions),@"demotionsRequired":@2,@"budgetPages":budgetDetail[@"value"],@"swapusage":ue?@{@"error":@(uerrno),@"returnedSize":@(len),@"expectedSize":@(sizeof(usage))}:@{@"totalBytes":@(usage.xsu_total),@"usedBytes":@(usage.xsu_used),@"availableBytes":@(usage.xsu_avail),@"returnedSize":@(len),@"expectedSize":@(sizeof(usage)),@"error":@0},@"checkedAt":[NSDate date],@"readOnly":@YES};
}
