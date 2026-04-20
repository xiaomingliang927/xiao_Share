#define _GNU_SOURCE

#include<stdio.h>
#include<stdlib.h>
#include<string.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <poll.h>
#include<unistd.h>
#include <dlfcn.h>
#include<ucontext.h>
#include<fcntl.h>

ucontext_t maintext;
ucontext_t ut[3];

int count = 0;

typedef ssize_t (*read_t)(int fd, void *buf, size_t count);
read_t read_f = NULL;

typedef ssize_t (*write_t)(int fd, const void *buf, size_t count);
write_t write_f = NULL;

ssize_t read(int fd, void *buf, size_t count) {
    struct pollfd fds[1] = {0};

    fds[0].fd = fd;
    fds[0].events = POLLIN;

    int res = poll(fds,1,0);
    if(res<=0){
        swapcontext()
    }
    
        ssize_t ret = read_f(fd,buf,count);
        printf("read:%s\n",(char*)buf);
        return ret;
    
}

ssize_t write(int fd, const void *buf, size_t count) {
    return write_f(fd, buf, count);
}

void init_hook(void) {
    if (!read_f) {
        read_f = (read_t)dlsym(RTLD_NEXT, "read");
        char *err = dlerror();
        if (err != NULL) {
            fprintf(stderr, "Error loading read: %s\n", err);
            exit(1);
        }
    }
    if (!write_f) {
        write_f = (write_t)dlsym(RTLD_NEXT, "write");
        char *err = dlerror();
        if (err != NULL) {
            fprintf(stderr, "Error loading write: %s\n", err);
            exit(1);
        }
    }
}

int main() {
    
    //init_hook();

    int sockfd = socket(AF_INET,SOCK_STREAM,0);

    struct sockaddr_in serveraddr;
    memset(&serveraddr,0,sizeof(struct sockaddr_in));
    serveraddr.sin_family = AF_INET;
    serveraddr.sin_addr.s_addr = htonl(INADDR_ANY);
    serveraddr.sin_port = htons(2048);

    if(-1==bind(sockfd,(struct sockaddr*)&serveraddr,sizeof(struct sockaddr))){
        perror("bind failed\n");
        return -1;
    }
    listen(sockfd,10);

    struct sockaddr_in  clientaddr;
    memset(&clientaddr,0,sizeof(struct sockaddr_in));
    socklen_t c_len = sizeof(struct sockaddr); 
    int clientfd = accept(sockfd,(struct sockaddr*)&clientaddr,&c_len);
    printf("accept finished");

    while(1){
        char buffer[128] = {0};
        int count = read(clientfd,buffer,128);
        if(count == 0){
            break;
        }
        write(clientfd,buffer,count);
        printf("sockfd:%d,clientfd:%d,count:%d,buff:%s\n",sockfd,clientfd,count,buffer);
    }

    return 0;
}