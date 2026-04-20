#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/socket.h> //socket
#include <sys/fcntl.h>  //fcntl
#include <sys/time.h>  //struct timeval
#include <arpa/inet.h>
#include <netinet/in.h> 
#include <netdb.h>  //gethostbyname

#define BUFFER_SIZE 4096
#define HTTP_VERSION "HTTP/1.1"
#define CONNECTION_TYPE "Connection: close\r\n"


char* hostname_to_ip(const char* domain){
    if(domain == NULL) return NULL;

    struct hostent* host_entry = gethostbyname(domain);

    if(host_entry){
       return inet_ntoa(*(struct in_addr*)*host_entry->h_addr_list);
    }
    return NULL;
}

int http_create_socket(char* ip){
    if(ip==NULL) return -1;

    int sockfd = socket(AF_INET,SOCK_STREAM,0);
    if(sockfd<0){
        printf("socket create failed ! \n");
        return -2;
    }

    struct sockaddr_in sin = {0};
    sin.sin_family = AF_INET;
    sin.sin_port = htons(80);
    sin.sin_addr.s_addr = inet_addr(ip);

    size_t addr_len = sizeof(struct sockaddr_in);
    int ret = connect(sockfd,(struct sockaddr*)&sin,(socklen_t)addr_len);
    if(ret!=0){
        printf("connect failed ! \n");
        return -3;
    }

    //设置成非阻塞
    fcntl(sockfd,F_SETFL,O_NONBLOCK);

    return sockfd;

}

char* http_send_request(char* hostname , const char* resource){
    int sockfd = http_create_socket(hostname_to_ip(hostname));

    char buffer[BUFFER_SIZE] = {0};
    //重点:http的请求头错误
    sprintf(buffer, 
                "GET %s %s\r\n"
                "Host: %s\r\n"
                "%s\r\n"
                "\r\n",  
                resource, HTTP_VERSION, 
                hostname, 
                CONNECTION_TYPE);
                
    send(sockfd,buffer,strlen(buffer),0);

    fd_set fdread;
    struct timeval ev;

    char* result = (char*)malloc(sizeof(int));
    memset(result,0,sizeof(int));

    FD_ZERO(&fdread);
    FD_SET(sockfd,&fdread);
    ev.tv_sec = 5;
    ev.tv_usec = 0;

    while(1){

        int slen = select(sockfd+1,&fdread,NULL,NULL,&ev);

        if(!slen||!FD_ISSET(sockfd,&fdread)){ 
            break;
        }else{
            
            memset(buffer,0,BUFFER_SIZE);
            int rlen = recv(sockfd,buffer,BUFFER_SIZE,0);
            if(rlen == 0){  // disconnect
                break;
            }else{
                //动态分配内存，以防一次性recv不完
                result = realloc(result,(strlen(result)+rlen+1)*sizeof(char));
                strncat(result,buffer,rlen);
            }
        }
    }

    return result;

}

int main(int argc,char* argv[]){
    if(argc<3){
        printf("输入参数不足\n");
        return -1;
    }
    
    char* response = http_send_request(argv[1],argv[2]);
    printf("response : %s\n",response);

    free(response);
    return 0;
}