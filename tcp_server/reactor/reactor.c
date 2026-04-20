#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/epoll.h>
#include <sys/socket.h>
#include <errno.h>
#include <sys/types.h>
#include <arpa/inet.h>
#include <netinet/in.h> 
#include <unistd.h>
#include <fcntl.h>

#define BUFFER_SIZE     1024
#define CONN_SIZE       1024
#define MAX_EVENTS      1024

typedef int (*RCALLBACK)(int fd);
int set_event(int fd, int event, int flag);
int event_register(int fd, int event);
int recv_cb(int fd);
int send_cb(int fd);
int accept_cb(int fd);
int server_init(unsigned short port);

int epfd = 0;

struct conn {
    int fd;
    char rbuffer[BUFFER_SIZE];
    int rlength;
    char wbuffer[BUFFER_SIZE];
    int wlength;
    RCALLBACK send_callback;
    union {
        RCALLBACK recv_callback;
        RCALLBACK accept_callback;
    } r_action;
};

struct conn conn_list[CONN_SIZE] = {0};

// 设置epoll事件（添加/修改）
int set_event(int fd, int event, int flag) {
    struct epoll_event ev = {0};
    ev.data.fd = fd;
    // 增加EPOLLET边缘触发（可选，提升性能），并保留EPOLLIN/EPOLLOUT
    ev.events = event | EPOLLET;
    
    int op = flag ? EPOLL_CTL_ADD : EPOLL_CTL_MOD;
    if (epoll_ctl(epfd, op, fd, &ev) == -1) {
        perror("epoll_ctl failed");
        return -1;
    }
    return 0;
}

// 注册连接事件
int event_register(int fd, int event) {
    if (fd >= CONN_SIZE) {
        fprintf(stderr, "fd %d exceed CONN_SIZE %d\n", fd, CONN_SIZE);
        return -1;
    }
    
    conn_list[fd].fd = fd;
    conn_list[fd].r_action.recv_callback = recv_cb;
    conn_list[fd].send_callback = send_cb;
    memset(conn_list[fd].rbuffer, 0, BUFFER_SIZE);
    conn_list[fd].rlength = 0;
    memset(conn_list[fd].wbuffer, 0, BUFFER_SIZE);
    conn_list[fd].wlength = 0;
    
    return set_event(fd, event, 1);
}

// 接收数据回调
int recv_cb(int fd) {
    if (fd >= CONN_SIZE) return -1;
    
    int rlen = recv(fd, conn_list[fd].rbuffer, BUFFER_SIZE - 1, 0);
    // 处理recv错误
    if (rlen < 0) {
        if (errno == EAGAIN || errno == EWOULDBLOCK) {
            return 0; // 非阻塞无数据，正常返回
        }
        perror("recv failed");
        close(fd);
        epoll_ctl(epfd, EPOLL_CTL_DEL, fd, NULL);
        return -1;
    }
    // 客户端断开连接
    else if (rlen == 0) {
        printf("client disconnect: %d\n", fd);
        close(fd);
        epoll_ctl(epfd, EPOLL_CTL_DEL, fd, NULL);
        return 0;
    }
    
    // 确保字符串以\0结尾
    conn_list[fd].rbuffer[rlen] = '\0';
    conn_list[fd].rlength = rlen;
    printf("RECV from %d: %s\n", fd, conn_list[fd].rbuffer);
    
    // 把接收到的数据复制到发送缓冲区
    memcpy(conn_list[fd].wbuffer, conn_list[fd].rbuffer, rlen);
    conn_list[fd].wlength = rlen;
    
    // 修改事件为EPOLLOUT，准备发送数据
    return set_event(fd, EPOLLOUT, 0);
}

// 发送数据回调
int send_cb(int fd) {
    if (fd >= CONN_SIZE || conn_list[fd].wlength <= 0) return -1;
    
    // 只发送实际接收到的数据长度，而非整个BUFFER_SIZE
    int count = send(fd, conn_list[fd].wbuffer, conn_list[fd].wlength, 0);
    if (count < 0) {
        perror("send failed");
        close(fd);
        epoll_ctl(epfd, EPOLL_CTL_DEL, fd, NULL);
        return -1;
    }
    
    printf("SEND to %d: %s (len: %d)\n", fd, conn_list[fd].wbuffer, count);
    conn_list[fd].wlength = 0; // 清空发送缓冲区
    
    // 修改事件为EPOLLIN，等待下一次接收
    return set_event(fd, EPOLLIN, 0);
}

