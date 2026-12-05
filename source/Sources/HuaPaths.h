#import <Foundation/Foundation.h>
#import <roothide.h>
static NSString *hua_config(void){return @(jbroot("/var/mobile/Library/Preferences/hua.SwapTuning.plist"));}
static NSString *hua_status(void){return @(jbroot("/var/mobile/Library/Preferences/hua.SwapTuning.status.plist"));}

static NSString *hua_health(void){return @(jbroot("/var/mobile/Library/Preferences/hua.SwapTuning.health.plist"));}

#import "HuaVersion.h"
