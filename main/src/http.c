#include "http.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netdb.h>
#include <netinet/in.h>
#include <arpa/inet.h>

//设计http请求头部字段数据结点
typedef struct HNode{
    char name[256]; //头部字段的属性名称
    char value[256];//头部字段的属性值

    struct HNode *next;
}HNode_t;


struct HttpInfo{
    char url[1024]; //请求的url
    HNode_t *head;  //请求头部字段链表头节点
    int fd;//socket套接字文件描述符
    char *jsonData; //应答的数据
}data;


/*
 * 函数作用：从url中 切割出 域名
 * 返回值：返回域名
 * 案例：比如从http(s)://qryweather.market.alicloudapi.com/lundroid/queryweather 中 获取 qryweather.market.alicloudapi.com
*/
static char* http_getHostName()
{
    //从 // 开始
    static char tempName[1024];

    memset(tempName,0,sizeof(tempName));
    memcpy(tempName,data.url,strlen(data.url));
    char *name = strstr(tempName,"//");
    return strtok(name+2,"/");
}
/*
 * 函数作用：根据传递进来的url找到服务器IP地址，并且创建套接字进行连接
 * 函数参数：传入参数，url
 * 返回值：成功连接服务器返回true  否则返回false
*/
bool http_init(const char*url)
{
    memset(data.url,0,sizeof(data.url));

    // 获取传递进来的url
    memcpy(data.url,url,strlen(url));

    // 进行解析,获取域名
    char* dnsName = http_getHostName();
    if(strlen(dnsName) == 0)
    {
        printf("传递的url格式不正确\n");
        return false;
    }
    // 利用DNS服务查询指定域名的IP
    struct hostent *he = gethostbyname(dnsName);
    if(he == NULL)
    {
        perror("DNS查询失败");
        return false;
    }
    printf("IP: %s\n", inet_ntoa(*(struct in_addr*)((he->h_addr_list)[0])));

    struct sockaddr_in addr;
    socklen_t len = sizeof(addr);
    bzero(&addr, len);

    addr.sin_family = AF_INET;
    addr.sin_addr   = *(struct in_addr*)((he->h_addr_list)[0]);
    addr.sin_port   = htons(80);

    // 创建TCP套接字(因为HTTP是基于TCP的)，并发起连接
    data.fd = socket(AF_INET, SOCK_STREAM, 0);
    if(connect(data.fd, (struct sockaddr *)&addr, len) == 0)
    {
        printf("连接服务器成功！\n");
    }else{
        perror("连接服务器失败\n");
        return false;
    }

    // 初始化存储头部字段的链表
    data.head = (HNode_t*)calloc(1,sizeof(HNode_t));
    data.head->next = NULL;

    return true;
}

void http_setRawHeader(char*name,char*value)
{
    //新建结点并且初始化
    HNode_t *newNode = (HNode_t*)calloc(1,sizeof(HNode_t));

    memcpy(newNode->name,name,strlen(name));
    memcpy(newNode->value,value,strlen(value));

    newNode->next = NULL;

    //头插链表
    newNode->next = data.head->next;
    data.head->next = newNode;
}

void http_get()
{
    char request[4096] = {0};

    // 获取URL中的路径部分
    char *path = strstr(data.url, "//");
    if (path) {
        path = strchr(path + 2, '/');
        if (!path) {
            path = "/";
        }
    } else {
        path = data.url;
    }

    // 拼接http请求行
    sprintf(request, "GET %s HTTP/1.1\r\n", path);
    sprintf(request + strlen(request), "Host: %s\r\n", http_getHostName());
    
    // 遍历链表拼接头部字段
    HNode_t *p = data.head->next;
    while(p) {
        sprintf(request + strlen(request), "%s: %s\r\n", p->name, p->value);
        p = p->next;
    }
    sprintf(request + strlen(request), "\r\n");
    printf("%s\n", request);

    // 发送请求
    send(data.fd, request, strlen(request), 0);

    return;
}

void http_post(char*jsonData)
{
    //组合 请求报文
    char *request = calloc(1,1024*2+strlen(jsonData));
    int total = 0;

    //请求行
    char *method = "GET";
    char *version = "HTTP/1.1";
    sprintf(request,"%s %s %s\r\n",method,data.url,version);
    total = strlen(request);

    //请求头部字段
    HNode_t *p = data.head->next;
    while(p)
    {
        sprintf(request+total,"%s: %s\r\n",p->name,p->value);
        total =strlen(request);
        p = p->next;
    }
    //请求包体
    sprintf(request+total,"\r\n%s\r\n",jsonData);

    //发送数据
    int ret = write(data.fd,request,strlen(request));
    if(ret<=0)
    {
        perror("write error");
    }

    printf("%s\n",request);

    free(request);
}
// 分析响应报文头部
void http_parseHeader(char *res, int *ok, int *len)
{
    char *p = NULL;

    // 判断是否请求成功
    if((p = strstr(res,"HTTP/1.1")) != NULL)
    {
        *ok = atoi(p+9);
    }
    else if((p = strstr(res,"HTTP/1.0")) != NULL)
    {
        *ok = atoi(p+9);
    }

    // 判断数据长度
    *len = -1;
    if((p = strstr(res, "Content-Length: ")) != NULL)
    {
        *len = atoi(p+16);
    }

    // 判断是否为chunked分块传输
    if((p = strstr(res, "Transfer-Encoding: chunked")) != NULL)
    {
        *len = 0;
    }

    return;
}

