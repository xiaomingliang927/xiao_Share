#include<stdio.h>
#include<sys/socket.h>
#include<netinet/in.h>
#include<unistd.h>
#include<string.h>
#include<sys/epoll.h>
#include<stdlib.h>
#include<errno.h>

#define BUFFER_SIZE 1024
#define CONN_ITEM_SIZE 1024
#define EVENTS_SIZE 1024

int set_event(int fd,int event,int flag);
int accept_cb(int fd);
int recv_cb(int fd);
int send_cb(int fd);
int server_init(unsigned short port);

int epfd = 0;
typedef int(*RCALLBACK)(int fd);

struct conn_item{
    int fd;
    char rbuffer[BUFFER_SIZE];
    int rlen;
    char wbuffer[BUFFER_SIZE];
    int wlen;

    union{
        RCALLBACK accept_callback;
        RCALLBACK recv_callback;
    }recv_t;
    RCALLBACK send_callback;
};

struct conn_item conn_items[CONN_ITEM_SIZE] = {0};

int set_event(int fd,int event,int flag){
    struct epoll_event ev;
    ev.data.fd = fd;
    ev.events = event;
    if(flag == 0){
        epoll_ctl(epfd,EPOLL_CTL_ADD,fd,&ev);
    }else if(flag == 1){
        epoll_ctl(epfd,EPOLL_CTL_MOD,fd,&ev);
    }else if(flag == 2){
        epoll_ctl(epfd,EPOLL_CTL_DEL,fd,NULL);
    }
    return 0;
}

int accept_cb(int fd){
    struct sockaddr_in client_addr = {0};
    socklen_t client_addr_len = sizeof(client_addr);
    int client_fd = accept(fd,(struct sockaddr*)&client_addr,&client_addr_len);
    if(client_fd < 0){
        perror("accept error");
        return -1;
    }
    printf("accept a new client: %d\n",client_fd);

    conn_items[client_fd].fd = client_fd;
    conn_items[client_fd].recv_t.recv_callback = recv_cb;
    conn_items[client_fd].send_callback = send_cb;
    set_event(client_fd,EPOLLIN,0);

    memset(conn_items[client_fd].rbuffer,0,BUFFER_SIZE);
    conn_items[client_fd].rlen = 0;

    memset(conn_items[client_fd].wbuffer,0,BUFFER_SIZE);
    conn_items[client_fd].wlen = 0;
    return client_fd;
}

int recv_cb(int fd){
    char* buffer = conn_items[fd].rbuffer;
    int idx = conn_items[fd].rlen;

    memset(conn_items[fd].wbuffer,0,BUFFER_SIZE);   //每次清空缓冲区的内容，避免收到重复数据
    memset(conn_items[fd].rbuffer,0,BUFFER_SIZE);
    int count = recv(fd,buffer+idx,BUFFER_SIZE-idx,0);
    if(count <= 0){
        printf("disconnect ! \n");
        set_event(fd,0,2);
        close(fd);
        conn_items[fd].fd = -1;
        return -1;
    }

    conn_items[fd].rlen += count;
    memcpy(conn_items[fd].wbuffer,conn_items[fd].rbuffer,conn_items[fd].rlen);  //仅仅复制旧的从客户端读到的数据
    conn_items[fd].wlen = conn_items[fd].rlen;

    set_event(fd,EPOLLOUT,1);
    return count;
}

int send_cb(int fd){
    if(fd < 0 || fd >= CONN_ITEM_SIZE || conn_items[fd].wlen <= 0){
        perror("send failed !\n");
        return -1;
    }
    char* buffer = conn_items[fd].wbuffer;
    int idx = conn_items[fd].wlen;

    int count = 0;
    count = send(fd,buffer,idx,0);
        if(count > 0){
        conn_items[fd].wlen = 0;  // 发送完清空
        conn_items[fd].rlen = 0;  // 接收区也清空
    }
    set_event(fd,EPOLLIN,1);

    return count;
}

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

    conn_items[sockfd].recv_t.accept_callback = accept_cb;
    conn_items[sockfd].fd = sockfd;

    epfd = epoll_create(1);
    struct epoll_event events[EVENTS_SIZE] = {0};
    set_event(sockfd,EPOLLIN,0);

    while(1){   //mainloop
        int nready = epoll_wait(epfd,events,EVENTS_SIZE,-1);
        if(nready<0){
            perror("epoll_wait failed !\n");
            continue;
        }
        for(int i = 0;i < nready;i++){
            int connfd = events[i].data.fd;
            if(EPOLLIN & events[i].events){
                if(connfd == sockfd){
                    int count = conn_items[connfd].recv_t.accept_callback(connfd);
                    printf("accept finished , client fd : %d\n",count);
                }else{
                    int count = conn_items[connfd].recv_t.recv_callback(connfd); 
                    printf("recv: count: %d<--buffer: %s\n", count, conn_items[connfd].rbuffer);
                }
            }else if(EPOLLOUT & events[i].events){
                int count = conn_items[connfd].send_callback(connfd);
                printf("send --> buffer: %s\n",conn_items[connfd].wbuffer);
            }
        }
    }
}