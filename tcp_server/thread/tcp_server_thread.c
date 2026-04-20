#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/errno.h>
#include <sys/types.h>
#include <arpa/inet.h>
#include <netinet/in.h> 
#include <unistd.h>
#include <pthread.h>

#define BUFFER_SIZE 1024

//gcc tcp_server_thread.c -o tcp_server_thread -lpthread
//./tcp_server_thread 8888

//pthread CallBack
void* client_routine(void* arg){
    int clientfd = *(int*)arg;
    while(1){
        char buffer[BUFFER_SIZE] = {0};
        int rlen = recv(clientfd,buffer,BUFFER_SIZE,0);
        if(rlen<0){
            close(clientfd);
            break;
        }else if(rlen==0){   //disconnect
            close(clientfd);
            break;
        }else{
            printf("recv : %s , %d byt(s).\n",buffer,rlen);
        }
    }
}

int main(int argc,char* argv[]){
    if(argc<2) {
        perror("param question ! \n");
        return -1;
    }
    
    //1. create listen sockfd and sockaddr_in
    int port = atoi(argv[1]);
    int sockfd = socket(AF_INET,SOCK_STREAM,0);

    struct sockaddr_in addr = {0};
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

    while(1){
        struct sockaddr_in sin = {0};
        memset(&sin,0,sizeof(struct sockaddr_in));
        size_t addr_len = sizeof(struct sockaddr_in);
        int clientfd = accept(sockfd,(struct sockaddr*)&sin,(socklen_t*)&addr_len);

        //一请求一线程
        pthread_t pid;
        pthread_create(&pid,NULL,client_routine,&clientfd);
    }
}