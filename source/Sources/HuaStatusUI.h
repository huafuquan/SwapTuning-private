#include <notify.h>
#include <sys/sysctl.h>
static NSString *st_localTime(id date);
static id st_displayValue(id x){
 if([x isKindOfClass:NSDate.class])return st_localTime(x);
 if([x isKindOfClass:NSDictionary.class]){NSMutableDictionary *out=[NSMutableDictionary dictionary];for(id key in x)out[key]=st_displayValue(x[key]);return out;}
 if([x isKindOfClass:NSArray.class]){NSMutableArray *out=[NSMutableArray array];for(id value in x)[out addObject:st_displayValue(value)];return out;}
 return x?:@"未知";
}
static NSString *st_value(id x){return [st_displayValue(x) description];}
static NSString *st_size(id x){if(![x isKindOfClass:NSNumber.class])return @"未知";double b=[x doubleValue];return b>=1073741824?[NSString stringWithFormat:@"%.2f GB (GiB, 1024³ B)",b/1073741824]:[NSString stringWithFormat:@"%.1f MB (MiB, 1024² B)",b/1048576];}
// Format only the presentation; the original NSDate remains the freshness source.
static NSString *st_localTime(id date){
 if(![date isKindOfClass:NSDate.class])return @"未知";
 NSDateFormatter *f=[NSDateFormatter new];f.locale=NSLocale.currentLocale;f.timeZone=NSTimeZone.defaultTimeZone;
 f.dateFormat=[NSCalendar.currentCalendar isDateInToday:date]?@"HH:mm:ss":@"yyyy-MM-dd HH:mm:ss";
 return [f stringFromDate:date];
}
static __attribute__((unused)) NSString *st_capacity(id files){
 if(![files isKindOfClass:NSNumber.class])return @"未知";
 double mb=[files doubleValue]*128;
 return mb>=1024?[NSString stringWithFormat:@"%g GB",mb/1024]:[NSString stringWithFormat:@"%g MB",mb];
}
// Usage ratio only, not a measure of performance efficiency.
static __attribute__((unused)) NSString *st_usage(NSDictionary *u){
 id used=u[@"usedBytes"],total=u[@"totalBytes"];
 if(![used isKindOfClass:NSNumber.class]||![total isKindOfClass:NSNumber.class]||[total doubleValue]<=0)return @"未知";
 return [NSString stringWithFormat:@"%.2f%% · %.0f / %.0f MB",100*[used doubleValue]/[total doubleValue],[used doubleValue]/1048576,[total doubleValue]/1048576];
}
static NSString *st_protectionSummary(NSDictionary *a,BOOL fresh){
 if(!fresh)return @"内存保护 band95：未知 · 样本过期\nCPU 优先 nice -20：未知 · 样本过期";
 id n=a[@"running"];if(![n isKindOfClass:NSNumber.class])return @"内存保护 band95：未知\nCPU 优先 nice -20：未知 · 进程枚举失败";
 if(![n unsignedIntegerValue])return @"无运行应用\n内存保护 band95：0/0\nCPU 优先 nice -20：0/0";
 NSString *b=[NSString stringWithFormat:@"%@/%@",st_value(a[@"verified95"]),n],*c=[NSString stringWithFormat:@"%@/%@",st_value(a[@"verifiedNice"]),n];
 if([a[@"unknownBand"] unsignedIntegerValue])b=[b stringByAppendingFormat:@" · %@ 应用读取未知",a[@"unknownBand"]];
 if([a[@"unknownNice"] unsignedIntegerValue])c=[c stringByAppendingFormat:@" · %@ 应用读取未知",a[@"unknownNice"]];
 return [NSString stringWithFormat:@"内存保护 band95：%@\nCPU 优先 nice -20：%@",b,c];
}
#import "HuaVersion.h"
static NSString *st_copyDiagnostic(NSDictionary *raw,NSArray *rows){
 NSDate *date=raw[@"date"];BOOL fresh=[date isKindOfClass:NSDate.class]&&YES;
 if(!fresh)return [NSString stringWithFormat:@"SwapTuning %@ / %@ 只读诊断\n样本过期：当前实际band/nice/内核值均未知；不复用历史成功。历史采样时间 %@\n%@",HUA_VERSION,HUA_BUILD_ID,date?:@"unknown",rows];
 return [NSString stringWithFormat:@"SwapTuning %@ / %@ 只读诊断（历史采样，不等于实时状态）\n%@\n%@",HUA_VERSION,HUA_BUILD_ID,raw,rows];
}
static NSArray *st_freezeRows(NSDictionary *s,NSDictionary *config){
 NSDictionary *d=s[@"diagnostic"]?:@{},*f=s[@"freezeApps"]?:@{};
 BOOL requested=[config[@"freezeOptimization"] boolValue],intervention=requested&&[config[@"enabled"] boolValue];
 BOOL synced=[s[@"configuration"] isEqual:config];
 NSMutableArray *rows=[NSMutableArray arrayWithObjects:@{@"title":@"选择冻结诊断App（不保护）",@"detail":@"可选择未加入后台保护的App；点此选择，返回后手动刷新。"},@{@"title":@"冻结优化 · 参数诊断",@"detail":[NSString stringWithFormat:@"开关 %@ · 总开关 %@ · 干预 %@\n采样配置一致 %@ · 最近应用配置 %@\n八项目标匹配 %@/8（不是进程冻结数量）\n%@\n身份 %@ · 采样 %@\n控制错误 %@",requested?@"开":@"关",[config[@"enabled"] boolValue]?@"开":@"关",intervention?@"已请求，见读回":@"未干预",synced?@"是":@"否/未知",st_value(s[@"lastAppliedConfiguration"]),st_value(d[@"freezeMatches"]),intervention?@"参数需逐项kread及sysctl交叉核验":@"已关闭/未干预；此前已写值需整机重启恢复",st_value(s[@"diagnosticGate"]),st_value(d[@"checkedAt"]),st_value(s[@"controlError"])]},nil];
 for(NSDictionary *r in d[@"items"]){NSString *name=r[@"name"];if(![name hasPrefix:@"freeze_"]&&![name containsString:@"idle_delay_time"])continue;
 [rows addObject:@{@"title":name,@"detail":[NSString stringWithFormat:@"策略目标 %@ · 实际 %@ · 目标核验 %@\n受控状态 %@ · sysctl %@ · errno %@\n宽度 %@ · 单位 %@ · frequency %@ · 换算秒 %@\n采样 %@",st_value(r[@"target"]),st_value(r[@"actual"]),st_value(r[@"targetMatch"]),st_value(r[@"match"]),st_value(r[@"sysctl"]),st_value(r[@"sysctlErrno"]),st_value(r[@"width"]),r[@"unit"]?:@"32-bit integer",st_value(r[@"frequency"]),st_value(r[@"secondsFromTicks"]),st_value(r[@"time"])]}];}
 [rows addObject:@{@"title":@"逐App真实冻结标志",@"detail":[NSString stringWithFormat:@"来源 %@\n采样 %@\n%@",st_value(f[@"source"]),st_value(f[@"checkedAt"]),f[@"limitation"]?:@"尚未采样；未知"]}];
 for(NSDictionary *app in f[@"apps"])[rows addObject:@{@"title":app[@"bundleID"],@"detail":[NSString stringWithFormat:@"%@\n%@",st_value(app[@"state"]),st_value(app[@"processes"])]}];
 return rows;
}
static NSArray *st_statusRows(NSDictionary *s,NSDictionary *config){
 NSDictionary *d=s[@"diagnostic"]?:@{},*a=s[@"appStatus"]?:@{},*u=d[@"swapusage"]?:@{};NSDate *date=s[@"date"];BOOL fresh=[date isKindOfClass:NSDate.class]&&YES;NSMutableArray *kernel=[NSMutableArray array];id kernelFiles=nil;for(NSDictionary *r in d[@"items"])if([r[@"name"] isEqual:@"config"])kernelFiles=r[@"kernel"];BOOL synced=fresh&&[s[@"configuration"] isEqual:config]&&[s[@"configSynchronized"] boolValue];
 for(NSDictionary *r in d[@"items"]){BOOL noSysctl=[@[@"config",@"reclaim_threshold",@"reclaim_minimum"] containsObject:r[@"name"]]&&!r[@"sysctl"]&&!r[@"sysctlErrno"];NSString *source=noSysctl?@"来源：固定偏移读取（无 sysctl）":[NSString stringWithFormat:@"来源 固定UUID偏移 kread；sysctl %@ (errno %@)",st_value(r[@"sysctl"]),st_value(r[@"sysctlErrno"])];[kernel addObject:@{@"title":st_value(r[@"name"]),@"detail":[NSString stringWithFormat:@"目标 %@ · 内核 %@ · %@\n%@\n采样 %@",st_value(r[@"expected"]),st_value(r[@"kernel"]),st_value(r[@"match"]),source,st_value(d[@"checkedAt"])]}];}
 if(!kernel.count)for(NSString *name in @[@"config",@"reclaim_threshold",@"reclaim_minimum",@"swap_all_apps",@"freeze_private_shared_pages_ratio",@"freeze_max_candidate_band",@"freeze_min_processes",@"freeze_pages_min",@"freeze_pages_max",@"freeze_processes_max"])[kernel addObject:@{@"title":name,@"detail":@"内核未知 / 未采样；不得推定匹配"}];
 NSMutableArray *apps=[NSMutableArray arrayWithObject:@{@"title":@"保护实效汇总（按App计数）",@"detail":[NSString stringWithFormat:@"选中 %@ · 运行 %@ · 本服务持有 %@ · 当前95核验 %@\n检查 %@ · %@\n非永不杀/非持续后台执行保证",st_value(a[@"selected"]),st_value(a[@"running"]),st_value(a[@"held"]),st_value(a[@"verified95"]),st_value(a[@"checkedAt"]),st_value(a[@"enumeration"])]}];
 for(NSDictionary *app in a[@"apps"]){NSMutableString *text=[NSMutableString stringWithFormat:@"选中 是 · 运行 %@ · %@",st_value(app[@"running"]),st_value(app[@"state"])];for(NSDictionary *r in app[@"processes"])[text appendFormat:@"\nPID %@ · %@\n身份验证 %@ · 本服务持有 %@ · effectiveBand %@\n最近请求 %@",r[@"pid"],r[@"state"],r[@"identityVerified"],r[@"held"],r[@"effectiveBand"],st_value(r[@"lastSetCall"])];for(NSDictionary *r in app[@"processes"]){NSDictionary *n=r[@"nice"]?:@{};[text appendFormat:@"\nCPU nice 实际 %@ · 目标 %@\n本服务修改 %@ · 原值 %@ · 最后写值 %@\n读回errno %@ · 时间 %@\n设置/读回/恢复结果 %@\n策略 %@",st_value(n[@"current"]),st_value(n[@"target"]),st_value(n[@"modifiedByService"]),st_value(n[@"original"]),st_value(n[@"lastWritten"]),st_value(n[@"errno"]),st_value(n[@"checkedAt"]),st_value(n[@"events"]),st_value(n[@"policy"])];}[apps addObject:@{@"title":app[@"bundleID"],@"detail":text}];}
 [apps insertObject:@{@"title":@"内存与CPU当前核验",@"detail":st_protectionSummary(a,fresh)} atIndex:1];[apps addObject:@{@"title":@"nice责任与清理记录",@"detail":[NSString stringWithFormat:@"当前责任记录 %@\n历史清理 %@\n%@",st_value(s[@"niceRecords"]),st_value(s[@"niceCleanupHistory"]),st_value(s[@"niceLimitation"])]}];
 NSString *errors=[s[@"errors"] count]?[s[@"errors"] componentsJoinedByString:@"\n"]:@"无已记录错误（不代表已生效）";
 NSString *percent=[u[@"totalBytes"] doubleValue]>0?[NSString stringWithFormat:@"%.2f %%",100*[u[@"usedBytes"] doubleValue]/[u[@"totalBytes"] doubleValue]]:@"未知 / 总量为0";
 return @[
 @[@{@"title":@"一键只读刷新 / 初始化探针",@"detail":@""},@{@"title":@"复制诊断",@"detail":@""}],
 @[@{@"title":fresh?[NSString stringWithFormat:@"最近检测 · %@",st_value(s[@"effectState"])]:@"尚无检测快照",@"detail":[NSString stringWithFormat:@"PID %@ · 版本 %@ · 更新 %@\nactive %@ · enabled %@\n有效配置 %@ · 与最近应用配置同步 %@（不等于内核匹配）\n受控匹配 %@ · %@\n历史采样，不表示当前内核状态；刷新只读，不重新apply",st_value(s[@"pid"]),st_value(s[@"version"]),st_localTime(date),st_value(s[@"active"]),st_value(config[@"enabled"]),st_value(s[@"configValid"]),fresh?(synced?@"是":@"否"):@"未知",[NSString stringWithFormat:@"%@/%@",st_value(d[@"matches"]),st_value(d[@"managedCount"])],st_value(d[@"conclusion"])]},@{@"title":@"配置上限 / 内核上限（派生值）",@"detail":[NSString stringWithFormat:@"配置 %@ 文件 = %@\n内核上限 %@（内核config ×128 MiB）。\n已分配总量单独见swap total，不等同上限。",st_value(config[@"files"]),st_size(@([config[@"files"]?:@5 doubleValue]*134217728)),[kernelFiles isKindOfClass:NSNumber.class]?st_size(@([kernelFiles doubleValue]*134217728)):@"未知"]}],
 @[@{@"title":@"设备与内核门禁",@"detail":[NSString stringWithFormat:@"仅 iPhone15,3 / 20C65\nUUID 26260C8F-E557-B0C2-0CCE-D2AE62CA66CC\n%@\n初始化只读探针会建立libjailbreak映射（有映射副作用），不修改目标参数；不扫描。",st_value(s[@"gate"])]}],kernel,
 @[@{@"title":@"actualfiles（kread）",@"detail":st_value(d[@"actualFiles"])},@{@"title":@"swap total（vm.swapusage）",@"detail":st_size(u[@"totalBytes"])},@{@"title":@"swap used（vm.swapusage）",@"detail":st_size(u[@"usedBytes"])},@{@"title":@"swap free / available（vm.swapusage）",@"detail":st_size(u[@"availableBytes"])},@{@"title":@"swap used percent（used/total派生）",@"detail":percent},@{@"title":@"demotions（只读，保留2）",@"detail":[NSString stringWithFormat:@"内核 %@ · sysctl %@ · required 2",st_value(d[@"demotionsKernel"]),st_value(d[@"demotionsSysctl"])]},@{@"title":@"budget pages（sysctl，只读）",@"detail":[NSString stringWithFormat:@"%@\n辅助值采样 %@ · swap errno %@",st_value(d[@"budgetDetail"]),st_value(d[@"checkedAt"]),st_value(u[@"error"])]}],apps,
 @[@{@"title":@"错误 / 限制",@"detail":[NSString stringWithFormat:@"%@\n%@\n%@\n预算独立错误与类型证据：%@\n\nswap 文件与扩容检查：\n采样 %@ 至 %@\n前 %@\n后 %@\n%@\n真实系统目录 %@\nvm.swapusage %@\n目录条目数不等同active内核计数；无法访问不是0。",errors,st_value(s[@"probeNote"]),st_value(s[@"note"]),st_value(d[@"budgetDetail"]),st_value(d[@"sampleStart"]),st_value(d[@"sampleEnd"]),st_value(d[@"countsBefore"]),st_value(d[@"countsAfter"]),st_value(d[@"samplingState"]),st_value(d[@"directory"]),st_value(d[@"swapusage"]) ]}],st_freezeRows(s,config)];
}

