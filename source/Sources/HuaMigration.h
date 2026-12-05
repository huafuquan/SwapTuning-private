// Same jbroot mapping only; no kernel, launchd or status migration.
static int st_prepareConfiguration(NSString *destination,NSString *legacy){
 struct stat sb;BOOL hasNew=lstat(destination.fileSystemRepresentation,&sb)==0;
 if(!hasNew&&errno!=ENOENT)return st_ioerror("config-stat",destination,errno,nil);
 if(hasNew&&!S_ISREG(sb.st_mode))return st_ioerror("config-nonregular",destination,EINVAL,nil);
 BOOL hasOld=lstat(legacy.fileSystemRepresentation,&sb)==0;
 if(!hasOld&&errno!=ENOENT)return st_ioerror("legacy-stat",legacy,errno,nil);
 if(hasOld&&!S_ISREG(sb.st_mode))return st_ioerror("legacy-nonregular",legacy,EINVAL,nil);
 NSString *source=hasNew?destination:hasOld?legacy:nil;
 NSDictionary *raw=source?[NSDictionary dictionaryWithContentsOfFile:source]:nil;
 if(source&&!raw)return st_ioerror("config-unreadable-preserve",source,EINVAL,nil);
 NSMutableDictionary *next=[raw mutableCopy]?:[NSMutableDictionary dictionary];
 if(!next[@"files"])next[@"files"]=@5;if(!next[@"swapAll"])next[@"swapAll"]=@YES;if(!next[@"apps"])next[@"apps"]=@[];
 BOOL valid=[next[@"files"] isKindOfClass:NSNumber.class]&&[@[@5,@8,@16,@24,@32] containsObject:next[@"files"]]&&[next[@"swapAll"] isKindOfClass:NSNumber.class]&&[next[@"apps"] isKindOfClass:NSArray.class];
 if([next[@"apps"] isKindOfClass:NSArray.class])for(id app in next[@"apps"])if(![app isKindOfClass:NSString.class])valid=NO;
 if(!valid)return st_ioerror("config-invalid-preserve",source,EINVAL,nil);
 next[@"enabled"]=@NO;
 int rc=st_writeplist(next,destination,501,501,0600);if(rc)return rc;
 // Acknowledged atomic write + ownership/mode + readback precedes deletion.
 if(hasOld&&unlink(legacy.fileSystemRepresentation))return st_ioerror("legacy-unlink",legacy,errno,nil);
 fprintf(stderr,"Hua migration OK source=%s destination=%s disabled=1 legacyRemoved=%d\n",source?source.fileSystemRepresentation:"defaults",destination.fileSystemRepresentation,hasOld);
 return 0;
}
