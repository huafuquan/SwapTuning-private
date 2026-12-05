// Shared by iOS manager and Mac sandbox tests. No launchd/kernel operations.
#include <sys/stat.h>
#include <errno.h>
#include <unistd.h>
static int st_ioerror(const char *stage,NSString *path,int err,NSError *error){
 fprintf(stderr,"Hua install ERROR stage=%s path=%s errno=%d (%s) NSError=%s\n",stage,path.fileSystemRepresentation,err,strerror(err),error?error.description.UTF8String:"none");return 73;
}
static int st_directory(NSString *path){
 // stat follows an existing directory symlink. RootHide /var/run and /var/log
 // may be aliases: never mkdir/chown/chmod an already existing alias.
 struct stat sb;if(stat(path.fileSystemRepresentation,&sb)==0){if(S_ISDIR(sb.st_mode))return 0;return st_ioerror("directory-not-directory",path,ENOTDIR,nil);}
 int e=errno;if(e!=ENOENT)return st_ioerror("directory-stat",path,e,nil);
 NSError *error=nil;BOOL ok=[[NSFileManager defaultManager] createDirectoryAtPath:path withIntermediateDirectories:YES attributes:nil error:&error];
 if(!ok){e=errno;if(stat(path.fileSystemRepresentation,&sb)==0&&S_ISDIR(sb.st_mode))return 0;return st_ioerror("directory-create",path,e,error);}return 0;
}
static int st_writeplist(NSDictionary *value,NSString *path,uid_t uid,gid_t gid,mode_t mode){
 int rc=st_directory(path.stringByDeletingLastPathComponent);if(rc)return rc;
 struct stat sb;if(lstat(path.fileSystemRepresentation,&sb)==0&&!S_ISREG(sb.st_mode))return st_ioerror("plist-refuse-nonregular",path,EINVAL,nil);
 NSError *error=nil;NSData *data=[NSPropertyListSerialization dataWithPropertyList:value format:NSPropertyListXMLFormat_v1_0 options:0 error:&error];
 if(!data)return st_ioerror("plist-serialize",path,EINVAL,error);
 if(![data writeToFile:path options:NSDataWritingAtomic error:&error])return st_ioerror("plist-write",path,errno,error);
 if(chown(path.fileSystemRepresentation,uid,gid))return st_ioerror("plist-chown",path,errno,nil);
 if(chmod(path.fileSystemRepresentation,mode))return st_ioerror("plist-chmod",path,errno,nil);
 NSDictionary *read=[NSDictionary dictionaryWithContentsOfFile:path];if(![read isEqual:value])return st_ioerror("plist-readback",path,EIO,nil);
 fprintf(stderr,"Hua install OK plist=%s uid=%u gid=%u mode=%o\n",path.fileSystemRepresentation,uid,gid,mode);return 0;
}
