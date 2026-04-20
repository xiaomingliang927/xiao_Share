#include<sys/socket.h>
#include<netinet/in.h>
#include<sys/epoll.h>

#include<stdio.h>
#include<stdlib.h>
#include<errno.h>
#include<unistd.h>
#include<string.h>

#include<liburing.h>
#include<linux/io_uring.h>
#include<sys/syscall.h>
#include<unistd.h>
#include<stdint.h>

#define ENTRIES_LENGTH 1024

int server_init(unsigned short port){
    int sockfd = socket(AF_INET,SOCK_STREAM,0);
    if(sockfd<0){
        perror("socket create failed !\n");
        return -1;
    }

    struct sockaddr_in seraddr = {0};
    memset(&seraddr,0,sizeof(struct sockaddr_in));
    seraddr.sin_family = AF_INET;
    seraddr.sin_port = htons(port);
    seraddr.sin_addr.s_addr = htonl(INADDR_ANY);

    socklen_t serlen = sizeof(struct sockaddr);
    if(0 != bind(sockfd,(struct sockaddr*)&seraddr,serlen)){
        perror("bind failed !\n");
        return -2;
    }

    printf("bind finshed !\n");

    if(0 != listen(sockfd,10)){
        perror("listen failed !\n");
        return -3;
    }

    printf("listen finshed !\n");
    return sockfd;
}

int main(){

    unsigned short port = 2000;
    int sockfd = server_init(port);

    struct io_uring_params params;
    memset(&params,0,sizeof(struct io_uring_params));
    struct io_uring ring;
    io_uring_queue_init_params(ENTRIES_LENGTH,&ring,&params);
    struct io_uring_sqe* sqe =  io_uring_get_sqe(&ring);
#if 0
    struct sockaddr_in clientaddr = {0};
    socklen_t clientlen = sizeof(struct sockaddr_in);
    accept(sockfd,(struct sockaddr*)&clientaddr,&clientlen);
#else
    struct sockaddr_in clientaddr = {0};
    socklen_t clientlen = sizeof(struct sockaddr_in);
    io_uring_prep_accept(sqe,sockfd,(struct sockaddr*)&clientaddr,&clientlen,0);
    printf("accept finshed !\n");
#endif
    while(1){
        io_uring_submit(&ring);
        printf("submit finshed !\n");
        struct io_uring_cqe* cqe;
        io_uring_wait_cqe(&ring,&cqe);
        printf("wait_cqe finshed !\n");
        struct io_uring_cqe* cqes[128];
        int nready = io_uring_peek_batch_cqe(&ring,cqes,128);  //epoll_wait

        int i = 0;
        for(i=0;i<nready;i++){
            printf("io_uring_peek_batch_cqe\n");
        }
    }
}