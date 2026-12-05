#import <Foundation/Foundation.h>
#include <assert.h>
#import "Sources/HuaDrain.h"
int main(void){@autoreleasepool{
 NSDate *start=[NSDate dateWithTimeIntervalSinceNow:-1];
 NSMutableDictionary *s=[@{@"serviceDate":[NSDate date],@"date":[NSDate date],@"version":@"2.5.0",@"active":@NO,@"heldProcesses":@0,@"nicePendingRecords":@0} mutableCopy];
 assert(hua_ackFresh(s,@"date",start)&&hua_ackClean(s));puts("PASS 2.5 fullsnapshot fresh clean");
 for(NSString *v in @[@"2.6.0",@"2.6.1",@"2.6.2"]){s[@"version"]=v;assert(hua_ackFresh(s,@"serviceDate",start)&&hua_ackClean(s));}puts("PASS 2.6/2.6.1/2.6.2 health fresh clean");
 s[@"serviceDate"]=[start dateByAddingTimeInterval:-1];assert(!hua_ackFresh(s,@"serviceDate",start));puts("PASS stale rejected");
 s[@"serviceDate"]=[NSDate dateWithTimeIntervalSinceNow:10];assert(!hua_ackFresh(s,@"serviceDate",start));puts("PASS future rejected");
 for(NSString *key in @[@"active",@"heldProcesses",@"nicePendingRecords"]){s[key]=@1;assert(!hua_ackClean(s));s[key]=@0;[s removeObjectForKey:key];assert(!hua_ackClean(s));s[key]=@"0";assert(!hua_ackClean(s));s[key]=@0;}puts("PASS active/held/nice positive missing wrong type refused");
 assert(!hua_ackClean(nil)&&!hua_ackFresh(nil,@"date",start));puts("PASS unreadable refused");
 puts("HOST validator tests only; no device operations");return 0;}}
