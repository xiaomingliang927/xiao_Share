#include<stdio.h>
#include<string.h>
#include<stdlib.h>
#include<time.h>
#include<sys/socket.h>
#include<netinet/in.h>
#include<arpa/inet.h>

#define DNS_SERVER_PORT 53
#define DNS_SERVER_IP   "1.1.1.1"

struct dns_header{
   unsigned short id;
   unsigned short flags;

   unsigned short questions;
   unsigned short answer;

   unsigned short authority;
   unsigned short additional;
};

struct dns_question{
    int length;
    unsigned short qtype;
    unsigned short qclass;
    char* name;
};

int create_dns_header(struct dns_header* header){
    if(header == NULL) return -1;

    srandom(time(NULL));
    header->id = htons(random());

    header->flags = htons(0x0100);
    header->questions = htons(1);

    return 0;
}

int create_dns_questions(struct dns_question* question,const char* hostname){
    if(question == NULL||hostname ==NULL) return -1;

    question->name = (char*)malloc(strlen(hostname)+2);
    question->length = strlen(hostname)+2;
    question->qtype = htons(1);
    question->qclass = htons(1);

    char* hostname_dup = strdup(hostname);
    char* qname = question->name;
    
    char delim[2] = ".";
    char* token = strtok(hostname_dup,delim);

    while(token!=NULL){
        size_t len = strlen(token);
        *qname = len;
        qname++; 
        strncpy(qname,token,len+1);
        qname = qname + len;
        token = strtok(NULL,delim);
    }

    free(hostname_dup);
    return question->length;
}

int dns_build_request(struct dns_header* header,struct dns_question* question,char* request,int rlen){
    if(header == NULL||question == NULL||request == NULL) return -1;
    memset(request,0,rlen);

    int offset = sizeof(struct dns_header);
    memcpy(request,header,offset);

    memcpy(request+offset,question->name,question->length);
    offset+=question->length;

    memcpy(request+offset,&question->qtype,sizeof(question->qtype));
    offset+=sizeof(question->qtype);

    memcpy(request+offset,&question->qclass,sizeof(question->qclass));
    offset+=sizeof(question->qclass);

    return offset;
}

int create_client_commit(char* domain){
    if(domain == NULL) return -1;

    int sockfd = socket(AF_INET,SOCK_DGRAM,0);
    if(sockfd<0) return -2;

    struct sockaddr_in servaddr = {0};
    servaddr.sin_family = AF_INET;
    servaddr.sin_port = htons(DNS_SERVER_PORT);
    servaddr.sin_addr.s_addr = inet_addr(DNS_SERVER_IP);
    
    int ret = connect(sockfd,(struct sockaddr*)&servaddr,sizeof(servaddr));
    printf("connect : %d\n\n",ret);

    struct dns_header header = {0};
    create_dns_header(&header);

    struct dns_question question = {0};
    create_dns_questions(&question,domain);

    char request[1024] = {0};  
    int rlen = dns_build_request(&header,&question,request,sizeof(request));

    size_t addr_len = sizeof(struct sockaddr);  //接收返回服务器的地址数据  
    sendto(sockfd,request,rlen,0,(struct sockaddr*)&servaddr,(socklen_t)addr_len);
    printf("sendto : finish\n\n");

    char response[1024] = {0};
    struct sockaddr_in addr = {0};

    int n = recvfrom(sockfd,response,sizeof(response),0,(struct sockaddr*)&addr,(socklen_t*)&addr_len);
    printf("recvfrom : finish\n\n");
    printf("n : %d \n\n",n);
    for(int i = 0; i < n; i++) {
        printf("%02x ", (unsigned char)response[i]);
    }
    printf("\n");

    free(question.name);
    return 0;
}

int main(int argc,char* argv[]){
    if(argc<2){
        return -1;
    }

    create_client_commit(argv[1]);
    return 0;

}