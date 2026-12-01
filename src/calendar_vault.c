/* SPDX-License-Identifier: GPL-3.0-only */
#define _GNU_SOURCE
#include "calendar_vault.h"
#include <sys/socket.h>
#include <sys/un.h>
#include <sys/time.h>
#include <unistd.h>
#include <string.h>
#include <errno.h>

static int send_all(int fd,const char *p,size_t n)
{
    while(n) {
        ssize_t k=send(fd,p,n,MSG_NOSIGNAL);
        if(k<0 && errno==EINTR) continue;
        if(k<=0) return 0;
        p+=k; n-=(size_t)k;
    }
    return 1;
}
static int request(const char *op,const char *body,char *out,unsigned cap)
{
    int fd=socket(AF_UNIX,SOCK_STREAM|SOCK_CLOEXEC,0);
    if(fd<0) return -1;
    struct sockaddr_un addr={.sun_family=AF_UNIX,.sun_path="/tmp/q2-vault.sock"};
    struct timeval timeout={.tv_sec=5};
    struct ucred peer;
    socklen_t len=sizeof peer;
    int result=-1;
    if(setsockopt(fd,SOL_SOCKET,SO_RCVTIMEO,&timeout,sizeof timeout) ||
       setsockopt(fd,SOL_SOCKET,SO_SNDTIMEO,&timeout,sizeof timeout) ||
       connect(fd,(struct sockaddr *)&addr,sizeof addr) ||
       getsockopt(fd,SOL_SOCKET,SO_PEERCRED,&peer,&len) ||
       len!=sizeof peer || peer.uid!=0) goto done;
    if(!send_all(fd,"Q2VAULT/1\n",10) || !send_all(fd,op,strlen(op)) ||
       !send_all(fd,"\n",1) || (body && !send_all(fd,body,strlen(body))) ||
       shutdown(fd,SHUT_WR)) goto done;
    char reply[512];
    size_t used=0;
    for(;;) {
        if(used==sizeof reply-1) goto done;
        ssize_t n=recv(fd,reply+used,sizeof reply-1-used,0);
        if(n<0 && errno==EINTR) continue;
        if(n<0) goto done;
        if(!n) break;
        used+=(size_t)n;
    }
    reply[used]=0;
    if(!strcmp(reply,"Q2VAULT/1\nnone\n")) result=0;
    else if(!strncmp(reply,"Q2VAULT/1\nok\n",13)) {
        size_t n=used-13;
        if(out) {
            if(!n || n>=cap || memchr(reply+13,0,n)) goto done;
            memcpy(out,reply+13,n); out[n]=0;
        } else if(n) goto done;
        result=1;
    }
done:
    close(fd);
    return result;
}
int calendar_vault_get(char *token,unsigned capacity)
{
    if(!token || !capacity) return -1;
    token[0]=0;
    return request("get",NULL,token,capacity);
}
int calendar_vault_put(const char *token)
{
    if(!token || !*token || strlen(token)>127) return -1;
    return request("put",token,NULL,0);
}
int calendar_vault_delete(void)
{
    return request("delete",NULL,NULL,0);
}
