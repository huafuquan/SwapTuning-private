#include <spawn.h>
#import "HuaInstallIO.h"
#import "HuaMigration.h"
#include <sys/wait.h>
extern char **environ;
static BOOL st_spawnfailed=NO;
static NSString *st_label=@"hua.daemon";
static NSString *st_launchfile(void){return @(jbroot("/Library/LaunchDaemons/hua.daemon.plist"));}
static int st_launch(NSArray<NSString*> *args){
 st_spawnfailed=NO;NSString *path=@(jbroot("/usr/bin/launchctl"));
 if(access(path.fileSystemRepresentation,X_OK)){st_spawnfailed=YES;return errno;}
 NSMutableArray *all=[NSMutableArray arrayWithObject:path];[all addObjectsFromArray:args];
 char **av=calloc(all.count+1,sizeof(char*));for(NSUInteger i=0;i<all.count;i++)av[i]=(char*)[all[i] UTF8String];
 pid_t p=0;int rc=posix_spawn(&p,path.fileSystemRepresentation,NULL,NULL,av,environ);free(av);
 if(rc){st_spawnfailed=YES;fprintf(stderr,"Hua stage=launch spawn=%d args=%s\n",rc,args.description.UTF8String);return rc;}
 int s=0;int budget=[args.firstObject isEqual:@"bootout"]?150:20;for(int i=0;i<budget;i++){pid_t r=waitpid(p,&s,WNOHANG);if(r==p){int v=WIFEXITED(s)?WEXITSTATUS(s):128;fprintf(stderr,"Hua stage=launch args=%s exit=%d\n",args.description.UTF8String,v);return v;}if(r<0&&errno!=EINTR){st_spawnfailed=YES;return errno;}usleep(100000);}
 // Bound the CLI only; never SIGKILL or signal a PID read from historical status.
 kill(p,SIGTERM);waitpid(p,&s,WNOHANG);st_spawnfailed=YES;fprintf(stderr,"Hua stage=launch state=timeout args=%s\n",args.description.UTF8String);return 74;
}
static void st_lifecycle(NSString *stage,NSString *state,int result){
 NSDictionary *v=@{@"version":HUA_VERSION,@"buildID":HUA_BUILD_ID,@"stage":stage,@"state":state,@"result":@(result),@"date":[NSDate date],@"pid":@(getpid())};
 NSString *path=@(jbroot("/var/mobile/Library/Preferences/hua.SwapTuning.lifecycle.plist"));
 if(![v writeToFile:path atomically:YES])fprintf(stderr,"Hua stage=journal state=write-failed errno=%d\n",errno);else chmod(path.fileSystemRepresentation,0644);
 fprintf(stderr,"Hua version=%s buildID=%s stage=%s state=%s result=%d\n",HUA_VERSION.UTF8String,HUA_BUILD_ID.UTF8String,stage.UTF8String,state.UTF8String,result);
}
static BOOL st_lockFree(void){int fd=open(jbroot("/var/run/hua.lock"),O_CREAT|O_RDWR,0600);BOOL ok=fd>=0&&flock(fd,LOCK_EX|LOCK_NB)==0;if(fd>=0)close(fd);return ok;}
static int st_disableAndDrain(void){
 NSDate *stopStart=[NSDate dateWithTimeIntervalSinceNow:-1.0];
 NSMutableDictionary *c=[[NSDictionary dictionaryWithContentsOfFile:hua_config()] mutableCopy]?:[NSMutableDictionary dictionary];c[@"enabled"]=@NO;if(!c[@"files"])c[@"files"]=@5;if(!c[@"swapAll"])c[@"swapAll"]=@YES;if(!c[@"apps"])c[@"apps"]=@[];
 int io=st_writeplist(c,hua_config(),501,501,0600);if(io){st_lifecycle(@"disable",@"failed",io);return io;}
 int a=notify_post("hua.config-changed"),b=notify_post("hua.drain-request");
 fprintf(stderr,"Hua stage=notify config=%d drain=%d (advisory; stop not ACK-gated)\n",a,b);st_lifecycle(@"disable",@"committed",0);
 // Remove the auto-load entry before bootout. Preserve it in a non-plist file for
 // failed stop/install recovery, never restore it while a stop is uncertain.
 NSString *park=[st_launchfile() stringByAppendingString:@".hua-stopped"];
 if(access(st_launchfile().fileSystemRepresentation,F_OK)==0){if(rename(st_launchfile().fileSystemRepresentation,park.fileSystemRepresentation)){st_lifecycle(@"park",@"failed",errno);return 74;}}
 else if(errno!=ENOENT){st_lifecycle(@"park",@"stat-failed",errno);return 74;}
 st_lifecycle(@"stop",@"requested",0);
 for(NSString *domain in @[@"user/501/",@"system/"]){NSString *job=[domain stringByAppendingString:st_label];int probe=st_launch(@[@"print",job]);if(st_spawnfailed){st_lifecycle(@"probe",@"unavailable",74);return 74;}if(probe==0){int stop=st_launch(@[@"bootout",job]);fprintf(stderr,"Hua stage=bootout domain=%s result=%d\n",domain.UTF8String,stop);}}
 // Confirm both job namespaces AND the lifetime flock. Status timestamps never
 // authorize or prevent termination. Bootout uses daemon SIGTERM cleanup.
 for(int i=0;i<40;i++){
  BOOL absent=YES;for(NSString *domain in @[@"user/501/",@"system/"]){int r=st_launch(@[@"print",[domain stringByAppendingString:st_label]]);if(st_spawnfailed){st_lifecycle(@"verify",@"probe-failed",74);return 74;}if(!r)absent=NO;}
  if(absent&&st_lockFree()){
   NSDictionary *h=[NSDictionary dictionaryWithContentsOfFile:hua_health()];
   fprintf(stderr,"Hua stage=cleanup-evidence last-health=%s; historical/legacy ownership is not recoverable from status alone\n",h.description.UTF8String);
   NSString *state=[h[@"buildID"] isEqual:HUA_BUILD_ID]&&[h[@"stage"] isEqual:@"cleanup"]&&[h[@"serviceDate"] isKindOfClass:NSDate.class]&&[h[@"serviceDate"] compare:stopStart]!=NSOrderedAscending&&[h[@"cleanupResult"] isKindOfClass:NSNumber.class]?([h[@"cleanupResult"] intValue]?@"stopped-cleanup-incomplete":@"stopped-clean"): @"stopped-legacy-cleanup-unverified";
   st_lifecycle(@"verify",state,0);return 0;
  }usleep(100000);
 }
 st_lifecycle(@"verify",@"timeout-job-or-lock-remains-parked-config-disabled",74);return 74;
}
static int st_service(NSString *mode){
 if(geteuid()!=0)return 77;
 if([mode isEqual:@"--service-remove"])return st_disableAndDrain();
 if(![mode isEqual:@"--service-install"])return 64;
 for(NSString *domain in @[@"system/",@"user/501/"]){int legacy=st_launch(@[@"print",[domain stringByAppendingString:@"org.swaptune.fresh.daemon"]]);if(st_spawnfailed||legacy==0)return 78;}
 if([[NSFileManager defaultManager] fileExistsAtPath:@(jbroot("/Library/LaunchDaemons/org.swaptune.fresh.daemon.plist"))])return 78;
 for(NSString *dir in @[@(jbroot("/Library/LaunchDaemons")),@(jbroot("/var/log")),@(jbroot("/var/run")),[hua_config() stringByDeletingLastPathComponent]]){int io=st_directory(dir);if(io)return io;}
 int rc=st_prepareConfiguration(hua_config(),@(jbroot("/var/mobile/Library/Preferences/hua.plist")));if(rc)return rc;
 rc=st_disableAndDrain();if(rc)return rc;
 for(NSString *link in @[@(jbroot("/Library/PreferenceBundles/HuaPrefs.bundle/.jbroot")),@(jbroot("/usr/libexec/hua/.jbroot"))]){struct stat sb;if(lstat(link.fileSystemRepresentation,&sb)||!S_ISLNK(sb.st_mode))return st_ioerror("loader-link",link,EINVAL,nil);if(access([link stringByAppendingPathComponent:@"usr/lib/libroothide.dylib"].fileSystemRepresentation,R_OK))return st_ioerror("loader-library",link,errno,nil);}
 NSDictionary *job=@{@"Label":st_label,@"ProgramArguments":@[@"/usr/libexec/hua/huad",@"--serve"],@"RunAtLoad":@YES,@"KeepAlive":@YES,@"ThrottleInterval":@10,@"ExitTimeOut":@20,@"UserName":@"root",@"StandardOutPath":@"/var/log/hua.log",@"StandardErrorPath":@"/var/log/hua.log"};
 rc=st_writeplist(job,st_launchfile(),0,0,0644);if(rc)return rc;
 rc=st_launch(@[@"enable",[@"system/" stringByAppendingString:st_label]]);if(rc)return rc;
 rc=st_launch(@[@"bootstrap",@"system",@"/Library/LaunchDaemons/hua.daemon.plist"]);if(rc){st_lifecycle(@"bootstrap",@"failed-disabled-retry-configure",rc);return rc;}
 NSDictionary *patched=[NSDictionary dictionaryWithContentsOfFile:st_launchfile()];if(![patched[@"__Patched"] boolValue])return st_ioerror("launchctl-patch-marker",st_launchfile(),EINVAL,nil);
 rc=st_launch(@[@"print",[@"system/" stringByAppendingString:st_label]]);st_lifecycle(@"install",rc?@"failed":@"disabled-ready",rc);return rc;
}
