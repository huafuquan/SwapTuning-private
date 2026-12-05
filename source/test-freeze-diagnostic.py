from pathlib import Path
import subprocess,tempfile
p=Path(__file__).parent
s=(p/'Sources/HuaDiagnostic.h').read_text();block=s[s.index(' NSMutableArray *items='):s.index(' uint32_t demotions=')]
prefix=r'''
#import <Foundation/Foundation.h>
#include <assert.h>
#include <stdint.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>
typedef struct{const char*name;uint32_t off;int width;uint64_t goal,old;} Item;
static Item P[]={{"config",1,4,5,0},{"reclaim_threshold",2,8,UINT64_MAX,0},{"reclaim_minimum",3,8,UINT64_MAX,0},{"swap_all_apps",4,4,1,0},{"freeze_private_shared_pages_ratio",5,4,0,0},{"freeze_max_candidate_band",6,4,40,0},{"freeze_min_processes",7,4,0,0},{"freeze_pages_min",8,4,64,0},{"freeze_pages_max",9,4,2147483647,0},{"freeze_processes_max",10,4,32,0},{"sysprocs_idle_delay_time",11,8,0,0},{"apps_idle_delay_time",12,8,0,0}};
#define COUNT 12
static uint64_t B=0;static int fail=0;
static int hua_managed(unsigned i,int f){return i<4||f;}
static uint64_t readitem(Item *i){return i->goal;}
static uint32_t R32(uint64_t a){(void)a;return 24000000;}
static int u32sys(const char*k,uint32_t*v){if(fail){errno=EPERM;return -1;}for(unsigned i=3;i<COUNT;i++)if(strstr(k,P[i].name)){*v=P[i].goal;return 0;}return -1;}
static NSDictionary *sample(NSDictionary *c,BOOL ready){
'''
suffix=r'''
 return @{@"items":items,@"matches":@(matches),@"managedCount":@(managedCount),@"freezeMatches":@(freezeMatches)};}
int main(void){@autoreleasepool{
 NSDictionary *r=sample(@{@"enabled":@YES},YES);assert([r[@"managedCount"] intValue]==4&&[r[@"matches"] intValue]==4);assert([r[@"items"][4][@"match"] isEqual:@"未干预"]);assert([r[@"items"][4][@"actual"] isEqual:@0]);
 r=sample(@{@"enabled":@NO,@"freezeOptimization":@YES},YES);assert([r[@"managedCount"] intValue]==0&&[r[@"matches"] intValue]==0);
 r=sample(@{@"enabled":@YES,@"freezeOptimization":@YES},YES);assert([r[@"managedCount"] intValue]==12&&[r[@"matches"] intValue]==12&&[r[@"freezeMatches"] intValue]==8);
 fail=1;r=sample(@{@"enabled":@YES,@"freezeOptimization":@YES},YES);assert([r[@"matches"] intValue]==3&&[r[@"items"][10][@"targetMatch"] isEqual:@"unknown"]);
 r=sample(@{@"enabled":@YES,@"freezeOptimization":@YES},NO);assert([r[@"matches"] intValue]==0&&[r[@"items"][4][@"actual"] isEqual:@"unknown"]);
 puts("PASS actual diagnostic block: legacy missing key defaults off4; disabled0; on12 including8freeze; retained actual while unmanaged; sysctl failure unknown not match; identity not ready unknown; zero apply calls");
 }return 0;}
'''
with tempfile.TemporaryDirectory() as t:
 c=Path(t)/'t.m';e=Path(t)/'t';c.write_text(prefix+block+suffix);subprocess.run(['xcrun','clang','-fobjc-arc','-framework','Foundation',str(c),'-o',str(e)],check=True);subprocess.run([str(e)],check=True)
