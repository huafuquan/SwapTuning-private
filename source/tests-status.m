#import <Foundation/Foundation.h>
#include <math.h>
#include <assert.h>
#import "Sources/HuaStatusUI.h"
int main(void){@autoreleasepool{
 NSDictionary *mixed=@{@"running":@3,@"verified95":@2,@"verifiedNice":@1,@"verifiedBoth":@1,@"unknownBand":@1,@"unknownNice":@1};
 NSString *s=st_protectionSummary(mixed,YES);assert([s containsString:@"band95：2/3"]&&[s containsString:@"nice -20：1/3"]&&[s containsString:@"读取未知"]);puts("PASS mixed apps independent band/nice verified counts and unknowns");
 s=st_protectionSummary(@{@"running":@0},YES);assert([s containsString:@"无运行应用"]);puts("PASS zero running apps explicit");
 s=st_protectionSummary(mixed,NO);assert([s containsString:@"过期"]&&![s containsString:@"2/3"]);puts("PASS expired summary removes previous successes");
 s=st_protectionSummary(@{@"running":@"unknown"},YES);assert([s containsString:@"枚举失败"]);puts("PASS failed enumeration unknown");
 NSDictionary *raw=@{@"date":[NSDate dateWithTimeIntervalSinceNow:-100],@"appStatus":mixed,@"oldSuccessMarker":@"must not export stale values"};
 NSArray *rows=st_statusRows(raw,@{@"files":@5});s=st_copyDiagnostic(raw,rows);assert([s containsString:@"oldSuccessMarker"]&&[s containsString:@"must not export stale values"]);puts("PASS historical diagnostic retained with historical label; not online evidence");
 raw=@{@"date":[NSDate date],@"appStatus":mixed,@"actualNice":@7};s=st_copyDiagnostic(raw,@[]);assert([s containsString:@"actualNice"]);puts("PASS fresh diagnostic preserves actual sampled values");
 puts("ALL STATUS MOCK TESTS PASSED");return 0;
}}
