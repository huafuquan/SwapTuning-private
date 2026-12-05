#import <Foundation/Foundation.h>
#include <math.h>
#include <assert.h>
#import "Sources/HuaStatusUI.h"
int main(void){@autoreleasepool{
 NSDate *date=[NSDate dateWithTimeIntervalSince1970:1796374011];NSTimeInterval original=date.timeIntervalSince1970;
 [NSTimeZone setDefaultTimeZone:[NSTimeZone timeZoneWithName:@"Asia/Shanghai"]];NSString *cn=st_localTime(date);assert([cn hasSuffix:@"16:46:51"]);puts("PASS Asia/Shanghai converts UTC NSDate to 16:46:51");
 [NSTimeZone setDefaultTimeZone:[NSTimeZone timeZoneWithName:@"America/Los_Angeles"]];NSString *us=st_localTime(date);assert([us hasSuffix:@"00:46:51"]);assert(![us isEqual:cn]);puts("PASS timezone change uses current local timezone");
 [NSTimeZone setDefaultTimeZone:[NSTimeZone timeZoneWithName:@"Pacific/Honolulu"]];NSString *hi=st_localTime(date);assert([hi hasSuffix:@"22:46:51"]);NSString *past=st_localTime([date dateByAddingTimeInterval:-86400]);assert([past hasSuffix:@"22:46:51"]&&[past containsString:@"2026-12-02"]);puts("PASS cross-day timezone displays actual local date");
 assert(date.timeIntervalSince1970==original);assert([st_localTime(@"invalid") isEqual:@"未知"]);puts("PASS original NSDate unchanged and invalid date unknown");
 assert([st_capacity(@8) isEqual:@"1 GB"]&&[st_capacity(@5) isEqual:@"640 MB"]);
 assert([st_usage(@{@"usedBytes":@11534336,@"totalBytes":@939524096}) isEqual:@"1.23% · 11 / 896 MB"]);assert([st_usage(@{@"totalBytes":@0}) isEqual:@"未知"]);puts("PASS compact capacity and actual usage ratio with zero denominator unknown");
 NSString *s=st_protectionSummary(@{@"running":@1,@"verified95":@1,@"verifiedNice":@1,@"verifiedBoth":@1},YES);assert([s containsString:@"band95：1/1"]&&[s containsString:@"nice -20：1/1"]&&![s containsString:@"双项均核验"]&&![s containsString:@"（"]);puts("PASS independent counts without parenthetical or combined-success line");
 s=st_protectionSummary(@{@"running":@1,@"verified95":@1,@"verifiedNice":@1},NO);assert([s containsString:@"未知"]&&![s containsString:@"1/1"]);puts("PASS expired summary does not reuse success counts");
 NSMutableArray *items=[NSMutableArray array];for(NSString *name in @[@"config",@"reclaim_threshold",@"reclaim_minimum"])[items addObject:@{@"name":name,@"kernel":@8,@"expected":@8,@"match":@"matched"}];[items addObject:@{@"name":@"swap_all_apps",@"sysctl":@1,@"sysctlErrno":@0}];NSArray *rows=st_statusRows(@{@"date":[NSDate date],@"diagnostic":@{@"items":items,@"checkedAt":date}},@{});for(NSUInteger i=0;i<3;i++){NSString *detail=rows[3][i][@"detail"];assert([detail containsString:@"来源：固定偏移读取（无 sysctl）"]&&![detail containsString:@"errno"]&&![detail containsString:@"+0000"]);}assert([rows[3][3][@"detail"] containsString:@"sysctl 1 (errno 0)"]);puts("PASS no-sysctl source labels only on three actual no-interface items; real sysctl and errno retained; local detail timestamps");
 NSDictionary *cfg=@{@"apps":@[@"x"],@"files":@8};NSMutableDictionary *snap=[@{@"date":[NSDate date],@"configuration":cfg,@"appStatus":@{@"running":@1,@"verified95":@1,@"verifiedNice":@1}} mutableCopy];
 assert([st_homeProtectionSummary(snap,cfg) isEqual:@"1/1 band 95·1/1 nice -20"]);
 snap[@"appStatus"]=@{@"running":@2,@"verified95":@1,@"verifiedNice":@0};assert([st_homeProtectionSummary(snap,cfg) isEqual:@"1/2 band 95·0/2 nice -20"]);
 snap[@"appStatus"]=@{@"running":@1,@"verified95":@1,@"verifiedNice":@0,@"unknownNice":@1};assert([st_homeProtectionSummary(snap,cfg) isEqual:@"1/1 band 95·?/1 nice -20"]);
 snap[@"appStatus"]=@{@"running":@0,@"verified95":@0,@"verifiedNice":@0};assert([st_homeProtectionSummary(snap,cfg) containsString:@"无运行"]);
 snap[@"date"]=[NSDate dateWithTimeIntervalSinceNow:-100];assert([st_homeProtectionSummary(snap,cfg) containsString:@"历史/未知"]);
 assert([st_homeProtectionSummary(@{},cfg) containsString:@"?/?"]);
 NSDictionary *health=@{@"serviceDate":[NSDate date],@"active":@YES,@"controlGate":@"active"};
 NSMutableArray *ten=[NSMutableArray array];for(NSString *name in @[@"config",@"reclaim_threshold",@"reclaim_minimum",@"swap_all_apps",@"freeze_private_shared_pages_ratio",@"freeze_max_candidate_band",@"freeze_min_processes",@"freeze_pages_min",@"freeze_pages_max",@"freeze_processes_max"])[ten addObject:@{@"name":name,@"match":@"match",@"managed":@YES}];
 NSMutableDictionary *diag=[@{@"items":ten,@"managedCount":@10,@"matches":@10,@"checkedAt":[NSDate date],@"swapusage":@{@"usedBytes":@14344520,@"totalBytes":@939524096}} mutableCopy];snap[@"diagnostic"]=diag;
 assert([st_homeState(health,snap,cfg) isEqual:@"运行中·全部匹配·10/10"]);
 NSString *capacity=st_homeCapacity(cfg,snap);assert([capacity isEqual:@"1GB·8个文件·1.53%·14/896 MB"]);assert(![capacity containsString:@"文件· "]);
 ten[0]=@{@"name":@"config",@"match":@"mismatch",@"managed":@YES};diag[@"matches"]=@9;assert([st_homeState(health,snap,cfg) isEqual:@"运行中·部分匹配·9/10"]);
 ten[0]=@{@"name":@"config",@"match":@"unknown",@"managed":@YES};assert([st_homeState(health,snap,cfg) containsString:@"诊断未知"]);
 assert([st_homeState(health,@{@"configSynchronized":@YES},cfg) containsString:@"诊断未知"]);
 ten[0]=@{@"name":@"config",@"match":@"match",@"managed":@YES};diag[@"matches"]=@10;diag[@"checkedAt"]=[NSDate dateWithTimeIntervalSinceNow:-100];assert([st_homeState(health,snap,cfg) containsString:@"历史全部匹配"]);assert([st_homeCapacity(cfg,snap) hasSuffix:@"历史"]);
 diag[@"checkedAt"]=[NSDate date];diag[@"swapusage"]=@{@"usedBytes":@0,@"totalBytes":@0};assert([st_homeCapacity(cfg,snap) isEqual:@"1GB·8个文件·暂无swap"]);
 diag[@"swapusage"]=@{@"usedBytes":@1073741824,@"totalBytes":@1073741824};assert([st_homeCapacity(cfg,snap) isEqual:@"1GB·8个文件·100.00%·1024/1024 MB"]);
 diag[@"swapusage"]=@{@"usedBytes":@1099511627776,@"totalBytes":@2199023255552};assert([st_homeCapacity(@{@"files":@32},snap) isEqual:@"4GB·32个文件·50.00%·1048576/2097152 MB"]);
 diag[@"swapusage"]=@{@"error":@1};assert([st_homeCapacity(cfg,snap) containsString:@"用量未知"]);
 assert([st_controlSummary(@{@"active":@YES,@"controlGate":@"latched"},YES) isEqual:@"控制故障·已锁存"]);
 assert([st_homeState(@{@"serviceDate":[NSDate dateWithTimeIntervalSinceNow:-100],@"active":@YES,@"controlGate":@"active"},snap,cfg) hasPrefix:@"离线/未知"]);
 puts("PASS ui1 exact three rows; independent band/nice; partial/unknown/zero/history; actual unrounded ratio; 100 percent/large values; health gating; no space after file separator");
 puts("ALL UI TIMEZONE TESTS PASSED");return 0;
}}
