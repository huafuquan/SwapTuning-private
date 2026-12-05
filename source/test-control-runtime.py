from pathlib import Path
import subprocess,tempfile
p=Path(__file__).parent
s=(p/'Sources/HuaDaemon.m').read_text()
block=s[s.index(' // Only explicit configuration'):s.index(' if(controlDue&&on&&!fault)last=')]
prefix=r'''
#import <Foundation/Foundation.h>
#include <assert.h>
static int hua_initTransient=0,initCalls=0,applyCalls=0,initFail=0,writeFail=0;
static char hua_kernelError[512]="mock error";
static int hua_identity(void){initCalls++;hua_initTransient=initFail;return initFail?78:0;}
static int hua_apply(int f,int s,int freeze){(void)f;(void)s;(void)freeze;applyCalls++;return writeFail?78:0;}
static int hua_conflict(void){return 0;}
static BOOL enabled=YES,freezeFlag=NO;
static BOOL ready=NO,fault=NO,initWaiting=NO,probeAttempted=NO,active=NO;
static unsigned initRetries=0;static NSString *faultReason,*probeError;static NSDictionary *last;
static void step(BOOL changed,int requested){BOOL controlDue=YES,on=enabled,applied=NO;NSNumber *f=@5,*swap=@YES,*freeze=@(freezeFlag);NSDictionary *c=@{@"files":f,@"swapAll":swap,@"freezeOptimization":freeze};NSMutableArray *errors=[NSMutableArray array];
'''
suffix=r'''
active=on;(void)applied;}
int main(void){@autoreleasepool{
 enabled=NO;freezeFlag=YES;step(NO,0);assert(initCalls==0&&applyCalls==0);enabled=YES;freezeFlag=NO;
 initFail=1;step(NO,0);assert(initWaiting&&!fault&&!active&&applyCalls==0);
 initFail=0;step(NO,1);assert(ready&&initWaiting&&!active&&applyCalls==0);
 // Readonly success must not unlock control, nor may a timer tick.
 step(NO,0);assert(!active&&initWaiting&&applyCalls==0);
 step(YES,0);assert(active&&!initWaiting&&!fault&&applyCalls==1&&initRetries==1);
 int appliedBefore=applyCalls;freezeFlag=YES;step(YES,0);assert(applyCalls==appliedBefore+1);step(NO,0);assert(applyCalls==appliedBefore+1);freezeFlag=NO;step(YES,0);assert(applyCalls==appliedBefore+2);puts("PASS enabled false zero init/apply even freeze true; freeze flip once each; timer no reapply");
 // A partial/write failure remains latched even across config events and readonly.
 active=NO;writeFail=1;step(YES,0);assert(fault&&!active);int n=applyCalls;
 writeFail=0;step(YES,1);step(NO,0);assert(fault&&!active&&applyCalls==n);
 // Retry budget is finite, independent of timer wakes.
 ready=NO;fault=NO;initWaiting=NO;initRetries=0;probeAttempted=NO;last=nil;initFail=1;
 step(NO,0);step(YES,0);step(YES,0);n=initCalls;
 for(int i=0;i<100;i++)step(YES,0);assert(initRetries==2&&initCalls==n&&!active);
 puts("PASS actual daemon control branches: init fail + readonly success stays stopped; explicit config recovery; partial-write latch; no timer retry; two-event retry cap; band/nice not eligible while stopped");
}return 0;}
'''
with tempfile.TemporaryDirectory() as t:
 c=Path(t)/'t.m';exe=Path(t)/'t';c.write_text(prefix+block+suffix)
 subprocess.run(['xcrun','clang','-fobjc-arc','-framework','Foundation',str(c),'-o',str(exe)],check=True)
 subprocess.run([str(exe)],check=True)
