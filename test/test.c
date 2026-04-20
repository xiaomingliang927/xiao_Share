#include <stdio.h>
#include <unistd.h>
#include <sys/socket.h>

/*
1. 文件描述符只是一个"句柄"，不包含类型信息

2. 内核通过文件表维护实际类型：内核中的数据结构记录了每个描述符对应的实际对象类型

3. 类型检查在系统调用时进行：当调用read()、write()、recv()等函数时，内核会根据文件描述符找到对应的内部结构，检查操作是否合法

4. 错误的操作会被内核拒绝：比如对UDP socket调用listen()会失败
*/
int main() {
#if 0
    int sock1 = socket(AF_INET, SOCK_DGRAM, 0);
    printf("第一个sockfd: %d\n", sock1);  // 通常输出3（0,1,2被标准输入输出错误占用）
    
    int sock2 = socket(AF_INET, SOCK_DGRAM, 0);
    printf("第二个sockfd: %d\n", sock2);  // 输出4
    
    int sock3 = socket(AF_INET, SOCK_DGRAM, 0);
    printf("第三个sockfd: %d\n", sock3);  // 输出5
    
    // 关闭后，文件描述符可能被重用
    close(sock2);
    int sock4 = socket(AF_INET, SOCK_DGRAM, 0);
    printf("新创建的sockfd: %d\n", sock4);  // 可能输出4（重用）

    int sock5 = socket(AF_INET, SOCK_STREAM, 0);
    printf("第五个sockfd: %d\n", sock5); 
#else
    char buffer[2048] = {0};
    printf("buffer size : %d\n",(int)sizeof(buffer));
    printf("buffer size : %d\n",2048);
#endif
    return 0;
}

