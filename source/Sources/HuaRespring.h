// Single fixed action; no command/path/argv supplied by clients. Not notify-triggered.
#include <sys/socket.h>
#include <sys/un.h>
#include <sys/stat.h>
#include <fcntl.h>
static int hua_actionSocket=-1;
static time_t hua_lastAction=0;
static void hua_actionStart(void){
 NSString *path=@(jbroot("/var/run/hua.action.sock"));
 struct stat old;if(!lstat(path.fileSystemRepresentation,&old)){if(!S_ISSOCK(old.st_mode)||old.st_uid!=0)return;unlink(path.fileSystemRepresentation);}
 int fd=socket(AF_UNIX,SOCK_STREAM,0);if(fd<0)return;struct sockaddr_un a={0};a.sun_family=AF_UNIX;strlcpy(a.sun_path,path.fileSystemRepresentation,sizeof(a.sun_path));
 mode_t mask=umask(0077);int rc=bind(fd,(struct sockaddr*)&a,sizeof(a));umask(mask);if(rc||chown(path.fileSystemRepresentation,0,501)||chmod(path.fileSystemRepresentation,0660)||listen(fd,4)){close(fd);unlink(path.fileSystemRepresentation);return;}fcntl(fd,F_SETFL,O_NONBLOCK);hua_actionSocket=fd;
}
static void hua_actionPoll(void){
 if(hua_actionSocket<0)return;int client=accept(hua_actionSocket,NULL,NULL);if(client<0)return;
 struct timeval timeout={1,0};setsockopt(client,SOL_SOCKET,SO_RCVTIMEO,&timeout,sizeof(timeout));setsockopt(client,SOL_SOCKET,SO_SNDTIMEO,&timeout,sizeof(timeout));
 uid_t uid=~0U;gid_t gid=~0U;pid_t pid=0;socklen_t n=sizeof(pid);int result=EPERM;
 if(!getpeereid(client,&uid,&gid)&&uid==501&&!getsockopt(client,SOL_LOCAL,LOCAL_PEERPID,&pid,&n)){
  char path[PROC_PIDPATHINFO_MAXSIZE]={0};NSString *before=hua_identityForPID(pid);
  if(before&&proc_pidpath(pid,path,sizeof(path))>0&&!strcmp(path,"/Applications/Preferences.app/Preferences")){
   char request[32]={0};ssize_t count=recv(client,request,sizeof(request),0);
   if(count==16&&!memcmp(request,"HUA_RESPRING_V1\n",16)&&[before isEqual:hua_identityForPID(pid)]){
    time_t now=time(NULL);if(now-hua_lastAction<30)result=EALREADY;else{
     NSString *tool=@(jbroot("/usr/bin/sbreload"));struct stat st={0};
     if(lstat(tool.fileSystemRepresentation,&st)||!S_ISREG(st.st_mode)||st.st_uid!=0||(st.st_mode&0022)||access(tool.fileSystemRepresentation,X_OK))result=ENOENT;
     else{pid_t child=0;char *argv[]={(char*)tool.fileSystemRepresentation,NULL};char *env[]={"PATH=/usr/bin:/bin",NULL};result=posix_spawn(&child,tool.fileSystemRepresentation,NULL,NULL,argv,env);if(!result){hua_lastAction=now;int status=0;pid_t waited;do{waited=waitpid(child,&status,0);}while(waited<0&&errno==EINTR);result=waited<0?errno:WIFEXITED(status)?WEXITSTATUS(status):EIO;}}
    }
   }else result=EINVAL;
  }
 }
 char answer[48];int length=snprintf(answer,sizeof(answer),"HUA_RESULT %d\n",result);send(client,answer,length,0);close(client);
}