bool http_reply(char**p)
{
    // 接收HTTP响应头部
    char res[4096] = {0};
    int header_len = 0;
    
    // 读取HTTP响应头
    while(header_len < sizeof(res) - 1) {
        int n = read(data.fd, res + header_len, 1);
        if(n <= 0) {
            perror("读取HTTP头部失败");
            return false;
        }
        
        header_len += n;
        res[header_len] = '\0';
        
        // 检查是否读取完HTTP头
        if(strstr(res, "\r\n\r\n"))
            break;
    }
    
    printf("HTTP响应头:\n%s\n", res);
    
    // 检查是否为chunked传输
    bool is_chunked = strstr(res, "Transfer-Encoding: chunked") != NULL;
    
    if(is_chunked) {
        // 处理chunked传输
        data.jsonData = calloc(1, 1024*1024); // 分配足够大的缓冲区
        if (!data.jsonData) {
            perror("内存分配失败");
            return false;
        }
        
        int total = 0;
        while(1) {
            // 读取chunk大小行
            char chunk_header[32] = {0};
            int header_pos = 0;
            while(header_pos < sizeof(chunk_header) - 1) {
                int n = read(data.fd, chunk_header + header_pos, 1);
                if(n <= 0) break;
                if(chunk_header[header_pos] == '\n') break;
                header_pos += n;
            }
            
            if(header_pos <= 0) break;
            
            // 解析chunk大小（十六进制）
            int chunk_size = strtol(chunk_header, NULL, 16);
            printf("Chunk大小: %d\n", chunk_size);
            
            if(chunk_size == 0) {
                // 最后一个chunk，读取结束
                // 读取trailer（如果有）
                char trailer[100] = {0};
                int trailer_pos = 0;
                while(trailer_pos < sizeof(trailer) - 1) {
                    int n = read(data.fd, trailer + trailer_pos, 1);
                    if(n <= 0) break;
                    if(trailer_pos >= 1 && trailer[trailer_pos-1] == '\r' && trailer[trailer_pos] == '\n') {
                        trailer_pos++;
                        break;
                    }
                    trailer_pos += n;
                }
                break;
            }
            
            // 读取chunk数据
            int chunk_read = 0;
            while(chunk_read < chunk_size && total < 1024*1024 - 1) {
                int to_read = chunk_size - chunk_read;
                if(to_read > 1024) to_read = 1024;
                
                int n = read(data.fd, data.jsonData + total, to_read);
                if(n <= 0) break;
                
                chunk_read += n;
                total += n;
            }
            
            // 读取chunk结尾的\r\n
            char crlf[2] = {0};
            read(data.fd, crlf, 2);
        }
        
        data.jsonData[total] = '\0';
    } else {
        // 处理普通传输（Content-Length）
        char *content_length_str = strstr(res, "Content-Length: ");
        if (!content_length_str) {
            printf("错误：未找到Content-Length头部\n");
            return false;
        }
        
        int content_length = atoi(content_length_str + 16);
        printf("Content-Length: %d\n", content_length);
        
        data.jsonData = calloc(1, content_length + 1);
        if (!data.jsonData) {
            perror("内存分配失败");
            return false;
        }
        
        // 读取响应体
        char *body_start = strstr(res, "\r\n\r\n");
        if (body_start) {
            body_start += 4; // 跳过 \r\n\r\n
            int header_body_len = body_start - res;
            int body_in_header = header_len - header_body_len;
            
            if (body_in_header > 0) {
                memcpy(data.jsonData, body_start, body_in_header);
            }
            
            int total = body_in_header;
            while (total < content_length) {
                int n = read(data.fd, data.jsonData + total, content_length - total);
                if (n <= 0) break;
                total += n;
            }
        }
    }

    *p = data.jsonData;

    return true;
}

void http_destory()
{
    close(data.fd);
    free(data.jsonData);

    //销毁链表
    HNode_t *p = data.head->next;
    HNode_t *pNext;
    while(p)
    {
        pNext = p->next;
        free(p);

        p = pNext;
    }

    free(data.head);
}
