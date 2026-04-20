#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <sys/errno.h>

int main(){
    
    int sockfd = socket(AF_INET,SOCK_STREAM,0);

    struct sockaddr_in servaddr = {0};
    servaddr.sin_family = AF_INET;
    servaddr.sin_port = htons(2000);
    servaddr.sin_addr.s_addr = INADDR_ANY;

    size_t servaddr_len = sizeof(struct sockaddr_in);
    if(-1 == bind(sockfd,(struct sockaddr*)&servaddr,(socklen_t)servaddr_len)){
        printf("bind failed : %s\n",strerror(errno));
        return -1;
    }
        
    printf("bind finshed ! \n");

    if(-1 == listen(sockfd,10)){
        printf("listen failed : %s\n",strerror(errno));
        return -2;
    }

    printf("listen finshed ! \n");

    struct sockaddr_in sin = {0};
    size_t sin_len = sizeof(struct sockaddr_in);

    printf("accept : ! \n");
    int clientfd = accept(sockfd,(struct sockaddr*)&sin,(socklen_t*)&sin_len);
    printf("accept finshed ! \n");

    char buffer[1024] = {0};
    if(-1 == recv(clientfd,buffer,sizeof(buffer),0)){
        printf("recv failed : %s\n",strerror(errno));
        return -3;
    }
    printf("recv : %s\n",buffer); 

    send(clientfd,buffer,sizeof(buffer),0);
    getchar();
    return 0;
}