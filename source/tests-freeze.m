#import <Foundation/Foundation.h>
#include <math.h>
#include <assert.h>
#import "Sources/HuaStatusUI.h"
int main(void){@autoreleasepool{
 NSArray *rows=st_statusRows(@{},@{});assert([rows[0] count]==2);assert([rows[0][0][@"title"] isEqual:@"一键只读刷新 / 初始化探针"]);assert([rows[0][1][@"title"] isEqual:@"复制诊断"]);unsigned actions=0;for(NSArray *section in rows)for(NSDictionary *r in section)if([r[@"title"] isEqual:@"复制诊断"]||[r[@"title"] isEqual:@"一键只读刷新 / 初始化探针"])actions++;assert(actions==2);assert(rows.count==8);
 NSDictionary *cfg=@{@"enabled":@NO,@"freezeOptimization":@NO};NSDictionary *s=@{@"configuration":cfg,@"diagnostic":@{@"managedCount":@0,@"matches":@0,@"freezeMatches":@8}};
 assert([st_homeState(@{},s,cfg) containsString:@"未干预"]);NSString *text=st_freezeRows(s,cfg)[1][@"detail"];assert([text containsString:@"未干预"]&&[text containsString:@"重启"]&&![text containsString:@"已启用"]);
 assert([st_copyDiagnostic(@{@"date":[NSDate date],@"freezeApps":@{@"evidence":@"actual"}},rows) containsString:@"actual"]);
 puts("PASS top section refresh/copy exactly once, 8 sections; off even8/8 not enabled; retained values reboot warning; copy includes complete actual frozen evidence");
 }return 0;}