// 接受连接回调
int accept_cb(int fd) {
    struct sockaddr_in sin = {0};
    socklen_t addr_len = sizeof(struct sockaddr_in);
    int clientfd = accept(fd, (struct sockaddr*)&sin, &addr_len);
    
    if (clientfd < 0) {
        perror("accept failed");
        return -1;
    }
    
    // 设置客户端fd为非阻塞（epoll最佳实践）
    int flags = fcntl(clientfd, F_GETFL, 0);
    fcntl(clientfd, F_SETFL, flags | O_NONBLOCK);
    
    printf("accept finished: %d, client IP: %s:%d\n", 
           clientfd, inet_ntoa(sin.sin_addr), ntohs(sin.sin_port));
    
    return event_register(clientfd, EPOLLIN);
}

// 初始化服务器套接字
int server_init(unsigned short port) {
    int sockfd = socket(AF_INET, SOCK_STREAM | SOCK_NONBLOCK, 0);
    if (sockfd < 0) {
        perror("socket failed");
        return -1;
    }
    
    // 设置端口复用
    int opt = 1;
    setsockopt(sockfd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
    
    struct sockaddr_in servaddr = {0};
    servaddr.sin_family = AF_INET;
    servaddr.sin_port = htons(port);
    servaddr.sin_addr.s_addr = htonl(INADDR_ANY);

    if (bind(sockfd, (struct sockaddr*)&servaddr, sizeof(servaddr)) == -1) {
        perror("bind failed");
        close(sockfd);
        return -1;
    }
    printf("bind finished!\n");

    if (listen(sockfd, 10) == -1) {
        perror("listen failed");
        close(sockfd);
        return -1;
    }
    printf("listen finished: %d!\n", sockfd);

    return sockfd;
}

int main() {
    unsigned short port = 2000;
    int sockfd = server_init(port);
    if (sockfd < 0) {
        exit(EXIT_FAILURE);
    }

    // 创建epoll实例
    epfd = epoll_create1(0); // 推荐使用epoll_create1而非epoll_create
    if (epfd < 0) {
        perror("epoll_create1 failed");
        close(sockfd);
        exit(EXIT_FAILURE);
    }

    // 注册监听套接字事件
    if (sockfd < CONN_SIZE) {
        conn_list[sockfd].fd = sockfd;
        conn_list[sockfd].r_action.accept_callback = accept_cb;
        set_event(sockfd, EPOLLIN, 1);
    } else {
        fprintf(stderr, "listen fd %d exceed CONN_SIZE\n", sockfd);
        exit(EXIT_FAILURE);
    }

    // 主事件循环
    struct epoll_event events[MAX_EVENTS] = {0};
    while (1) {
        int nread = epoll_wait(epfd, events, MAX_EVENTS, -1);
        if (nread < 0) {
            perror("epoll_wait failed");
            continue;
        }

        for (int i = 0; i < nread; i++) {
            int connfd = events[i].data.fd;
            
            // 处理EPOLLIN事件
            if (events[i].events & EPOLLIN) {
                // 区分监听fd和客户端fd
                if (connfd == sockfd) {
                    conn_list[connfd].r_action.accept_callback(connfd);
                } else {
                    conn_list[connfd].r_action.recv_callback(connfd);
                }
            }
            
            // 处理EPOLLOUT事件
            if (events[i].events & EPOLLOUT) {
                conn_list[connfd].send_callback(connfd);
            }
            
            // 处理错误事件
            if (events[i].events & (EPOLLERR | EPOLLHUP)) {
                printf("connection error: %d\n", connfd);
                close(connfd);
                epoll_ctl(epfd, EPOLL_CTL_DEL, connfd, NULL);
            }
        }
    }

    close(epfd);
    close(sockfd);
    return 0;
}