// Read-only presentation freshness; never changes daemon sampling/control.
static BOOL st_recent(id date){return [date isKindOfClass:NSDate.class]&&fabs([date timeIntervalSinceNow])<=45;}
static NSString *st_homeProtectionSummary(NSDictionary *sample,NSDictionary *config){
 NSDictionary *a=sample[@"appStatus"]?:@{};
 BOOL same=[sample[@"configuration"][@"apps"] isEqual:config[@"apps"]];
 BOOL fresh=st_recent(a[@"checkedAt"]?:sample[@"date"]);
 id n=same&&[a[@"running"] isKindOfClass:NSNumber.class]?a[@"running"]:@"?";
 id band=same&&[a[@"verified95"] isKindOfClass:NSNumber.class]&&![a[@"unknownBand"] unsignedIntegerValue]?a[@"verified95"]:@"?";
 id nice=same&&[a[@"verifiedNice"] isKindOfClass:NSNumber.class]&&![a[@"unknownNice"] unsignedIntegerValue]?a[@"verifiedNice"]:@"?";
 return [NSString stringWithFormat:@"%@/%@ band 95·%@/%@ nice -20%@%@",band,n,nice,n,[n isEqual:@0]?@"·无运行":@"",fresh?@"":@"·历史/未知"];
}
static NSString *st_controlSummary(NSDictionary *h,BOOL online){
 if(!online)return @"离线/未知";
 NSString *gate=h[@"controlGate"];
 if([gate isEqual:@"latched"])return @"控制故障·已锁存";
 if([gate hasPrefix:@"initialization pending"])return @"初始化待恢复";
 return [h[@"active"] boolValue]&&[gate isEqual:@"active"]?@"运行中":@"控制未运行";
}
static NSString *st_homeState(NSDictionary *h,NSDictionary *s,NSDictionary *config){
 NSString *run=st_controlSummary(h,st_recent(h[@"serviceDate"]));
 NSDictionary *d=s[@"diagnostic"]?:@{};NSArray *items=d[@"items"];
 NSUInteger total=[d[@"managedCount"] unsignedIntegerValue],matches=[d[@"matches"] unsignedIntegerValue];
 if(![s[@"configuration"] isEqual:config]||!d[@"managedCount"])return [run stringByAppendingString:@"·诊断未知"];
 if(!total)return [run stringByAppendingString:@"·未干预"];
 BOOL known=YES;for(NSDictionary *r in items)if([r[@"managed"] boolValue]&&![r[@"match"] isEqual:@"match"]&&![r[@"match"] isEqual:@"mismatch"])known=NO;
 if(!known)return [run stringByAppendingFormat:@"·诊断未知·?/%lu",(unsigned long)total];
 return [NSString stringWithFormat:@"%@·%@%@·%lu/%lu",run,st_recent(d[@"checkedAt"])?@"":@"历史",matches==total?@"全部匹配":matches?@"部分匹配":@"不匹配",(unsigned long)matches,(unsigned long)total];
}
static NSString *st_homeCapacity(NSDictionary *config,NSDictionary *s){
 id files=config[@"files"]?:@5;NSString *prefix=[[st_capacity(files) stringByReplacingOccurrencesOfString:@" " withString:@""] stringByAppendingFormat:@"·%@个文件",files];
 NSDictionary *d=s[@"diagnostic"]?:@{},*u=d[@"swapusage"]?:@{};id used=u[@"usedBytes"],total=u[@"totalBytes"];
 if(![total isKindOfClass:NSNumber.class]||![used isKindOfClass:NSNumber.class]||[u[@"error"] intValue]||[total doubleValue]<0||[used doubleValue]<0)return [prefix stringByAppendingString:@"·用量未知"];
 NSString *age=st_recent(d[@"checkedAt"])?@"":@"·历史";
 if([total doubleValue]==0)return [prefix stringByAppendingFormat:@"·暂无swap%@",age];
 return [prefix stringByAppendingFormat:@"·%.2f%%·%.0f/%.0f MB%@",100*[used doubleValue]/[total doubleValue],[used doubleValue]/1048576,[total doubleValue]/1048576,age];
}
