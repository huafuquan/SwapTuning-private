// Exact app/appex executable identity. No recursive disk or host-path matching.
static NSMutableDictionary *hua_targetCache;
static void hua_targetsInvalidate(void){hua_targetCache=[NSMutableDictionary dictionary];}
static NSDictionary *hua_targetForPath(NSString *path){
 if(!hua_targetCache)hua_targetsInvalidate();id cached=hua_targetCache[path];if(cached)return cached==NSNull.null?nil:cached;
 NSString *dir=[path stringByDeletingLastPathComponent];BOOL type=[@[@"app",@"appex"] containsObject:dir.pathExtension];NSDictionary *info=type?[NSDictionary dictionaryWithContentsOfFile:[dir stringByAppendingPathComponent:@"Info.plist"]]:nil;
 BOOL exact=[info[@"CFBundleIdentifier"] isKindOfClass:NSString.class]&&[info[@"CFBundleExecutable"] isKindOfClass:NSString.class]&&[[path lastPathComponent] isEqual:info[@"CFBundleExecutable"]];
 NSDictionary *target=exact?@{@"bundleID":info[@"CFBundleIdentifier"],@"executable":path,@"kind":dir.pathExtension,@"extensionPoint":info[@"NSExtension"][@"NSExtensionPointIdentifier"]?:@"",@"owner":dir.stringByDeletingLastPathComponent.stringByDeletingLastPathComponent.lastPathComponent}:nil;
 hua_targetCache[path]=target?:NSNull.null;return target;
}
