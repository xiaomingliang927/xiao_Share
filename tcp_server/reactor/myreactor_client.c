#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <netinet/in.h>
#define BUFFSIZ 1024

char buffer[BUFFSIZ];
int main(int argc, char const *argv[])
{

    int client_sock, ret;
    struct sockaddr_in server_address;
    client_sock = socket(AF_INET, SOCK_STREAM, 0);
    if (client_sock == -1)
    {
        perror("create client sock failed");
        exit(EXIT_FAILURE);
    }

    ret = inet_pton(AF_INET, "192.168.126.128", &server_address.sin_addr.s_addr);
    if (ret == -1)
    {
        perror("inet_pton error");
        exit(EXIT_FAILURE);
    }
    server_address.sin_family = AF_INET;
    server_address.sin_port = htons(6000);

    ret = connect(client_sock, (struct sockaddr *)&server_address, sizeof(server_address));
    if (ret == -1)
    {
        perror("connect error");
        exit(EXIT_FAILURE);
    }
    while (1)
    {
        //printf("client: ");
        //memset(buffer, 0, BUFFSIZ);
        
        send(client_sock, "hello", strlen("hello"), 0);
        sleep(1);
    }

    return 0;
}

