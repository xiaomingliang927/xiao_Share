#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/errno.h>
#include <sys/types.h>
#include <arpa/inet.h>
#include <netinet/in.h> 
#include <unistd.h>
#include <sys/epoll.h>
#include <pthread.h>

#define BUFFER_SIZE 1024
#define EPOLL_SIZE 1024

//gcc tcp_server_epoll.c -o tcp_server_epoll
//./tcp_server_epoll 8888

int main(int argc,char* argv[]){
    if(argc<2) {
        perror("param question ! \n");
        return -1;
    }
    
    //1. create listen sockfd and sockaddr_in
    int port = atoi(argv[1]);
    int sockfd = socket(AF_INET,SOCK_STREAM,0);

    struct sockaddr_in addr = {0};
    memset(&addr,0,sizeof(struct sockaddr_in));
    addr.sin_family = AF_INET;
    addr.sin_port = htons(port);
    addr.sin_addr.s_addr = INADDR_ANY;

    size_t addr_len = sizeof(struct sockaddr_in);
    if(0!=bind(sockfd,(struct sockaddr*)&addr,(socklen_t)addr_len)){
        perror("bind failed ! \n");
        return -2;
    }

    if(0!=listen(sockfd,5)){
        perror("listen failed ! \n");
        return -3;
    }

    int epollfd = epoll_create(1);
    struct epoll_event events[EPOLL_SIZE] = {0};
    
    struct epoll_event ev = {0};
    ev.data.fd = sockfd;
    ev.events = EPOLLIN;
    epoll_ctl(epollfd,EPOLL_CTL_ADD,sockfd,&ev);

    while(1){
        int num = epoll_wait(epollfd,events,EPOLL_SIZE,5);
        if(num == -1) continue;

        int i;
        for(i=0;i<num;i++){
            if(events[i].data.fd == sockfd){  // Is listen
                struct sockaddr_in sin = {0};
                memset(&sin,0,sizeof(struct sockaddr_in));
                size_t addr_len = sizeof(struct sockaddr_in);
                int clientfd = accept(sockfd,(struct sockaddr*)&sin,(socklen_t*)&addr_len);

                ev.data.fd = clientfd;
                ev.events = EPOLLIN | EPOLLET;
                epoll_ctl(epollfd,EPOLL_CTL_ADD,clientfd,&ev); //clientfd 而不是 sockfd
            }else{
                int clientfd = events[i].data.fd;
                char buffer[BUFFER_SIZE] = {0};

                int rlen = recv(clientfd,buffer,BUFFER_SIZE,0);
                if(rlen<0){
                    close(clientfd);
                    struct epoll_event ev = {0};
                    ev.data.fd = clientfd;
                    ev.events = EPOLLIN;
                    epoll_ctl(epollfd,EPOLL_CTL_DEL,sockfd,&ev);
                }else if(rlen==0){
                    close(clientfd);   //disconnect
                    struct epoll_event ev = {0};
                    ev.data.fd = clientfd;
                    ev.events = EPOLLIN;
                    epoll_ctl(epollfd,EPOLL_CTL_DEL,sockfd,&ev);
                }else{
                    printf("recv : %s , %d byt(s).\n",buffer,rlen);
                }
            }
        }
    }
    return 0;
}