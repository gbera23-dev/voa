#include <stdio.h> 
#include <sys/socket.h>
#include <netinet/in.h> 
#include <stdlib.h>
#include <string.h>  
#include <unistd.h> 
#include "../src/utils.h"
#include <pthread.h> 
#include <assert.h> 
#include <errno.h>

#define BUFF_LEN 2048
#define TEST_LOAD 1000


void* bytestream_run() {
   int sock_fd = socket(AF_INET, SOCK_STREAM, 0);
        struct sockaddr_in addr = {};
    addr.sin_family = AF_INET; 
    addr.sin_port = htons(1234); 
    addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    // connect socket to address localhost:1234
    int rv = connect(sock_fd, (const struct sockaddr*)&addr, sizeof(addr));

    if(rv < 0) {
        printf("client: connection refused. errno %d\n", errno); 
        exit(-1); 
    }

    char buffer[BUFF_LEN]; 
    char buffer1[BUFF_LEN]; 

    snprintf(buffer, BUFF_LEN, "hello from socket with fd %d", sock_fd);  

    int num_written = write(sock_fd, buffer, strlen(buffer) + 1);

    printf("socket fd: %d. written: %s. size %d\n", sock_fd, buffer, num_written);
    assert(full_read(sock_fd, buffer1, strlen(buffer) + 1) == 0);  
    printf("socket fd: %d. read: %s\n", sock_fd, buffer1); 
    return NULL;      
}

void* lenmsg_run() {
   int sock_fd = socket(AF_INET, SOCK_STREAM, 0);
        struct sockaddr_in addr = {};
    addr.sin_family = AF_INET; 
    addr.sin_port = htons(1234); 
    addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);

    int rv = connect(sock_fd, (const struct sockaddr*)&addr, sizeof(addr));

    if(rv < 0) {
        printf("client: connection refused. errno %d\n", errno); 
        exit(-1); 
    }

    char msg[BUFF_LEN]; 
    char buffer[BUFF_LEN]; 
    char buffer1[BUFF_LEN]; 

    snprintf(buffer, BUFF_LEN, "hello from socket with fd %d", sock_fd);  

    int len = strlen(buffer) + 1; 
    
    memmove(msg, &len, sizeof(int)); 
    memmove(msg + sizeof(int), buffer, len);
        
    int num_written = write(sock_fd, msg, len + sizeof(int));
    printf("socket fd: %d. written: %s. size %d\n", sock_fd, msg, num_written);

    assert(full_read(sock_fd, (char*)&len, sizeof(int)) == 0);  

    assert(full_read(sock_fd, buffer1, len) == 0);  
    printf("socket fd: %d. read: %s\n", sock_fd, buffer1); 
    return NULL;        
}



void test_many_clients_bytestream() {
    pthread_t threads[TEST_LOAD]; 
    for(int i = 0; i < TEST_LOAD; i++) {
        pthread_create(&threads[i], NULL, bytestream_run, NULL);
    }
    for(int i = 0; i < TEST_LOAD; i++) {
        pthread_join(threads[i], NULL); 
    }    
}


void test_many_clients_lenmsg() {
    pthread_t threads[TEST_LOAD]; 
    for(int i = 0; i < TEST_LOAD; i++) {
        pthread_create(&threads[i], NULL, lenmsg_run, NULL);
    }
    for(int i = 0; i < TEST_LOAD; i++) {
        pthread_join(threads[i], NULL); 
    }    
}


int main() { 
    test_many_clients_lenmsg(); 
    return 0; 
}

